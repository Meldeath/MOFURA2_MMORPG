#pragma once
#include "StarAtlas.h"

namespace atlas {
// Preview takes have their own simulation and run in fixed steps. A live frame never gets
// reconstructed from an animation time: it includes the actual steering, gates and camera.
struct Studio {
    static constexpr array<int, count> lengths{36 * 30, 32 * 30, 27 * 30, 36 * 30, 31 * 30, 36 * 30};
    static constexpr array<int, count> hero{282, 482, 685, 942, 757, 954};
    static constexpr array<const char *, 5> grades{"기본", "노을", "월광", "필름", "은빛"};
    static constexpr array<const char *, 5> ratios{"원본", "12 : 5", "1 : 1", "4 : 5", "9 : 16"};
    static constexpr array<const char *, 4> depths{"끄기", "약하게", "보통", "강하게"};
    bool active = false, live = false, playing = false, hidden = false, grid = false, scrub = false,
         shutter = false;
    bool success = false;
    int chapter = 0, frame = 0, grade = 0, crop = 0, depth = 0;
    float yaw = 0, tilt = 0, ev = 0, zoom = 1, fx = .5f, fy = .5f, notice = 0, pulse = 0;
    double carry = 0;
    water::Skiff subject;
    static constexpr float rail = 840;
    int action(float x, float y, float w, float h) const {
        float dx = x - w / 2;
        if (y >= 34 && y <= 94) {
            for (int j = 0; j < count; ++j)
                if (abs(dx - (j - 2.5f) * 61) <= 25)
                    return j;
            if (x >= 308 && x < 410)
                return 16;
            if (x >= 420 && x < 569)
                return 17;
            if (x >= w - 350 && x < w - 224)
                return 18;
            if (x >= w - 212 && x <= w - 44)
                return 12;
        }
        if (y >= h - 113 && y <= h - 62) {
            for (int j = 0; j < 5; ++j)
                if (abs(dx - (j - 2) * 175) <= 83)
                    return 6 + j;
        }
        if (!live && y >= h - 166 && y <= h - 125) {
            if (abs(dx) <= rail / 2 + 8)
                return 11;
            if (dx >= -rail / 2 - 179 && dx <= -rail / 2 - 24)
                return 13;
        }
        if (x >= w - 206 && x <= w - 37 && y >= h - 112 && y <= h - 65)
            return 15;
        return -1;
    }
    void resetLens() {
        yaw = tilt = ev = 0;
        zoom = 1;
        grade = depth = crop = 0;
        fx = fy = .5f;
        pulse = 0;
    }
    void seek(int target) {
        if (live)
            return;
        target = clamp(target, 0, lengths[chapter]);
        if (frame < 0 || target < frame) {
            Route temp;
            water::RiverTape scratch;
            temp.setStage(subject, scratch, chapter);
            frame = 0;
        }
        while (frame < target) {
            subject.example(1.f / 30);
            ++frame;
        }
    }
    void select(int k) {
        chapter = clamp(k, 0, count - 1);
        live = playing = scrub = false;
        carry = 0;
        frame = -1;
        seek(hero[chapter]);
        resetLens();
        // A little headroom in the brightest scenes.
        ev = array<float, count>{-.18f, -.28f, -.44f, -.24f, -.36f, -.39f}[chapter];
        tilt = array<float, count>{.035f, .032f, .015f, .014f, .033f, .048f}[chapter];
    }
    void print(int k, bool vertical) {
        select(k);
        if (vertical) {
            // Compose each portrait at native resolution, with a dedicated moment and angle.
            seek(array<int, count>{371, 754, 370, 307, 575, 849}[k]);
            zoom = array<float, count>{.76f, .78f, .72f, .78f, .76f, .72f}[k];
            yaw = array<float, count>{-.077f, .003f, 0.f, -.062f, 0.f, .018f}[k];
            tilt = array<float, count>{.087f, .042f, .031f, .026f, .018f, .034f}[k];
            crop = 4;
        }
        shutter = true;
    }
    // A fixed-step contact sheet in motion. The camera fires on the final simulation frame
    // of each take. Only the sampler moves, never the player's route or its save files.
    static constexpr int takeFrames = 210, totalFrames = takeFrames * count;
    float overlay = 1, flash = 0, fade = 0;
    template <class Emit> void movie(int i, Emit cue) {
        int k = i / takeFrames, local = i % takeFrames;
        int first = array<int, count>{232, 439, 552, 803, 670, 807}[k];
        if (local == 0) {
            select(k);
            seek(first);
            playing = true;
            grade = array<int, count>{0, 2, 0, 1, 0, 3}[k];
            if (k == 0 || k == 1) {
                fx = .5f;
                fy = .665f;
                depth = 1;
            }
        }
        constexpr int fire = 159;
        water::Sample previous = subject;
        seek(first + min(local, fire));
        if (local > 0 && local <= fire)
            water::effects(previous, subject, cue);
        float t = smooth(float(local) / fire);
        zoom = 1 + .085f * t;
        if (k == 3)
            zoom = 1.06f - .092f * t;
        if (k == 5)
            zoom = .95f + .036f * t;
        if (k == 4)
            tilt = .02f + .065f * (1 - t);
        if (local == fire) {
            cue("ratchet", .41f, 1.23f);
            playing = false;
        }
        overlay = 1 - smooth((local - 49) / 15.f);
        flash = local < fire ? 0.f : .83f * (1 - smooth((local - fire) / 9.f));
        fade = max(k ? 1 - smooth(local / 12.f) : 0.f, smooth((local - 191) / 18.f));
    }
    void open(const Route &r, const water::Skiff &boat) {
        *this = {};
        active = true;
        if (r.browsing)
            select(r.focus);
        else {
            live = true;
            chapter = r.chapter;
            subject = boat;
        }
    }
    void tick(float dt) {
        pulse = max(0.f, pulse - dt);
        notice = max(0.f, notice - dt);
        if (!playing || live || shutter)
            return;
        carry += dt * 30;
        int n = int(carry);
        carry -= n;
        seek(frame + n);
        if (frame == lengths[chapter])
            playing = false;
    }
    void aim(float horizontal, float vertical, float wheel) {
        yaw = remainderf(yaw + horizontal / zoom, tau);
        tilt = clamp(tilt + vertical / zoom, -pi, pi);
        zoom = clamp(zoom * exp(wheel * .12f), .72f, 4.8f);
    }
    cinema::Pose camera(const Weather &weather) const {
        auto q = subject.camera(weather);
        q.yaw = remainderf(q.yaw + yaw, tau);
        q.tilt = clamp(q.tilt + tilt, -1.455f, 1.455f);
        q.lens = clamp(360 / pi * atan(tan(q.lens * pi / 360) / zoom), 13.f, 99.f);
        return q;
    }
    void focus(float x, float y) {
        fx = sat(x);
        fy = sat(y);
        if (!depth)
            depth = 2;
        pulse = 1;
    }
    void drawSettings(Scene &scene) const {
        scene.optics = {fx, fy, float(depth), 1};
        scene.transit.y = ev;
        scene.transit.z = float(grade);
    }
    static PhotoFrame framing(unsigned width, unsigned height, int crop) {
        if (!crop)
            return {0, 0, width, height};
        constexpr array<unsigned, 5> rw{1, 12, 1, 4, 9}, rh{1, 5, 1, 5, 16};
        unsigned n = min(width / rw[crop], height / rh[crop]);
        if (!n)
            return {0, 0, width, height};
        unsigned w = n * rw[crop], h = n * rh[crop];
        return {(width - w) / 2, (height - h) / 2, w, h};
    }
    PhotoFrame bounds(unsigned width, unsigned height) const {
        return framing(width, height, active ? crop : 0);
    }
    string outputName(bool testing) const {
        if (testing)
            return format("Saved/Validation/studio-{}-{}.png", chapter + 1, crop);
        error_code ec;
        fs::create_directories("Saved/Photos", ec);
        SYSTEMTIME t{};
        GetLocalTime(&t);
        return format("Saved/Photos/Atlas-{}-{:04}{:02}{:02}-{:02}{:02}{:02}-{:03}-{}.png", chapter + 1,
                      t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond, t.wMilliseconds,
                      GetCurrentProcessId());
    }
};
} // namespace atlas
