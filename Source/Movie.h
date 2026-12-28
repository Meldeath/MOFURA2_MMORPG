#pragma once
#include "FlightTape.h"
#include "Skiff.h"
#include "StarReel.h"
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#pragma comment(lib, "mfplat.lib")
#pragma comment(lib, "mfreadwrite.lib")
#pragma comment(lib, "mfuuid.lib")
#pragma comment(lib, "delayimp.lib")

namespace cinema {
struct Movie {
    ComPtr<IMFSinkWriter> writer;
    DWORD image = 0, sound = 0;
    static constexpr int fps = 30, audioHz = 48000, block = audioHz / fps;
    int width = 1600, height = 900, renderHeight = 900;
    int frames = 0;
    bool com = false, mf = false;
    fs::path output, temporary;
    array<float, 6> gains{};
    struct Effect {
        const SHORT *pcm;
        int count, start;
        float gain, rate;
    };
    vector<Effect> effects;
    ~Movie() {
        writer.Reset();
        if (mf)
            MFShutdown();
        if (com)
            CoUninitialize();
    }
    void sizeVideo(IMFMediaType *type) const {
        hr(type->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video));
        hr(type->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive));
        hr(MFSetAttributeSize(type, MF_MT_FRAME_SIZE, width, height));
        hr(MFSetAttributeRatio(type, MF_MT_FRAME_RATE, fps, 1));
        hr(MFSetAttributeRatio(type, MF_MT_PIXEL_ASPECT_RATIO, 1, 1));
        hr(type->SetUINT32(MF_MT_YUV_MATRIX, MFVideoTransferMatrix_BT709));
        hr(type->SetUINT32(MF_MT_VIDEO_PRIMARIES, MFVideoPrimaries_BT709));
    }
    static void sizeAudio(IMFMediaType *type) {
        hr(type->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio));
        hr(type->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS, 2));
        hr(type->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, audioHz));
        hr(type->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16));
    }
    void begin(const fs::path &file, int count, const atlas::OutputFormat &format = atlas::formats[0]) {
        width = format.width;
        height = format.height;
        renderHeight = format.renderHeight();
        check(width > 0 && height > 0 && !(width % 2) && !(height % 2) && renderHeight >= height,
              "Film geometry");
        check(LoadLibraryExW(L"mfplat.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32) &&
                  LoadLibraryExW(L"mfreadwrite.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32),
              "Windows Media Foundation unavailable");
        HRESULT init = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        com = SUCCEEDED(init);
        if (!com && init != RPC_E_CHANGED_MODE)
            hr(init);
        hr(MFStartup(MF_VERSION));
        mf = true;
        frames = count;
        output = file;
        temporary = file;
        temporary.replace_extension(".part.mp4");
        hr(MFCreateSinkWriterFromURL(temporary.c_str(), nullptr, nullptr, &writer));
        ComPtr<IMFMediaType> video, outAudio, raw, pcm;
        hr(MFCreateMediaType(&video));
        sizeVideo(video.Get());
        hr(video->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_H264));
        hr(video->SetUINT32(MF_MT_AVG_BITRATE, format.rate * 1000000));
        hr(video->SetUINT32(MF_MT_MPEG2_PROFILE, 100));
        hr(writer->AddStream(video.Get(), &image));
        hr(MFCreateMediaType(&outAudio));
        sizeAudio(outAudio.Get());
        hr(outAudio->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_AAC));
        hr(outAudio->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, 24000));
        hr(outAudio->SetUINT32(MF_MT_AAC_PAYLOAD_TYPE, 0));
        hr(writer->AddStream(outAudio.Get(), &sound));
        hr(MFCreateMediaType(&raw));
        sizeVideo(raw.Get());
        hr(raw->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_NV12));
        hr(raw->SetUINT32(MF_MT_DEFAULT_STRIDE, width));
        hr(writer->SetInputMediaType(image, raw.Get(), nullptr));
        hr(MFCreateMediaType(&pcm));
        sizeAudio(pcm.Get());
        hr(pcm->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM));
        hr(pcm->SetUINT32(MF_MT_AUDIO_BLOCK_ALIGNMENT, 4));
        hr(pcm->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, audioHz * 4));
        hr(writer->SetInputMediaType(sound, pcm.Get(), nullptr));
        hr(writer->BeginWriting());
    }
    template <class Fill> void send(int n, DWORD stream, DWORD bytes, Fill fill) {
        ComPtr<IMFMediaBuffer> data;
        ComPtr<IMFSample> sample;
        hr(MFCreateMemoryBuffer(bytes, &data));
        BYTE *target = nullptr;
        hr(data->Lock(&target, nullptr, nullptr));
        fill(target);
        hr(data->Unlock());
        hr(data->SetCurrentLength(bytes));
        hr(MFCreateSample(&sample));
        hr(sample->AddBuffer(data.Get()));
        LONGLONG start = (n * 10000000LL) / fps;
        hr(sample->SetSampleTime(start));
        hr(sample->SetSampleDuration((n + 1) * 10000000LL / fps - start));
        hr(writer->WriteSample(stream, sample.Get()));
    }
    void nv12(const BYTE *src, BYTE *dst) const {
        // BT.709, studio range. Each chroma sample averages a 2x2 pixel block.
        BYTE *uv = dst + width * height;
        for (int y = 0; y < height; y += 2)
            for (int x = 0; x < width; x += 2) {
                int r = 0, g = 0, b = 0;
                for (int row = 0; row < 2; row++)
                    for (int col = 0; col < 2; col++) {
                        int i = (y + row) * width + x + col;
                        auto p = src + 4 * i;
                        dst[i] = BYTE(16 + ((47 * p[0] + 157 * p[1] + 16 * p[2] + 128) >> 8));
                        r += p[0];
                        g += p[1];
                        b += p[2];
                    }
                *uv++ = BYTE(128 + ((-26 * r - 86 * g + 112 * b + 512) >> 10));
                *uv++ = BYTE(128 + ((112 * r - 102 * g - 10 * b + 512) >> 10));
            }
    }
    void cue(const Sound &audio, int n, const char *name, float gain, float rate = 1.f, int offset = 0) {
        const auto &clip = audio.clips.at(name);
        check(clip.SampleRate == 32000 && clip.Channels == 2 && clip.BitsPerSample == 16,
              "Film effect format");
        effects.push_back({reinterpret_cast<const SHORT *>(clip.PcmBytes.data()),
                           int(clip.PcmBytes.size() / 4), n * block + offset, gain,
                           rate * 32000.f / audioHz});
    }
    void write(int n, const vector<BYTE> &pixels, const Pose &q, const Sound &audio, bool airborne,
               bool cavern = false, bool sea = false, bool court = false, bool gardenFlight = false) {
        check(pixels.size() == size_t(width) * renderHeight * 4, "Unexpected film size");
        // Scope uses a centered 3840 x 1600 read from the native UHD canvas.
        auto *start = pixels.data() + ((renderHeight - height) / 2) * width * 4;
        send(n, image, width * height * 3 / 2, [&](BYTE *dst) { nv12(start, dst); });
        float garden = cavern ? vault::depth(q.p.z) : lunar::influence(q.p);
        array<float, 6> target{q.snow ? 0.f : .61f * (1 - garden),
                               q.snow ? .736f * (1 - garden) : 0.f,
                               garden * .698f,
                               .24f * lerp(sat(1 - abs(q.p.x - river(q.p.z)) / 14), .79f, cavern ? garden : 0.f),
                               .48f * sat(1 - dist(q.p, {32, 0, 59}) / 26),
                               q.snow ? 0.f : q.sky.y * .42f};
        array<const char *, 6> names{"haven", "midwinter", "grove", "river", "cascade", "rain"};
        if (sea) {
            names[1] = "breeze";
            target = {.42f, .16f, 0, .23f, 0, 0};
        }
        if (court) {
            float sky = 1 - smooth((q.p.z + 3) / 7);
            names[1] = "breeze";
            target = {.51f, .02f + .14f * sky, 0, .145f * sky, .18f * sky, 0};
        }
        if (gardenFlight) {
            float glide = canopy::gust(q.p.z);
            names[1] = "breeze";
            target = {.43f, .12f + .37f * glide, 0, 0, .058f + .11f * glide, 0};
        }
        if (airborne) {
            names[0] = "starwind";
            target[0] = .72f;
            target[1] = target[2] = 0;
        }
        array<const SHORT *, 6> beds{};
        array<int, 6> counts{};
        for (int k = 0; k < 6; k++) {
            const auto &clip = audio.clips.at(names[k]);
            check(clip.SampleRate == 32000 && clip.Channels == 2 && clip.BitsPerSample == 16, "Film audio format");
            beds[k] = reinterpret_cast<const SHORT *>(clip.PcmBytes.data());
            counts[k] = int(clip.PcmBytes.size() / 4);
        }
        if (q.fireworks && smooth(.55f + .81f * cos(q.sun)) < .25f)
            festivalSounds(float(n) / fps, [&](float delay, const char *name, float gain, float rate) {
                int offset = int(round(delay * audioHz));
                if (offset < 0 || offset >= block)
                    return;
                cue(audio, n, name, gain, rate, offset);
            });
        erase_if(effects, [&](const Effect &e) { return (n * block - e.start) * e.rate >= e.count; });
        send(n, sound, block * 4, [&](BYTE *dst) {
            auto sample = (SHORT *)dst;
            for (int i = 0; i < block; i++) {
                int s = n * block + i;
                float fade = min(sat(s / 16800.f), sat((frames * block - s) / 32000.f));
                float values[2]{};
                for (int k = 0; k < 6; k++) {
                    gains[k] += (target[k] - gains[k]) * .000196f;
                    int u = s * 2 / 3 % counts[k], v = (u + 1) % counts[k];
                    for (int ch = 0; ch < 2; ch++)
                        values[ch] += gains[k] * lerp(float(beds[k][2 * u + ch]), float(beds[k][2 * v + ch]),
                                                      (s * 2 % 3) / 3.f);
                }
                for (const auto &effect : effects) {
                    float u = (s - effect.start) * effect.rate;
                    if (u < 0 || u >= effect.count - 1)
                        continue;
                    int k = int(u);
                    for (int ch = 0; ch < 2; ch++)
                        values[ch] += effect.gain * lerp(float(effect.pcm[2 * k + ch]),
                                                         float(effect.pcm[2 * k + 2 + ch]), u - k);
                }
                for (float f : values)
                    *sample++ = SHORT(31600 * tanhf(f * .000048f) * fade);
            }
        });
    }
    void finish(bool replace) {
        hr(writer->Finalize());
        writer.Reset();
        check(MoveFileExW(temporary.c_str(), output.c_str(),
                          MOVEFILE_WRITE_THROUGH | (replace ? MOVEFILE_REPLACE_EXISTING : 0)),
              "Rename film");
    }
};
inline bool launch(Director &d, const aerie::FlightTape *flight = nullptr,
                   const water::RiverTape *boat = nullptr, const atlas::Reel *reel = nullptr) {
    if (d.worker) {
        d.say("이전 영상을 저장하고 있습니다");
        return false;
    }
    auto &list = d.preview ? d.show : d.seq;
    if (reel ? reel->shots.empty() : !boat && !flight && !list.count()) {
        d.say("저장할 구도가 없습니다");
        return false;
    }
    error_code ec;
    string folder = d.testExport ? "Saved/Validation/Films/" : "Saved/Films/";
    fs::create_directories(folder, ec);
    if (ec)
        return false;
    d.job = to_string(GetTickCount64()) + to_string(GetCurrentProcessId());
    string base = folder + d.job;
    if (fs::exists(base + ".mp4", ec) || fs::exists(base + ".json", ec) || fs::exists(base + ".flight.json", ec) ||
        fs::exists(base + ".river.json", ec) ||
        fs::exists(base + ".reel.json", ec) ||
        !(reel     ? reel->write(base + ".reel.json", false)
          : boat     ? boat->save(base + ".river.json")
          : flight ? flight->save(base + ".flight.json")
                   : list.save(base + ".json", false)))
        return false;
    wchar_t exe[MAX_PATH];
    DWORD length = GetModuleFileNameW(nullptr, exe, MAX_PATH);
    if (!length || length >= MAX_PATH)
        return false;
    wstring cmd = L"\"" + wstring(exe) + (d.testExport ? L"\" --test-film=" : L"\" --film=") +
                  wstring(d.job.begin(), d.job.end());
    STARTUPINFOW info{};
    info.cb = sizeof(info);
    info.dwFlags = STARTF_USESHOWWINDOW;
    info.wShowWindow = SW_HIDE;
    PROCESS_INFORMATION pi{};
    if (!CreateProcessW(exe, cmd.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &info, &pi))
        return false;
    CloseHandle(pi.hThread);
    d.worker = pi.hProcess;
    d.pollDelay = 0;
    d.progress = 0;
    d.say("영상 저장 시작    ·    Saved/Films");
    return true;
}
} // namespace cinema
