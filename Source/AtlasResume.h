#pragma once
#include "Skiff.h"
#include <optional>

namespace atlas {
constexpr int count = 6;
inline int location(const water::Skiff &s) {
    return s.trail.active ? 5 : s.walk.active ? 4 : s.sea.active ? 3 : s.chart.active ? 2 : s.cavern ? 1 : 0;
}
inline int steps(const water::Skiff &s) {
    if (s.trail.active)
        return s.trail.count() + int(s.trail.launch >= 0) + int(s.trail.landed(s.time));
    if (s.walk.active)
        return s.walk.count() + int(s.walk.opened >= 0);
    if (s.chart.active)
        return int(s.chart.locked(0)) + int(s.chart.locked(1)) + int(s.chart.locked(2));
    return s.caught;
}
inline string progressLabel(const water::Skiff &s) {
    switch (location(s)) {
    case 0:
        return format("연꽃등  {} / 6", s.caught);
    case 1:
        return s.caught < 3 ? format("수문  {} / 3", s.caught) : "천구의로 이동";
    case 2:
        return format("고리  {} / 3", steps(s));
    case 3:
        return format("등대  {} / 3", s.caught);
    case 4:
        return s.walk.opened < 0     ? "궁전 입구"
               : s.walk.count() == 2 ? "채광창"
                                     : format("장치  {} / 2", s.walk.count());
    default:
        return s.trail.launch < 0 ? "출발대"
                                  : format("{}   깃털  {} / 3", s.trail.landed(s.time) ? "정원" : "비행 중",
                                           s.trail.count());
    }
}

// Record simulation state, never input buttons, particles, movie frames or a camera supplied by the file.
inline json snapshot(const water::Skiff &s) {
    json data{{"time", s.time}, {"view", s.view}, {"zoom", s.zoom}, {"light", s.light}};
    if (s.trail.active)
        data["trail"] = s.trail.pack();
    else if (s.walk.active)
        data["walk"] = s.walk.pack();
    else {
        data["boat"] = {s.x, s.z, s.yaw, s.speed, s.bank, s.turn, s.wheel, s.hit, s.caught};
        if (s.sea.active)
            data["lit"] = s.sea.lit;
        if (s.chart.active) {
            data["chart"] = s.chart.pack();
            data["wait"] = s.chart.wait;
        }
    }
    return data;
}

inline water::Skiff restorePoint(int k, const json &data, bool forStudio = false) {
    auto number = [](const json &item, float lo, float hi) {
        check(item.is_number(), "Resume value");
        float v = item.get<float>();
        check(v >= lo && v <= hi, "Resume bounds");
        return v;
    };
    auto index = [](const json &item, int hi) {
        check(item.is_number_integer() && item >= 0 && item <= hi, "Resume index");
        return item.get<int>();
    };
    water::Skiff s;
    s.active = true;
    s.time = number(data.at("time"), 0, 1e7f);
    s.view = index(data.at("view"), k < 4 ? 2 : 0);
    s.zoom = number(data.at("zoom"), -.86f, 1.35f);
    s.light = index(data.at("light"), 4);
    if (k == 5) {
        s.trail = canopy::Trail::unpack(data.at("trail"), s.time);
        check((forStudio || !s.done()) && s.trail.safe(s.camera({}), s.time), "Invalid sky garden position");
    } else if (k == 4) {
        s.walk = palace::Walk::unpack(data.at("walk"), s.time);
        check((forStudio || !s.done()) && s.walk.allowed(s.walk.pos, s.time, .001f) && s.walk.safe(s.camera({}), s.time),
              "Invalid palace position");
    } else {
        const auto &a = data.at("boat");
        check(a.is_array() && a.size() == 9, "Resume skiff");
        s.cavern = k == 1 || k == 2;
        s.sea.active = k == 3;
        s.x = number(a[0], -50, 50);
        s.z = number(a[1], -50, vault::endZ);
        s.yaw = number(a[2], -pi, pi);
        s.speed = number(a[3], -4, 9);
        s.bank = number(a[4], -.2f, .2f);
        s.turn = number(a[5], -1, 1);
        s.wheel = number(a[6], -pi, pi);
        s.hit = number(a[7], -6, s.time);
        s.caught = index(a[8], (k == 0 ? 5 : k == 1 ? 3 : k == 2 ? 4 : 2) + int(forStudio && k != 2));
        if (k != 2)
            check(s.caught ? s.hit >= 0 : s.hit == -6, "Resume pickup clock");
        if (k == 3) {
            const auto &lit = data.at("lit");
            check(lit.is_array() && lit.size() == 3, "Resume lights");
            for (int i = 0; i < 3; ++i) {
                float t = s.sea.lit[i] = number(lit[i], -1, s.time);
                check(t == -1 || t >= 0, "Resume light time");
            }
            check(s.sea.count() == s.caught &&
                      (!s.caught || *max_element(s.sea.lit.begin(), s.sea.lit.end()) == s.hit) &&
                      s.pos().length() <= dawn::radius + .001f && dawn::clear(s.pos(), dawn::shoal - .001f),
                  "Invalid archipelago position");
        } else if (s.cavern) {
            check(s.z >= vault::entry && abs(s.x) <= vault::limit(s.z) + .001f, "Resume cavern");
            if (k == 2) {
                s.chart = orrery::Chart::unpack(data.at("chart"));
                s.chart.wait = number(data.at("wait"), 0, 1.18f);
                check(s.chart.active && (forStudio || !s.chart.complete()) && s.chart.age <= s.time + .01f &&
                          s.caught == 4 && s.z >= 112,
                      "Invalid orrery");
            } else if (s.caught < 4) {
                auto n = s.caught;
                check(s.z <= (n == 3 ? 114.9f : vault::gates[n] - 3.2f) + .001f &&
                          (!n || s.time - s.hit >= 1.6f || s.z <= vault::gates[n - 1] - 3.2f + .001f),
                      "Closed gate");
            }
        } else
            check(s.z >= water::start && s.z <= water::finish && abs(s.x) <= water::margin(s.z) + .001f,
                  "Invalid river position");
    }
    check(location(s) == k, "Resume stage mismatch");
    return s;
}

struct Bookmarks {
    struct Slot {
        optional<water::Skiff> point;
        fs::file_time_type modified = fs::file_time_type::min();
        bool blocked = false, failed = false;
    };
    array<Slot, count> slots;
    fs::path folder;
    fs::path path(int k) const { return folder / (to_string(k + 1) + ".json"); }
    int newest() const {
        int latest = -1;
        for (int k = 0; k < count; ++k)
            if (slots[k].point && (latest < 0 || slots[k].modified > slots[latest].modified))
                latest = k;
        return latest;
    }
    static fs::file_time_type stamp(const fs::path &file) {
        return fs::exists(file) ? fs::last_write_time(file) : fs::file_time_type::min();
    }
    void open(const fs::path &journal) {
        *this = {};
        if (journal.empty())
            return;
        folder = journal.parent_path() / journal.stem();
        for (int k = 0; k < count; ++k) {
            auto &slot = slots[k];
            try {
                auto file = path(k);
                if (!fs::exists(file))
                    continue;
                slot.modified = stamp(file);
                check(fs::file_size(file) < 16384, "Resume file size");
                auto row = json::parse(ifstream(file));
                check(row.at("version") == 1 && row.at("place") == k + 1, "Resume version or place");
                if (!row.at("state").is_null())
                    slot.point = restorePoint(k, row.at("state"));
            } catch (const exception &) {
                slot.blocked = true;
            }
        }
    }
    void store(int k, const water::Skiff *s) {
        auto &slot = slots[k];
        if (folder.empty() || slot.blocked || (!s && !slot.point && !slot.failed))
            return;
        slot.failed = true;
        try {
            auto file = path(k);
            if (stamp(file) != slot.modified) {
                slot.blocked = true;
                return;
            }
            json state = nullptr;
            optional<water::Skiff> point;
            if (s) {
                state = snapshot(*s);
                point = restorePoint(k, state);
            }
            fs::create_directories(folder);
            auto tmp = file;
            tmp += L"." + to_wstring(GetCurrentProcessId()) + L".tmp";
            ofstream out(tmp);
            out << json{{"version", 1}, {"place", k + 1}, {"state", state}}.dump(2);
            out.close();
            if (!out.good() ||
                !MoveFileExW(tmp.c_str(), file.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
                return;
            slot.modified = stamp(file);
            slot.point = move(point);
            slot.failed = false;
        } catch (const exception &) {
        }
    }
};
} // namespace atlas
