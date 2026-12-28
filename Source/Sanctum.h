#pragma once
#include "Belfry.h"
namespace eclipse {
struct Archive {
    struct Row {
        int wins = 0, best = 0;
    };
    array<Row, 2> scores{};
    fs::path path;
    fs::file_time_type stamp = fs::file_time_type::min();
    bool blocked = false, failed = false;
    bool earned(int i) const { return scores[i].wins > 0; }
    void load(fs::path file) {
        *this = {};
        path = move(file);
        try {
            if (path.empty() || !fs::exists(path))
                return;
            stamp = fs::last_write_time(path);
            check(fs::file_size(path) < 2048, "Sanctum size");
            auto doc = json::parse(ifstream(path));
            auto &rows = doc.at("scores");
            check(doc.at("version") == 1 && rows.is_array() && rows.size() == 2, "Sanctum data");
            auto next = scores;
            auto read = [](const json &v, int maxValue) {
                check(v.is_number_integer() && v >= 0 && v <= maxValue, "Sanctum score");
                return v.get<int>();
            };
            for (int i = 0; i < 2; ++i) {
                auto &r = rows.at(i);
                next[i] = {read(r.at("wins"), 999999), read(r.at("ms"), 180000)};
                check(bool(next[i].wins) == bool(next[i].best), "Sanctum clear");
            }
            check(!next[1].wins || next[0].wins, "Sanctum prerequisite");
            scores = next;
        } catch (const exception &) {
            blocked = true;
        }
    }
    void save() {
        if (path.empty() || blocked)
            return;
        failed = true;
        try {
            bool existed = fs::exists(path);
            if ((existed ? fs::last_write_time(path) : fs::file_time_type::min()) != stamp) {
                blocked = true;
                return;
            }
            json rows = json::array();
            for (auto &r : scores)
                rows.push_back({{"wins", r.wins}, {"ms", r.best}});
            auto tmp = path;
            tmp += L"." + to_wstring(GetCurrentProcessId()) + L".tmp";
            ofstream out(tmp, ios::binary);
            out << json{{"version", 1}, {"scores", rows}}.dump(2);
            out.close();
            if (out.good() &&
                MoveFileExW(tmp.c_str(), path.c_str(),
                            MOVEFILE_WRITE_THROUGH | (existed ? MOVEFILE_REPLACE_EXISTING : 0))) {
                stamp = fs::last_write_time(path);
                failed = false;
            } else {
                error_code ec;
                fs::remove(tmp, ec);
            }
        } catch (const exception &) {
        }
    }
    bool clear(bool hard, int ms) {
        check(ms > 0 && ms <= 180000 && (!hard || earned(0)), "Sanctum result");
        auto &row = scores[hard];
        bool best = !row.best || ms < row.best;
        row.wins = min(row.wins + 1, 999999);
        if (best)
            row.best = ms;
        save();
        return best;
    }
};
struct Run {
    static constexpr V center = {72, 8.45f, 69};
    static constexpr int hounds = 4, boss = 7;
    enum Phase { Pack, Guardian, Shards } phase = Pack;
    enum Pattern {
        None,
        Crush,
        Chant,
        Halo,
        Share,
        Starfall,
        Cross,
        Spear,
        Hunt,
        Gale,
        Blade
    } pattern = None;
    frost::Chimes frost;
    bool lance() const { return pattern == Spear || pattern == Hunt; }
    const char *name() const { return frost.on ? "서리 종루" : "일식의 성소"; }
    bool active = false, lobby = false, hard = false, field = false, record = false, first = false;
    int cycle = 0, seals = 0, interrupts = 0, shattered = 0, links = 0, hits = 0, serial = 0;
    float wind = 0, total = 0, gap = 0, stun = 0, rupture = 0, ttl = 0, angle = 0, noticeTime = 0;
    V aim{};
    string notice, reason;
    float limit() const { return frost.on ? (hard ? 130.f : 170.f) : hard ? 125.f : 180.f; }
    float deadline() const { return frost.on ? (hard ? 9.f : 13.f) : hard ? 13.f : 19.f; }
    float width() const { return hard ? 2.35f : 1.94f; }
    float radius() const {
        return pattern == Crush ? 5.85f : pattern == Starfall ? 4.21f : pattern == Share ? 4.4f : 4.8f;
    }
    bool binds() const { return phase != Guardian; }
    bool unsafe(V p) const {
        V v = flat(p - aim);
        if (pattern == Blade)
            return ::frost::Chimes::blades(v, angle);
        if (pattern == Gale)
            return v.length() > ::frost::Chimes::warmth;
        if (pattern == Cross)
            return min(abs(dot(v, dir(angle))), abs(dot(v, dir(angle + pi * .5f)))) < width();
        if (pattern == Halo)
            return v.length() > radius();
        if (pattern == Starfall || pattern == Crush)
            return v.length() < radius();
        return false;
    }
    void say(string s, float seconds = 1.45f) {
        notice = move(s);
        noticeTime = seconds;
    }
    static string timeString(int ms) {
        if (!ms)
            return "--:--.--";
        return format("{:02}:{:02}.{:02}", ms / 60000, ms / 1000 % 60, ms / 10 % 100);
    }
};
} // namespace eclipse
