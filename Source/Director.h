#pragma once
#include "Weather.h"

namespace cinema {
// The preview and the encoder follow the same clock, even after a seek.
inline float festivalAge(float playhead) {
    return 7.25f + fmodf(playhead, 20.8f);
}
template <class Fn> inline void festivalSounds(float playhead, Fn emit) {
    float age = festivalAge(playhead);
    for (int n = 0; n < Festival::count; n++) {
        float t = Festival::launch(n) - age;
        emit(t, "rocket", .148f, 1.f);
        emit(t + 1.04f, "bloom", .49f, .92f + .063f * (n % 4));
    }
}
constexpr int capacity = 16;
struct Pose {
    V p{};
    float yaw = 0, tilt = 0, lens = 60, sun = 0;
    V sky{};
    bool snow = false;
    int garden = 0;
    bool fireworks = false;
    int duration = 4;
    bool cut = false;

    bool valid(const Valley &world) const {
        auto finiteRange = [](float x, float a, float b) { return x >= a && x <= b; };
        return finiteRange(p.x, -64, 94) && finiteRange(p.z, -38, 131) && finiteRange(p.y, .3f, 45) &&
               finiteRange(yaw, -pi - .001f, pi + .001f) && finiteRange(tilt, -1.47f, 1.47f) &&
               finiteRange(lens, 24, 84) && finiteRange(sun, -pi - .001f, pi + .001f) &&
               finiteRange(sky.x, 0, 1.001f) && finiteRange(sky.y, 0, 1.001f) && finiteRange(sky.z, 0, 1.001f) &&
               lunar::valid(garden) && duration >= 1 && duration <= 10 && p.y > max(0.f, field(p.x, p.z)) + .30f &&
               !world.blocked(p, .18f);
    }
};
inline void to_json(json &j, const Pose &v) {
    j = {{"position", {v.p.x, v.p.y, v.p.z}},
         {"angles", {v.yaw, v.tilt}},
         {"lens", v.lens},
         {"sun", v.sun},
         {"sky", {v.sky.x, v.sky.y, v.sky.z}},
         {"snow", v.snow},
         {"garden", v.garden},
         {"fireworks", v.fireworks},
         {"seconds", v.duration},
         {"cut", v.cut}};
}
inline void from_json(const json &j, Pose &v) {
    auto vec = [](const json &a) { return V{a.at(0).get<float>(), a.at(1).get<float>(), a.at(2).get<float>()}; };
    v.p = vec(j.at("position"));
    v.sky = vec(j.at("sky"));
    v.yaw = j.at("angles").at(0);
    v.tilt = j.at("angles").at(1);
    j.at("lens").get_to(v.lens);
    j.at("sun").get_to(v.sun);
    j.at("snow").get_to(v.snow);
    j.at("fireworks").get_to(v.fireworks);
    j.at("cut").get_to(v.cut);
    check(j.at("seconds").is_number_integer() && j.at("seconds") >= 1 && j.at("seconds") <= 10 &&
              j.at("garden").is_number_integer() && j.at("garden") >= 0 && j.at("garden") <= 63,
          "Camera data");
    j.at("seconds").get_to(v.duration);
    j.at("garden").get_to(v.garden);
}
inline Pose onboard(float t, bool winter) {
    auto f = aerie::at(t);
    int k = clamp(int(t / 6), 0, 5);
    float v = clamp(t / 6 - k, 0.f, 1.f), u = .61f * v + .39f * smooth(v);
    Mat frame = Y(f.yaw) * T(f.p);
    auto offset = [&](V local) { return point(local, frame); };
    V eye, aim = f.p + V{0, 4.71f, 0};
    float lens = 48;
    switch (k) {
    case 0:
        eye = mix({54.54f, 9.72f, -7.1f}, {57.04f, 18.88f, 13.37f}, u);
        lens = lerp(57.f, 58.f, u);
        break;
    case 1:
        eye = offset(mix({-14.72f, 3.16f, 17.47f}, {-21.36f, 9.54f, 7.37f}, u));
        lens = 52;
        break;
    case 2:
        eye = point({.06f, 2.68f, 5.16f}, f.matrix());
        aim = offset(mix({-4.f, -6.35f, 23.f}, {5.91f, -11.25f, 24.47f}, u));
        lens = 76;
        break;
    case 3:
        eye = f.p + mix({-24.86f, 14.46f, -10.7f}, {-11.57f, 11.75f, -23.92f}, u);
        aim = f.p + V{0, 3.45f, 0};
        lens = 51;
        break;
    case 4:
        eye = offset(mix({16.34f, 17.61f, 9.73f}, {22.55f, 7.68f, -7.82f}, u));
        lens = 54;
        break;
    default:
        eye = mix({56.46f, 18.77f, 20.25f}, {57.37f, 8.66f, -3.23f}, u);
        lens = lerp(52.f, 60.f, u);
        break;
    }
    V axis = (aim - eye).unit();
    Pose q;
    q.p = eye;
    q.yaw = heading(axis);
    q.tilt = asin(axis.y);
    q.lens = lens;
    q.sun = lerp(-1.79f, 2.56f, t / aerie::duration);
    q.sky = winter ? V{.12f, .43f, 0} : V{.08f + .12f * cos(t * .16f) * cos(t * .16f), 0, 0};
    q.snow = winter;
    q.duration = 6;
    q.cut = true;
    return q;
}
struct Sequence {
    bool voyage = false;
    vector<Pose> marks;
    static Sequence airship(bool winter) {
        Sequence path;
        path.voyage = true;
        path.hard.fill(true);
        for (int k = 0; k < 6; k++)
            path.marks.push_back(onboard(k * 6.f, winter));
        return path;
    }
    array<bool, capacity> hard{};
    int count() const { return int(marks.size()); }
    int length() const {
        int n = 0;
        for (auto &q : marks)
            n += q.duration;
        return n;
    }
    bool prepare(const Valley &world) {
        if (count() > capacity)
            return false;
        hard.fill(true);
        for (int i = 0; i < count(); i++) {
            auto &a = marks[i];
            if (!a.valid(world))
                return false;
            if (i == 0)
                continue;
            auto &b = marks[i - 1];
            float distance = (b.p - a.p).length();
            if (b.cut || distance > 28 || a.snow != b.snow || a.garden != b.garden || a.fireworks != b.fireworks)
                continue;
            int steps = max(1, int(ceil(distance / .105f)));
            bool clear = true;
            for (int k = 1; k < steps && clear; k++) {
                V p = mix(b.p, a.p, float(k) / steps);
                bool rail = Valley::onParapet(p, .18f) && p.y < floorY(p.x, 32) + 1.15f;
                if (rail || p.y <= max(0.f, field(p.x, p.z)) + .31f || world.blocked(p, .19f))
                    clear = false;
            }
            hard[i - 1] = !clear;
        }
        return true;
    }
    Pose sample(float seconds, int &index) const {
        check(count() > 0, "No camera poses");
        if (voyage) {
            index = clamp(int(seconds / 6), 0, 5);
            return onboard(seconds, marks[0].snow);
        }
        index = 0;
        while (index + 1 < count() && seconds >= marks[index].duration)
            seconds -= marks[index++].duration;
        Pose p = marks[index];
        if (hard[index])
            return p;
        auto &q = marks[index + 1];
        float f = smooth(seconds / p.duration);
        p.p = mix(p.p, q.p, f);
        p.yaw += remainder(q.yaw - p.yaw, tau) * f;
        p.sun += remainder(q.sun - p.sun, tau) * f;
        p.tilt = lerp(p.tilt, q.tilt, f);
        p.lens = lerp(p.lens, q.lens, f);
        p.sky = mix(p.sky, q.sky, f);
        return p;
    }
    bool save(const fs::path &path, bool replace = true) const {
        auto tmp = path;
        tmp += L".tmp";
        ofstream f(tmp, ios::trunc);
        if (!f)
            return false;
        json data = {{"version", 1}, {"marks", marks}};
        if (voyage)
            data["route"] = "starwind";
        f << data.dump(2);
        f.close();
        return f.good() && MoveFileExW(tmp.c_str(), path.c_str(),
                                       MOVEFILE_WRITE_THROUGH | (replace ? MOVEFILE_REPLACE_EXISTING : 0));
    }
    bool load(const fs::path &path, const Valley &world, bool routes = false) {
        try {
            if (fs::file_size(path) > 65536)
                return false;
            auto j = json::parse(ifstream(path));
            if (j.at("version") != 1 || !j.at("marks").is_array() || j.at("marks").size() > capacity)
                return false;
            Sequence loaded;
            loaded.marks = j.at("marks").get<vector<Pose>>();
            if (j.contains("route")) {
                if (!routes || j.at("route") != "starwind" || loaded.count() != 6)
                    return false;
                loaded = airship(loaded.marks.front().snow);
            } else if (!loaded.prepare(world))
                return false;
            *this = std::move(loaded);
            return true;
        } catch (...) {
            return false;
        }
    }
};
inline Sequence example(const Valley &world) {
    Sequence seq;
    auto add = [&](V p, V look, float lens, float sun, V sky, bool winter, int garden, bool festival, int secs) {
        V v = (look - p).unit();
        seq.marks.push_back(
            {p, heading(v), asinf(v.y), lens, sun, sky, winter, garden, festival, secs, secs == 1});
    };
    add({.78f, 5.4f, -2.1f}, {-1.44f, 4.61f, 21}, 65, -1.92f, {.35f, 0, 0}, false, 0, false, 5);
    add({-1.13f, 4.04f, 8.32f}, {-2.6f, 4.22f, 24}, 51, -.33f, {}, false, 0, false, 1);
    add({30.7f, 1.15f, 21}, {27.81f, 3.26f, 32}, 61, .22f, {}, false, 0, false, 5);
    add({25.34f, 2.16f, 16.8f}, {30.5f, 3.56f, 32}, 54, 1.46f, {.259f, .52f, .62f}, false, 0, false, 1);
    add({1.14f, 4.53f, 3.71f}, {-6.2f, 7.27f, 8}, 69, -1.71f, {.11f, .44f, 0}, true, 0, false, 5);
    add({-.51f, 8.82f, 7.24f}, {-6.2f, 9.11f, 8}, 62, -2.95f, {.23f, .96f, 0}, true, 0, false, 1);
    add({-47.24f, 3.86f, 45.79f}, {-48, 5.47f, 57}, 74, pi, {.06f, .44f, 0}, true, 27, false, 5);
    add({-46.39f, 11.68f, 40.13f}, {-48.51f, 9.71f, 57}, 76, pi, {.13f, .81f, 0}, true, 27, false, 1);
    add({-3.42f, 10.08f, 81.1f}, {-4, 11.4f, 102}, 63, 2.27f, {.16f, .37f, 0}, true, 0, true, 5);
    add({-4.23f, 11.2f, 92.73f}, {-4, 34.65f, 107}, 75, pi, {.07f, .67f, 0}, true, 0, true, 1);
    check(seq.prepare(world), "Invalid showcase positions");
    for (int k = 0; k < 10; k += 2)
        check(!seq.hard[k], format("Camera blocked at sample {}", k));
    return seq;
}
struct Director {
    bool open = false, preview = false, hold = false, protectedFile = false, undoable = false;
    Pose current;
    Sequence seq, undo, show;
    int selected = -1, segment = 0;
    float playhead = 0, notice = 0, lastAudio = -1;
    bool testExport = false;
    string label;
    fs::path path;
    HANDLE worker = nullptr;
    string job;
    float pollDelay = 0;
    int progress = 0;
    void pollFilm(float dt) {
        if (!worker || (pollDelay -= dt) > 0)
            return;
        pollDelay = .5f;
        string base = testExport ? "Saved/Validation/Films/" : "Saved/Films/";
        ifstream report(base + job + ".log");
        string row;
        while (getline(report, row)) {
            int done = 0, total = 0;
            if (sscanf_s(row.c_str(), "%d / %d", &done, &total) == 2 && done >= 0 && total > done &&
                total < 1000000)
                progress = max(progress, 100 * done / total);
        }
    }
    ~Director() {
        if (worker)
            CloseHandle(worker);
    }
    void say(string s) {
        label = std::move(s);
        notice = 3.1f;
    }
    void read(bool testing, const Valley &world) {
        if (!path.empty())
            return;
        path = testing ? "Saved/Validation/DirectorTest.json" : "Saved/CameraPath.json";
        error_code ec;
        if (!testing && fs::exists(path, ec)) {
            protectedFile = !seq.load(path, world);
            selected = seq.count() - 1;
            if (protectedFile)
                say("경로를 읽지 못했습니다. 원본을 보존합니다.");
        }
    }
    bool commit(Sequence next, const Valley &world, string message, int focus) {
        if (protectedFile) {
            say("경로 파일 오류   ·   원본 보호 중");
            return false;
        }
        if (!next.prepare(world)) {
            say("구도를 조금 옮겨 다시 저장해 주세요");
            return false;
        }
        if (!next.save(path)) {
            say("카메라 경로 저장 실패");
            return false;
        }
        undo = seq;
        undoable = true;
        seq = std::move(next);
        selected = clamp(focus, -1, seq.count() - 1);
        say(std::move(message));
        return true;
    }
    void edit(const Valley &world, int op) {
        Sequence next = seq;
        if (op == 0) {
            if (seq.count() == capacity) {
                say("최대 16개까지 저장할 수 있습니다");
                return;
            }
            next.marks.push_back(current);
            commit(std::move(next), world, "현재 구도 저장", seq.count());
        } else if (op == 1) {
            if (!undoable) {
                say("되돌릴 변경이 없습니다");
                return;
            }
            commit(undo, world, "이전 상태 복원", undo.count() - 1);
        } else if (selected >= 0) {
            auto &m = next.marks[selected];
            if (op == 2) {
                next.marks.erase(next.marks.begin() + selected);
                commit(std::move(next), world, "구도 삭제   ·   Z로 복원", selected);
            } else if (op == 3) {
                m.cut = !m.cut;
                commit(std::move(next), world, "다음 구도 전환 방식 변경", selected);
            } else if (op == 4) {
                int span = m.duration;
                bool cut = m.cut;
                m = current;
                m.duration = span;
                m.cut = cut;
                commit(std::move(next), world, "선택 구도 갱신", selected);
            } else {
                m.duration = clamp(m.duration + (op == 5 ? 1 : -1), 1, 10);
                commit(std::move(next), world, "구도 재생 시간 변경", selected);
            }
        }
    }
    void start(const Sequence &source) {
        show = source;
        if (!show.count()) {
            say("K로 첫 구도를 저장하세요");
            return;
        }
        preview = true;
        hold = false;
        playhead = 0;
        lastAudio = -1;
        segment = 0;
        notice = 0;
    }
};
} // namespace cinema
