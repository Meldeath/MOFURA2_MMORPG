#pragma once
#include "AtlasResume.h"

namespace atlas {
constexpr int full = (1 << count) - 1;
constexpr array<const char *, count> names{"달물 강",     "별울림 동굴", "별꽃 천구의",
                                           "새벽의 열도", "여명의 궁전", "꽃비의 하늘정원"};
constexpr array<const char *, count> subtitles{"연꽃등 여섯 송이", "폭포 너머의 세 수문",
                                               "달과 수정과 태양", "바다 위의 세 등대",
                                               "잠든 채광창",      "깃털로 피운 천년목"};
constexpr array<unsigned, count> hues{0x58e4fe, 0xb896ff, 0x66f7ce, 0xffab57, 0xffdc87, 0xff82be};
constexpr array<float, count> linger{4.33f, 4.21f, 11.86f, 13.91f, 10.82f, 15.48f};
constexpr V center{0, 3, 0};
constexpr float pitch = .24497866f;
constexpr float halfHeight = 12.f;
inline float extent(float w, float h) {
    return halfHeight * max(1.f, 1.65f * h / w);
}
inline V node(int k) {
    float a = (k - 1) * pi / 3 - pi / 2;
    return {14.12f * sin(a), 6.52f * cos(a), 0};
}
inline ImVec2 anchor(int k, float w, float h) {
    V q = node(k);
    float scale = .5f * h / extent(w, h);
    return {w * .5f + q.x * scale, h * .5f - q.y * scale};
}
inline int pick(float x, float y, float w, float h) {
    if (w <= 0 || h <= 0)
        return -1;
    float scale = .5f * h / extent(w, h);
    for (int k = 0; k < count; k++) {
        auto p = anchor(k, w, h);
        float unit = min(w / 1540.f, h / 900.f);
        bool label = abs(p.x - x) <= (k == 5 ? 101.5f : 83.f) * unit && y >= p.y + 2.23f * scale &&
                     y <= p.y + 2.23f * scale + 39 * unit;
        if (label || sq((p.x - x) / (2.83f * scale)) + sq((p.y - y) / (2.87f * scale)) < 1)
            return k;
    }
    return -1;
}
// The journal only stores the six stamps. Never overwrite an unreadable or newer journal.
struct Journal {
    fs::path file;
    int stamps = 0;
    bool blocked = false, writeFailed = false;
    bool has(int k) const { return (stamps & (1 << k)) != 0; }
    int next() const {
        for (int k = 0; k < count; k++)
            if (!has(k))
                return k;
        return 0;
    }
    int progress() const {
        int n = 0;
        for (int i = 0; i < count; i++)
            n += has(i);
        return n;
    }
    void read(fs::path path) {
        *this = {};
        file = move(path);
        if (file.empty())
            return;
        try {
            if (!fs::exists(file))
                return;
            check(fs::file_size(file) < 16384, "Atlas journal size");
            auto data = json::parse(ifstream(file));
            const auto &mask = data.at("places");
            check(data.at("version") == 1 && mask.is_number_integer() && mask >= 0 && mask <= full,
                  "Atlas journal");
            stamps = mask.get<int>();
        } catch (const exception &) {
            blocked = true;
        }
    }
    void mark(int k) {
        if (has(k) && !writeFailed)
            return;
        stamps |= 1 << k;
        if (file.empty() || blocked)
            return;
        writeFailed = true;
        try {
            // Merge other completed stages if another game window has been open.
            Journal latest;
            latest.read(file);
            if (latest.blocked) {
                blocked = true;
                return;
            }
            stamps |= latest.stamps;
            fs::path temp = file;
            temp += L"." + to_wstring(GetCurrentProcessId()) + L".tmp";
            ofstream out(temp);
            if (!out)
                return;
            out << json{{"version", 1}, {"places", stamps}}.dump(2);
            out.close();
            if (out.good() &&
                MoveFileExW(temp.c_str(), file.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
                writeFailed = false;
        } catch (const exception &) {
        }
    }
};
struct Input {
    palace::Input move;
    orrery::Input dial;
    bool camera = false, pause = false, restart = false, toggle = false, map = false;
    float zoom = 0;
    bool manual() const {
        return move.forward || move.side || move.yaw || move.tilt || move.use || move.guide ||
               dial.choice >= 0 || dial.turn || dial.seal;
    }
};
inline float completion(const water::Skiff &a) {
    if (a.chart.active)
        return a.chart.complete() ? a.chart.win : -1;
    if (!a.done())
        return -1;
    if (a.trail.active)
        return a.trail.age(a.time);
    if (a.walk.active)
        return a.time - a.walk.sun;
    return a.time - a.hit;
}
struct Route {
    Journal journal;
    Bookmarks bookmarks;
    bool showcase = false, compass = true;
    float autosave = 0, restored = 0;
    void saveCurrent(const water::Skiff &s) {
        if (!active || browsing || credited || chapter < 0 || showcase || !s.active || s.time <= 0)
            return;
        bookmarks.store(chapter, &s);
        autosave = 0;
    }
    const water::Skiff *saved(int k) const {
        const auto &slot = bookmarks.slots[k];
        return slot.point ? &*slot.point : nullptr;
    }
    bool active = false, reel = false, browsing = true, guided = false, credited = false, kept = false;
    int focus = 0, chapter = -1, pending = -2;
    float clock = 0, finale = -1, wipe = 0, play = 0;
    array<float, count> lift{};
    bool busy() const { return pending != -2 || wipe != 0; }
    float cover() const { return smooth(abs(wipe)); }
    bool hasReturn() const { return kept && chapter == focus; }
    bool finished() const { return browsing && finale >= 0 && journal.stamps == full; }
    void open(fs::path path) {
        *this = Route{};
        active = true;
        journal.read(move(path));
        bookmarks.open(journal.file);
        int recent = bookmarks.newest();
        focus = recent >= 0 ? recent : journal.next();
        lift[focus] = 1;
    }
    void adopt(water::Skiff &s) {
        chapter = focus = location(s);
        lift.fill(0);
        lift[focus] = 1;
        kept = true;
        s.active = false;
        credited = completion(s) >= 0;
        if (credited) {
            bool wasFull = journal.stamps == full;
            journal.mark(chapter);
            if (journal.has(chapter) && !journal.blocked && !journal.writeFailed)
                bookmarks.store(chapter, nullptr);
            if (!wasFull && journal.stamps == full)
                finale = 0;
        } else if (s.time > 0)
            bookmarks.store(chapter, &s);
    }
    void start(int k, bool automatic, bool fromBeginning = false) {
        if (busy())
            return;
        showcase = fromBeginning;
        focus = k;
        guided = automatic;
        pending = k;
    }
    void setStage(water::Skiff &s, water::RiverTape &tape, int k) {
        tape = {};
        chapter = focus = k;
        browsing = kept = credited = false;
        finale = -1;
        play = autosave = restored = 0;
        switch (k) {
        case 0:
            s.reset();
            break;
        case 1:
            s.reset(true);
            break;
        case 2:
            s.reset(true);
            s.openChart();
            break;
        case 3:
            s.depart();
            break;
        case 4:
            s.landPalace();
            break;
        case 5:
            s.takeWing();
            break;
        default:
            check(false, "Atlas chapter");
        }
    }
    template <class Emit> void tick(water::Skiff &s, water::RiverTape &tape, float dt, Input in, Emit emit) {
        if (!active)
            return;
        if (browsing) {
            clock += dt;
            for (int k = 0; k < count; k++)
                lift[k] = lerp(lift[k], focus == k ? 1.f : 0.f, 1 - exp(-dt * 6.6f));
            if (finale >= 0) {
                float old = finale;
                finale += dt;
                if (old < 1.32f && finale >= 1.32f)
                    emit("unfold", .48f, .79f);
                if (old < 4.25f && finale >= 4.25f)
                    emit("resonance", .57f, 1.f);
                if (old < 7.42f && finale >= 7.42f)
                    emit("windchime", .44f, .96f);
            }
        }
        if (pending != -2) {
            if (wipe == 0)
                emit("glide", .34f, .92f);
            wipe += dt / .73f;
            if (wipe >= 1) {
                if (pending < 0) {
                    browsing = true;
                    guided = false;
                    s.active = false;
                    kept = false;
                    showcase = false;
                    int recent = bookmarks.newest();
                    focus = recent >= 0 ? recent : journal.next();
                    if (journal.stamps == full)
                        finale = 0;
                } else if (!showcase && kept && pending == chapter) {
                    s.active = true;
                    s.frozen = false;
                    browsing = kept = false;
                    finale = -1;
                } else {
                    setStage(s, tape, pending);
                    if (!showcase && saved(chapter)) {
                        s = *saved(chapter);
                        restored = 2.6f;
                    }
                }
                pending = -2;
                wipe = -1;
            }
            return;
        }
        if (wipe < 0) {
            wipe = min(0.f, wipe + dt / .87f);
            return;
        }
        if (browsing)
            return;
        if (in.map) {
            saveCurrent(s);
            kept = !showcase;
            browsing = true;
            showcase = false;
            focus = chapter;
            s.active = false;
            guided = false;
            finale = credited && journal.stamps == full ? 0.f : -1.f;
            return;
        }
        if (in.restart) {
            showcase = false;
            bookmarks.store(chapter, nullptr);
            setStage(s, tape, chapter);
            return;
        }
        if (in.pause) {
            s.frozen = !s.frozen;
            if (s.frozen)
                saveCurrent(s);
        }
        if (s.frozen)
            return;
        restored = max(0.f, restored - dt);
        if (in.toggle || in.manual())
            showcase = false;
        if (in.toggle)
            guided = !guided;
        if (in.manual())
            guided = false;
        if (credited && in.move.use) {
            pending = chapter + 1 == count ? -1 : chapter + 1;
            return;
        }
        play += dt;
        int previousSteps = steps(s);
        water::Sample previous = s;
        if (guided) {
            s.example(dt);
        } else {
            auto &m = in.move;
            if (in.camera && !s.walk.active && !s.trail.active && (!s.chart.active || s.chart.complete()))
                s.view = (s.view + 1) % 3;
            if (!s.chart.active)
                s.zoom = clamp(s.zoom - in.zoom * .43f, -.86f, 1.35f);
            if (s.trail.active || s.walk.active)
                s.explore(dt, m);
            else if (s.sea.active)
                dawn::advance(s, dt, m.forward, m.side, m.run, m.guide, m.use);
            else if (s.chart.active)
                s.turnChart(dt, in.dial);
            else if (s.cavern)
                vault::advance(s, dt, m.forward, m.side, m.run, m.guide, m.use);
            else
                s.advance(dt, m.forward, m.side, m.run, m.guide);
        }
        water::effects(previous, s, emit);
        float elapsed = completion(s);
        if (!credited && elapsed >= 0) {
            journal.mark(chapter);
            credited = true;
            if (!showcase && !journal.blocked && !journal.writeFailed)
                bookmarks.store(chapter, nullptr);
        } else if (!credited && !showcase && !bookmarks.folder.empty()) {
            autosave += dt;
            if (autosave >= 5 || previousSteps != steps(s))
                saveCurrent(s);
        }
        if (guided && elapsed >= linger[chapter])
            pending = chapter + 1 == count ? -1 : chapter + 1;
    }
    template <class Emit> void movie(water::Skiff &s, water::RiverTape &tape, Emit emit) {
        if (browsing && chapter < 0 && clock >= 4.13f && !busy())
            start(0, true);
        tick(s, tape, 1.f / 30, {}, emit);
    }
    // Exercise the same JSON restore and 30 Hz inputs used by the game, without touching a player profile.
    void previewPoints() {
        check(bookmarks.folder.empty(), "Compass preview needs an isolated route");
        for (int k = 0; k < count; ++k) {
            Route sample;
            water::Skiff boat;
            water::RiverTape tape;
            sample.setStage(boat, tape, k);
            int startFrame = array<int, count>{428, 148, 153, 262, 323, 154}[k];
            for (int i = 0; i < startFrame; ++i)
                boat.example(1.f / 30);
            bookmarks.slots[k].point = restorePoint(k, json::parse(snapshot(boat).dump()));
        }
    }
    static constexpr int previewFrames = 42 * 30;
    template <class Emit> void preview(int i, water::Skiff &s, water::RiverTape &tape, Emit emit) {
        Input in;
        if (i >= 90 && (i - 90) % 180 == 0) {
            int k = (i - 90) / 180;
            if (k < count)
                start(k, false);
            else
                pending = -1;
        }
        if (!browsing)
            in.move.guide = in.dial.autoAlign = true;
        tick(s, tape, 1.f / 30, in, emit);
    }
    static int filmFrames() {
        Route route;
        water::Skiff s;
        water::RiverTape tape;
        route.open({});
        for (int i = 1; i <= 30 * 300; i++) {
            route.movie(s, tape, [](auto...) {});
            if (route.finished() && route.finale >= 15)
                return i;
        }
        throw runtime_error("Unfinished atlas route");
    }
};

inline void worldlet(Meshes &m, int k, float t, float weight, V origin) {
    auto turn = Y(.38f * sin(t * .32f + k) + .16f * t);
    auto stage = S(.976f + .121f * weight) * T(origin);
    auto spin = turn * stage;
    V white{1, 1, 1};
    m.draw("atlasPlinth", spin, rgb(hues[k]));
    switch (k) {
    case 0:
        m.draw("firefly",
               S(.83f) * Z(.048f * sin(t * 1.48f)) * Y(1.15f + .3f * sin(.3f * t)) * T({0, .36f, 0}) * stage);
        for (int j = 0; j < 4; j++)
            m.draw("starLotus", S(.54f) * Y(j * .73f + t) * T(dir(1.75f * j) * 1.46f + V{0, .112f, 0}) * spin);
        break;
    case 1:
        m.draw("geode1", S(1.07f) * T({0, .28f, 0}) * spin);
        for (int j = 0; j < 5; j++)
            m.draw(j % 2 ? "geode0" : "geode2",
                   S(.461f + .103f * sin(j * 2.51f)) * T(dir(j * tau / 5) * 1.24f + V{0, .142f, 0}) * spin);
        break;
    case 2:
        for (int j = 0; j < 3; j++)
            m.draw("skyWheel" + to_string(j),
                   S(.412f) * Z(j * 1.61f + (j == 1 ? -.41f : .31f) * t) * X(-.19f) *
                       Y(.46f * sin(j * 1.88f + .73f * t)) * T({0, 1.72f, 0}) * stage,
                   rgb(orrery::colors[j]));
        m.draw("atlasRose", S(.22f) * Z(.58f * t) * T({0, 1.72f, -.17f}) * stage, rgb(hues[k]));
        break;
    case 3:
        m.draw("dawnBeacon", S(.224f) * spin);
        for (float s : {-1.f, 1.f}) {
            m.draw("dawnCypress", S(.26f) * T({s * 1.21f, 0, .064f}) * spin);
            m.draw("dawnTree", S(.17f) * T({s * 1.06f, 0, -.63f}) * spin);
        }
        m.draw("fxmist", S(1.92f) * T({0, 1.98f, 0}) * spin, rgb(0xffad55), .41f);
        break;
    case 4:
        m.draw("dawnDome", S(.191f) * T({0, .19f, 0}) * spin);
        for (int j = 0; j < 5; j++) {
            V p = dir(tau * j / 5) * 1.24f;
            m.draw("dawnSpire", S(.12f) * T(p) * spin);
            m.draw("dawnArcade", S(.173f) * Y(tau * (j + .5f) / 5) * T(dir(tau * (j + .5f) / 5)) * spin);
        }
        break;
    case 5:
        m.draw("skyElder", S(.145f) * spin);
        for (int j = 0; j < 12; j++) {
            float u = j / 11.f;
            V p = dir(j * 2.39996f) * (1.31f - u * 1.19f) + V{0, 1.41f + u * 1.06f + .22f * sin(j * 2.4f), 0};
            m.draw("skyFloret", S(.253f) * Y(j * .88f) * T(p) * spin, white);
        }
        break;
    }
}
inline cinema::Pose draw(const Route &a, Meshes &m, Scene &scene, float width, float height) {
    float t = a.clock, age = a.finale;
    V eye = center + V{0, 8, -32};
    float fov = atan(extent(width, height) / (center - eye).length()) * 360 / pi;
    scene.camera(eye, center, center, t, .6f, .41f, fov, width, height);
    scene.transit.x = a.cover();
    float open = smooth((age - 2.64f) / 3.31f);
    float burst = smooth((age - 4.02f) / .76f) * (1 - smooth((age - 4.91f) / 3.04f));
    scene.dawn = {3, .43f, open, age};
    m.start();
    Mat plane = X(pitch) * T(center);
    auto world = [&](V p) { return point(p, plane); };
    auto star = [&](V p, float scale, V hue, float glow) {
        if (scale < .001f)
            return;
        m.draw("starPoint", S(scale) * Z(t * .39f + p.x * .27f) * T(p) * plane, hue);
        m.draw("fxmist", S(scale * 3.71f) * T(p) * plane, hue, glow);
    };
    V gold = rgb(0xffca71);
    V hue = mix(rgb(hues[a.focus]), gold, open);
    // Counter-rotating circles sit behind the fixed chain of islands.
    m.draw("atlasTrack", Z(t * .019f) * S({15.61f, 7.31f, 1}) * T({0, 0, 2.34f}) * plane);
    m.draw("atlasTrack", S(12.94f) * Z(t * -.026f) * T({0, 0, 5.6f}) * plane);
    float r = .94f + .33f * open + .054f * burst;
    m.draw("atlasLimb", S(r) * Z(-t * .044f - open * .79f) * plane);
    m.draw("atlasLace", S(r) * Z(.082f * t + open * .92f) * T({0, 0, -.23f}) * plane);
    m.draw("atlasRose", S(r) * Z(.39f * sin(t * .74f) + open * tau) * T({0, 0, -.39f}) * plane, hue);
    m.draw("fxmist", S(2.71f + 1.2f * open + 3.55f * burst) * T({0, 0, -1.24f}) * plane, hue,
           .13f + .23f * burst);
    for (int j = 0; j < 12; j++) {
        float phase = j * tau / 12;
        if (open > .002f)
            m.draw("atlasWing",
                   S(1.18f * open) * X(-1.09f * (1 - open)) * Z(phase - .082f * t) * T({0, 0, .42f}) * plane,
                   rgb(hues[j % count]));
        V tip = dir(phase);
        V p{tip.x * 2.97f * r, tip.z * 2.97f * r, -.34f};
        if (j % 2 == 0)
            star(p, .15f + .046f * sin(t * 1.62f + j), rgb(hues[j / 2]), .41f);
    }
    for (int k = 0; k < count; k++) {
        float strength = a.lift[k] * (1 - open);
        V p = node(k);
        V tint = rgb(hues[k]);
        bool stamp = a.journal.has(k);
        float trail = age < 0 ? 0 : smooth((age - .32f * k) / 2.27f);
        // Each segment follows the same ellipse as the station bearings.
        auto arc = [&](float u) {
            float b = (k - 1 + u) * pi / 3 - pi / 2;
            return V{14.12f * sin(b), 6.52f * cos(b), .61f};
        };
        for (int j = 0; j < 48; j++) {
            V u = arc(j / 48.f), v = arc((j + 1) / 48.f);
            orrery::line(m, world(u), world(v), stamp ? 1.47f : .72f, stamp ? gold : rgb(0x416ca2));
            if (!(j % 6))
                star(u, .052f, stamp ? gold : rgb(0x5c86ad), .15f);
        }
        star(arc(fmodf(.19f * t + .16f * k, 1)), .19f, stamp ? gold : tint, .42f);
        float bob = .089f * sin(t * 1.37f + k);
        V base = p + V{0, -.85f + bob, 0};
        worldlet(m, k, t, strength, world(base));
        float size = 2.37f + .21f * strength;
        m.draw("fxmist", S(size * 2.62f) * T(p + V{0, 0, .52f}) * plane, tint, .105f + .146f * strength);
        m.draw("fxring", S(size) * T(world(base) + V{0, -.06f, 0}), tint, .23f + .59f * strength);
        if (stamp)
            m.draw("atlasMoon", S(.71f) * Z(.56f) * T(p + V{-2.08f, 1.3f, -.41f}) * plane);
        if (strength > .015f) {
            for (int j = 0; j < 42; j++) {
                float phase = j * tau / 42 + t * .51f;
                star(p + V{size * sin(phase), size * cos(phase), -.4f},
                     (.042f + .043f * sq(sin(phase * 3))) * strength, tint, .31f);
            }
        }
        if (trail > 0) {
            for (int j = 0; j <= 66; j++) {
                float f = trail - j / 85.f;
                if (f < 0)
                    break;
                V q = mix(p, {}, f) + V{p.y * .31f, -p.x * .16f, -1.4f} * sin(f * pi);
                star(q, (1 - smooth((age - 4.21f) / 1.73f)) * (.171f - .00194f * j), tint, .21f);
            }
        }
    }
    // The six compass tips trace two interlocking triangles after the last stamp.
    if (age > 5.4f) {
        float angle = .077f * t;
        auto tip = [&](int i) {
            float az = i * tau / 6 + angle;
            return V{sin(az) * 6.21f, cos(az) * 6.21f, -.74f};
        };
        for (int k = 0; k < count; k++) {
            int i = (2 * k + k / 3) % 6;
            float amount = smooth((age - 5.4f - .54f * k) / .68f);
            V p = tip(i), q = mix(p, tip(i + 2), amount);
            orrery::line(m, world(p), world(q), 1.63f, rgb(hues[k]));
            star(p, amount * .28f, rgb(hues[k]), .44f);
            if (amount > 0 && amount < 1)
                star(q, .19f, gold, .44f);
        }
    }
    for (int j = 0; j < 164; j++) {
        float phase = j * 2.39996f;
        V p{sin(phase) * 23.f, 12.9f * cos(phase * 3.64f), 3.6f + 2.6f * cos(phase * 4.1f)};
        p.y += sin(t * .34f + phase) * .64f;
        star(p, .017f + .031f * sq(cos(phase + t * .59f)), j % 3 ? rgb(0x97cdef) : gold, .28f);
    }
    if (age > 4.21f) {
        for (int j = 0; j < 440; j++) {
            float phase = j * 2.39996f;
            float duration = 2.81f + 4.82f * sq(sin(phase * 4.13f));
            float u = fmodf((age - 4.21f) / duration, 1.f);
            float d = 3.2f + (22 + 5 * cos(j * 6.1f)) * (1 - sq(1 - u));
            float angle = phase + u * .45f;
            V p{d * sin(angle), d * cos(angle), -1.1f - u * 3};
            float radius = (.031f + .027f * sq(sin(phase))) * sin(pi * u) * (.5f + burst);
            star(p, radius, j % 3 ? gold : rgb(hues[j % count]), .32f);
        }
    }
    for (auto &[name, b] : m.batches)
        b.scenery = unsigned(b.items.size());
    return {eye, 0, -pitch, fov, .41f};
}
} // namespace atlas
