#pragma once
#include "AtlasStudio.h"

namespace atlas {
struct Take {
    Studio source;
    int seconds = 4, motion = 1;
    bool dissolve = true;
    static constexpr array<const char *, 3> modes{"원래 구도", "확대", "축소"};
    Take() = default;
    explicit Take(const Studio &s) : source(s) {
        source.active = true;
        source.grid = source.playing = source.shutter = source.scrub = source.hidden = false;
        source.carry = source.notice = source.flash = source.fade = source.pulse = 0;
        source.overlay = 1;
    }
    int frames() const { return seconds * 30; }
    json pack() const {
        auto &s = source;
        json data{{"place", s.chapter + 1},
                  {"frame", s.frame},
                  {"live", s.live},
                  {"look", {s.yaw, s.tilt, s.zoom, s.ev}},
                  {"focus", {s.fx, s.fy, s.depth}},
                  {"grade", s.grade},
                  {"crop", s.crop},
                  {"seconds", seconds},
                  {"motion", motion},
                  {"fade", dissolve}};
        if (s.live) {
            data["state"] = snapshot(s.subject);
            json wake = json::array();
            if (!s.subject.chart.active && !s.subject.walk.active && !s.subject.trail.active)
                for (const auto &v : s.subject.wash)
                    wake.push_back({v.time, v.x, v.z, v.yaw, v.speed});
            data["wake"] = move(wake);
        }
        return data;
    }
    static Take decode(const json &data) {
        auto integer = [](const json &j, int low, int high) {
            check(j.is_number_integer() && j >= low && j <= high, "Reel integer");
            return j.get<int>();
        };
        auto number = [](const json &j, float low, float high) {
            check(j.is_number(), "Reel number");
            float f = j.get<float>();
            check(f >= low && f <= high, "Reel bounds");
            return f;
        };
        Take shot;
        shot.seconds = integer(data.at("seconds"), 2, 8);
        shot.motion = integer(data.at("motion"), 0, 2);
        shot.dissolve = data.at("fade").get<bool>();
        auto &s = shot.source;
        s.active = true;
        int chapter = integer(data.at("place"), 1, count) - 1;
        int frame = integer(data.at("frame"), 0, Studio::lengths[chapter]);
        if (data.at("live").get<bool>()) {
            check(!frame, "Live source frame");
            s.chapter = chapter;
            s.live = true;
            s.subject = restorePoint(chapter, data.at("state"), true);
            auto &wake = data.at("wake");
            check(wake.is_array() && wake.size() <= 64, "Reel wake count");
            float prev = max(0.f, s.subject.time - 2.4f);
            for (auto &v : wake) {
                check(v.is_array() && v.size() == 5 && (chapter == 0 || chapter == 1 || chapter == 3),
                      "Reel wake");
                water::Sample p;
                p.time = prev = number(v[0], prev, s.subject.time);
                p.x = number(v[1], -50, 50);
                p.z = number(v[2], -50, 120);
                p.yaw = number(v[3], -pi, pi);
                p.speed = number(v[4], -4, 9);
                p.cavern = chapter == 1;
                p.sea.active = chapter == 3;
                s.subject.wash.push_back(p);
            }
        } else {
            s.select(chapter);
            s.seek(frame);
        }
        auto &look = data.at("look");
        auto &focus = data.at("focus");
        check(look.is_array() && look.size() == 4 && focus.is_array() && focus.size() == 3, "Reel lens");
        s.yaw = number(look[0], -pi, pi);
        s.tilt = number(look[1], -pi, pi);
        s.zoom = number(look[2], .72f, 4.8f);
        s.ev = number(look[3], -2, 2);
        s.fx = number(focus[0], 0, 1);
        s.fy = number(focus[1], 0, 1);
        s.depth = integer(focus[2], 0, 3);
        s.grade = integer(data.at("grade"), 0, 4);
        s.crop = integer(data.at("crop"), 0, 4);
        return shot;
    }
};

// Only size presets from this table can reach the GPU and the video encoder.
struct OutputFormat {
    const char *key, *label;
    int width, height, rate, crop; // -1 preserves each mask. Other values fill the selected canvas.
    int renderHeight() const { return crop == 1 ? width * 9 / 16 : height; }
    int cropFor(int original) const { return crop < 0 ? original : crop; }
};
inline constexpr array<OutputFormat, 6> formats{{{"classic", "기존 900p", 1600, 900, 17, -1},
                                                 {"hd", "Full HD", 1920, 1080, 26, -1},
                                                 {"uhd", "4K UHD", 3840, 2160, 66, 0},
                                                 {"scope", "와이드", 3840, 1600, 52, 1},
                                                 {"tall", "세로", 1080, 1920, 26, 4},
                                                 {"square", "정사각", 1440, 1440, 26, 2}}};
// Project the movie's 16:9 reference view into the current client area. Narrow
// formats use a centered part of that view, even in a resized editor window.
struct ReelViewport {
    unsigned width, height;
    PhotoFrame reference;
    ReelViewport(unsigned w, unsigned h) : width(w), height(h) {
        unsigned n = min(w / 16, h / 9);
        reference = n ? PhotoFrame{(w - n * 16) / 2, (h - n * 9) / 2, n * 16, n * 9} : PhotoFrame{0, 0, w, h};
    }
    PhotoFrame bounds(int crop) const {
        auto area = Studio::framing(reference.w, reference.h, crop);
        area.x += reference.x;
        area.y += reference.y;
        return area;
    }
    float lens(float degrees) const {
        if (reference.h == height || !reference.h)
            return degrees;
        return atan(tan(degrees * pi / 360) * height / reference.h) * 360 / pi;
    }
    void focus(Scene &scene, int crop) const {
        if (!width || !height)
            return;
        float fx = scene.optics.x;
        if (crop == 2 || crop == 4) {
            float span = (crop == 2 ? 1.f : 9.f / 16.f) * 9 / 16;
            fx = clamp(fx, .5f - span * .5f, .5f + span * .5f);
        }
        scene.optics.x = .5f + (fx - .5f) * reference.w / width;
        scene.optics.y = .5f + (scene.optics.y - .5f) * reference.h / height;
    }
};
struct Reel {
    int output = 1, cursor = 1;
    bool choosing = false;
    const OutputFormat &canvas() const { return formats.at(output); }
    const OutputFormat &preview() const { return formats.at(choosing ? cursor : output); }
    int optionAt(float x, float y, float w) const {
        if (x < w - 434 || x > w - 60 || y < 166 || y >= 166 + 6 * 53)
            return -1;
        return int((y - 166) / 53);
    }
    void choose(Studio &s, int option, bool accept) {
        choosing = false;
        if (accept && output != option) {
            output = option;
            if (!demo)
                save();
        }
        inspect(s, head);
    }
    static constexpr int capacity = 8;
    vector<Take> shots, undoShots;
    int selected = 0, oldIndex = 0, head = 0;
    bool opened = false, playing = false, drag = false, undoReady = false, blocked = false, failed = false;
    bool demo = false;
    double carry = 0;
    Studio returning;
    array<ImTextureID, capacity> images{};
    fs::path file;
    fs::file_time_type stamp = fs::file_time_type::min();
    string message;
    float timer = 0;
    int start(int index) const {
        int sum = 0;
        for (int i = 0; i < index; ++i)
            sum += shots[i].frames();
        return sum;
    }
    int length() const { return start(int(shots.size())); }
    void say(string text) {
        message = move(text);
        timer = 3.4f;
    }
    bool write(const fs::path &target, bool replace) const {
        try {
            auto rows = json::array();
            for (auto &take : shots)
                rows.push_back(take.pack());
            auto tmp = target;
            tmp += L"." + to_wstring(GetCurrentProcessId()) + L".tmp";
            ofstream out(tmp, ios::binary);
            out << json{{"format", "StarfallReel"}, {"version", 1}, {"output", canvas().key}, {"takes", rows}}
                       .dump(2);
            out.close();
            if (!out.good())
                return false;
            if (!MoveFileExW(tmp.c_str(), target.c_str(),
                             MOVEFILE_WRITE_THROUGH | (replace ? MOVEFILE_REPLACE_EXISTING : 0))) {
                error_code ec;
                fs::remove(tmp, ec);
                return false;
            }
            return true;
        } catch (const exception &) {
            return false;
        }
    }
    void load(fs::path path) {
        *this = {};
        file = move(path);
        try {
            if (file.empty() || !fs::exists(file))
                return;
            stamp = Bookmarks::stamp(file);
            check(fs::file_size(file) <= 262144, "Reel size");
            auto data = json::parse(ifstream(file));
            auto &rows = data.at("takes");
            check(data.at("format") == "StarfallReel" && data.at("version") == 1 && rows.is_array() &&
                      rows.size() <= capacity,
                  "Reel format");
            auto key = data.value("output", string("classic"));
            auto it = find_if(formats.begin(), formats.end(), [&](const auto &f) { return f.key == key; });
            check(it != formats.end(), "Unknown output format");
            output = int(it - formats.begin());
            vector<Take> read;
            for (auto &row : rows)
                read.push_back(Take::decode(row));
            shots = move(read);
        } catch (const exception &) {
            blocked = true;
        }
    }
    void save() {
        demo = false;
        if (file.empty() || blocked)
            return;
        failed = true;
        try {
            if (Bookmarks::stamp(file) != stamp) {
                blocked = true;
                return;
            }
            if (write(file, stamp != fs::file_time_type::min())) {
                stamp = Bookmarks::stamp(file);
                failed = false;
            }
        } catch (const exception &) {
        }
    }
    void backup() {
        oldIndex = selected;
        undoShots = shots;
        undoReady = true;
    }
    void resetCursor() {
        selected = clamp(selected, 0, max(0, int(shots.size()) - 1));
        head = start(selected);
        playing = drag = false;
        carry = 0;
    }
    void example() {
        if (!shots.empty())
            return;
        // The same locations appear in daylight and at dusk. Avoid view changes within each take.
        for (int k = 0; k < capacity; k++) {
            Studio s;
            s.active = true;
            s.select(array{0, 1, 2, 3, 3, 4, 5, 5}[k]);
            s.seek(array{236, 519, 566, 263, 825, 661, 190, 835}[k]);
            s.grade = array{0, 2, 0, 3, 1, 0, 1, 0}[k];
            s.ev = array{-.27f, -.33f, -.49f, -.19f, -.32f, -.4f, -.42f, -.46f}[k];
            s.zoom = array{1.02f, 1.f, .95f, .92f, 1.08f, .98f, 1.03f, .94f}[k];
            s.tilt = array{.048f, .047f, 0.f, .06f, 0.f, .03f, 0.f, .048f}[k];
            s.crop = 1;
            Take take(s);
            take.seconds = array{4, 4, 5, 3, 5, 5, 4, 6}[k];
            take.motion = array{1, 0, 2, 1, 2, 1, 0, 1}[k];
            take.dissolve = k != 4 && k != 7;
            shots.push_back(move(take));
        }
        images.fill(0);
        demo = true;
        selected = 0;
        resetCursor();
    }
    void append(const Studio &s, bool replace) {
        if (replace && shots.empty()) {
            say("먼저 K로 장면을 추가하세요");
            return;
        }
        if (!replace && shots.size() >= capacity) {
            say("최대 8장면까지 담을 수 있습니다");
            return;
        }
        backup();
        if (replace) {
            shots[selected].source = Take(s).source;
        } else {
            selected = int(shots.size());
            shots.emplace_back(s);
        }
        images[selected] = 0;
        resetCursor();
        save();
        say(format("{}번 장면 {}     ·     Tab   편집실", selected + 1, replace ? "교체" : "추가"));
    }
    // Offset of a frame within its take. A live composition is held in simulation time
    // while the virtual lens can still animate. Gallery clips continue from the chosen frame.
    template <class Emit> void sample(Studio &s, int index, bool sequential, Emit cue) {
        check(!shots.empty(), "Empty reel");
        int next = clamp(index, 0, length() - 1), k = 0, local = next;
        while (local >= shots[k].frames()) {
            local -= shots[k].frames();
            ++k;
        }
        bool step = sequential && k == selected && next == head + 1;
        auto &shot = shots[k];
        if (!step)
            s = shot.source;
        selected = k;
        head = next;
        s.hidden = true;
        auto &fmt = preview();
        s.crop = fmt.cropFor(shot.source.crop);
        // The editor frames a 16:9 view. In a native narrow render the same focus
        // point must be mapped into that smaller horizontal field, once per sample.
        if (!opened && (fmt.crop == 4 || fmt.crop == 2)) {
            s.crop = 0;
            s.fx = sat(.5f + (shot.source.fx - .5f) * (16.f / 9.f) * fmt.height / fmt.width);
        }
        if (!s.live) {
            water::Sample before = s.subject;
            s.seek(shot.source.frame + local);
            if (step && s.subject.time > before.time)
                water::effects(before, s.subject, cue);
        }
        float u = smooth(float(local) / (shot.frames() - 1));
        s.zoom = clamp(shot.source.zoom * exp(.147f * u *
                                              (shot.motion == 1   ? 1
                                               : shot.motion == 2 ? -1
                                                                  : 0)),
                       .72f, 4.8f);
        float in = (k == 0 || shot.dissolve) ? 1 - smooth(local / 10.f) : 0;
        float out = (k + 1 == int(shots.size()) || shots[k + 1].dissolve)
                        ? 1 - smooth((shot.frames() - local - 1) / 12.f)
                        : 0;
        s.fade = max(in, out);
    }
    void inspect(Studio &s, int index) {
        if (shots.empty()) {
            s = returning;
            s.hidden = true;
            s.notice = 0;
            return;
        }
        sample(s, index, false, [](auto...) {});
        s.fade = 0;
    }
    void enter(Studio &s) {
        returning = s;
        returning.playing = returning.scrub = false;
        returning.notice = 0;
        opened = true;
        choosing = false;
        timer = 0;
        resetCursor();
        inspect(s, head);
    }
    void leave(Studio &s, bool recall) {
        s = recall && !shots.empty() ? shots[selected].source : returning;
        opened = playing = drag = choosing = false;
        s.fade = 0;
        s.hidden = false;
        timer = 0;
    }
    void edit(Studio &s, int id) {
        if (id == 10) {
            if (!undoReady)
                return;
            shots = move(undoShots);
            selected = oldIndex;
            undoReady = false;
            images.fill(0);
        } else if (id == 11 && shots.empty()) {
            backup();
            example();
            inspect(s, head);
            return;
        } else if (id == 13 && demo) {
            backup();
            shots.clear();
            images.fill(0);
        } else {
            if (shots.empty() || (id == 6 && selected == 0) || (id == 1 && shots[selected].seconds <= 2) ||
                (id == 2 && shots[selected].seconds >= 8))
                return;
            int other = selected + (id == 3 ? -1 : 1);
            if ((id == 3 || id == 4) && (other < 0 || other >= int(shots.size())))
                return;
            backup();
            auto &shot = shots[selected];
            switch (id) {
            case 1:
                shot.seconds = max(2, shot.seconds - 1);
                break;
            case 2:
                shot.seconds = min(8, shot.seconds + 1);
                break;
            case 3:
            case 4:
                swap(shots[selected], shots[other]);
                images[selected] = images[other] = 0;
                selected = other;
                break;
            case 5:
                shot.motion = (shot.motion + 1) % 3;
                break;
            case 6:
                shot.dissolve = !shot.dissolve;
                break;
            case 7:
                shots.erase(shots.begin() + selected);
                images.fill(0);
                break;
            default:
                return;
            }
        }
        resetCursor();
        inspect(s, head);
        save();
    }
    float cardWidth() const { return min(224.f, 1392.f / max(1, int(shots.size())) - 10); }
    float cardX(float cx, int j) const {
        return cx + (j - .5f * (int(shots.size()) - 1)) * (cardWidth() + 10);
    }
    int hit(float x, float y, float w, float h) const {
        float dx = x - w / 2;
        if (y >= 34 && y <= 90) {
            if (demo && x >= 445 && x <= 588)
                return 34;
            if (x >= 44 && x <= 187)
                return 33;
            if (x >= w - 576 && x < w - 426)
                return 35;
            if (x > w - 230 && x < w - 44)
                return 30;
            if (x > w - 410 && x <= w - 248)
                return 31;
        }
        if (shots.empty() && y >= h - 251 && y <= h - 180 && abs(dx) < 240)
            return dx < 0 ? 12 : 11;
        if (y >= h - 325 && y <= h - 278 && abs(dx) <= 617)
            return 32;
        if (y >= h - 274 && y <= h - 147)
            for (int j = 0; j < int(shots.size()); ++j)
                if (abs(x - cardX(w / 2, j)) < cardWidth() / 2)
                    return 40 + j;
        if (y >= h - 124 && y <= h - 76)
            for (int j = 0; j < 10; ++j)
                if (abs(dx - (j - 4.5f) * 141) < 66)
                    return j + 1;
        return -1;
    }
};
} // namespace atlas
