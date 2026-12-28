#pragma once
#include "FishBook.h"
#include "HarborLog.h"
// A world reward shared by the three journeys. Keep trial statistics isolated.
namespace storm {
inline constexpr const char *gearNames[] = {"기본 장비", "연발 포신", "증폭 렌즈", "비상 격벽"};
inline constexpr const char *gearEffects[] = {"", "연사 속도 20% 증가", "폭풍포 피해 9 → 12",
                                              "내구도 1일 때 2 회복"};
struct Record {
    struct Score {
        int best = 0, wins = 0;
        bool flawless = false;
    };
    array<Score, 2> scores{}, salvage{}, convoys{};
    bool reinforced() const { return convoys[0].wins > 0; }
    bool charged() const { return convoys[1].wins > 0; }
    angling::Journal fishing;
    harbor::Log port;
    int gear = 0, owned = 0;
    static int seals(int fish,int gearMask,int deliveries,int raids){
        return int(fish>0) | (int(gearMask>0)<<1) | (int(deliveries>0)<<2) | (int(raids>0)<<3);
    }
    int earned()const{return seals(fishing.known(),owned,convoys[0].wins,scores[0].wins);}
    bool owns(int id) const { return id == 0 || (id >= 1 && id <= 3 && (owned & (1 << (id - 1)))); }
    fs::path file;
    bool blocked = false, failed = false;
    fs::file_time_type stamp = fs::file_time_type::min();
    int bonus() const { return scores[1].wins ? 25 : scores[0].wins ? 15 : 0; }
    int bolt() const { return scores[1].wins ? 20 : scores[0].wins ? 12 : 0; }
    void load(fs::path path) {
        *this = {};
        file = move(path);
        try {
            if (file.empty() || !fs::exists(file))
                return;
            stamp = fs::last_write_time(file);
            check(fs::file_size(file) < 4096, "Storm record size");
            auto doc = json::parse(ifstream(file));
            auto &rows = doc.at("scores");
            check(doc.at("version") == 1 && rows.is_array() && rows.size() == 2, "Storm record");
            auto read = [](const json &j, int limit) {
                check(j.is_number_integer() && j >= 0 && j <= limit, "Storm score");
                return j.get<int>();
            };
            auto next = scores;
            for (int j = 0; j < 2; ++j) {
                auto &row = rows.at(j);
                next[j] = {read(row.at("ms"), 120000), read(row.at("wins"), 999999),
                           row.at("flawless").get<bool>()};
                check((next[j].wins > 0) == (next[j].best > 0) && (next[j].wins || !next[j].flawless),
                      "Storm time");
            }
            check(!next[1].wins || next[0].wins, "Storm unlock");
            auto escorts = convoys;
            if (doc.contains("convoy")) {
                auto &campaign = doc.at("convoy");
                check(campaign.is_array() && campaign.size() == 2, "Convoy rows");
                for (int k = 0; k < 2; ++k) {
                    auto &s = campaign.at(k);
                    escorts[k] = {read(s.at("points"), 999999), read(s.at("wins"), 999999),
                                  s.at("perfect").get<bool>()};
                    check(escorts[k].wins ? escorts[k].best > 0 : (!escorts[k].best && !escorts[k].flawless),
                          "Convoy points");
                }
                check(!escorts[1].wins || escorts[0].wins, "Convoy unlock");
            }
            angling::Journal journal;
            if (doc.contains("angling"))
                journal.decode(doc.at("angling"));
            int modules=0,equipped=0;
            auto salvaged=salvage;
            // Version 1 ledgers from before Moonbay contain only the raid scores.
            if (doc.contains("moonbay")) {
                auto &bay = doc.at("moonbay");
                int mask = read(bay.at("owned"), 7), choice = read(bay.at("gear"), 3);
                check(!choice || (mask & (1 << (choice - 1))), "Unknown ship gear");
                auto stats = salvage;
                for (int i = 0; i < 2; ++i) {
                    auto &s = bay.at("scores").at(i);
                    stats[i] = {read(s.at("ms"), i ? 85000 : 120000), read(s.at("wins"), 999999),
                                s.at("flawless").get<bool>()};
                    check(stats[i].wins ? stats[i].best > 0 && mask == 7
                                        : !stats[i].best && !stats[i].flawless,
                          "Bay score");
                }
                check(!stats[1].wins || stats[0].wins, "Bay unlock");
                modules = mask;
                equipped = choice;
                salvaged = stats;
            }
            harbor::Log nextPort;
            if(doc.contains("harbor"))
                nextPort.decode(doc.at("harbor"),seals(journal.known(),modules,escorts[0].wins,next[0].wins));
            port=nextPort;
            owned=modules;
            gear=equipped;
            salvage=salvaged;
            fishing = journal;
            convoys = escorts;
            scores = next;
        } catch (const exception &) {
            blocked = true;
        }
    }
    bool win(bool hard, int ms, bool perfect) {
        check(ms > 0 && ms <= 120000 && (!hard || scores[0].wins), "Storm result");
        auto &row = scores[hard];
        bool faster = !row.best || ms < row.best;
        if (faster)
            row.best = ms;
        row.wins = min(999999, row.wins + 1);
        row.flawless |= perfect;
        save();
        return faster;
    }
    bool equip(int choice) {
        if (!owns(choice))
            return false;
        if (gear != choice) {
            gear = choice;
            save();
        }
        return true;
    }
    bool recover(int mask, bool complete, bool hard, int ms, bool clean) {
        check(mask > 0 && mask <= 7 && (!hard || salvage[0].wins), "Bay cargo");
        if (complete)
            check(mask == 7 && ms > 0 && ms <= (hard ? 85000 : 120000), "Bay time");
        if (!owned)
            for (int id = 1; id <= 3; ++id)
                if (mask & (1 << (id - 1))) {
                    gear = id;
                    break;
                }
        bool changed = (owned | mask) != owned;
        owned |= mask;
        bool faster = false;
        if (complete) {
            auto &s = salvage[hard];
            faster = !s.best || ms < s.best;
            if (faster)
                s.best = ms;
            s.wins = min(999999, s.wins + 1);
            s.flawless |= clean;
        }
        if (changed || complete)
            save();
        return faster;
    }
    bool deliver(bool hard, int points, bool perfect) {
        check(points > 0 && points <= 999999 && (!hard || reinforced()), "Convoy result");
        auto &row = convoys[hard];
        bool high = points > row.best;
        row.best = max(points, row.best);
        row.wins = min(999999, row.wins + 1);
        row.flawless |= perfect;
        save();
        return high;
    }
    void save() {
        if (file.empty() || blocked)
            return;
        failed = true;
        try {
            bool existed = fs::exists(file);
            if ((existed ? fs::last_write_time(file) : fs::file_time_type::min()) != stamp) {
                blocked = true;
                return;
            }
            auto scoreRows = [](const auto &entries) {
                auto rows = json::array();
                for (auto &s : entries)
                    rows.push_back({{"ms", s.best}, {"wins", s.wins}, {"flawless", s.flawless}});
                return rows;
            };
            auto escorts = json::array();
            for (auto &s : convoys)
                escorts.push_back({{"points", s.best}, {"wins", s.wins}, {"perfect", s.flawless}});
            auto tmp = file;
            tmp += L"." + to_wstring(GetCurrentProcessId()) + L".tmp";
            ofstream out(tmp, ios::binary);
            out << json{{"version", 1},
                        {"scores", scoreRows(scores)},
                        {"convoy", escorts},
                        {"angling", fishing.encode()},
                        {"harbor", port.encode()},
                        {"moonbay", {{"owned", owned}, {"gear", gear}, {"scores", scoreRows(salvage)}}}}
                       .dump(2);
            out.close();
            if (out.good() &&
                MoveFileExW(tmp.c_str(), file.c_str(),
                            MOVEFILE_WRITE_THROUGH | (existed ? MOVEFILE_REPLACE_EXISTING : 0))) {
                stamp = fs::last_write_time(file);
                failed = false;
            } else {
                error_code ec;
                fs::remove(tmp, ec);
            }
        } catch (const exception &) {
        }
    }
};
} // namespace storm
