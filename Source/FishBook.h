#pragma once
namespace angling {
inline constexpr const char *places[] = {"연꽃 나루", "단풍 여울", "수정 호수"};
inline constexpr const char *species[] = {"꽃비단잉어", "청옥날치", "해오름용어",   "복숭아돔",  "호박송어",
                                          "붉은왕관돔", "달빛은어", "자수정나비어", "별고래용어"};
inline constexpr int maximum[] = {412, 655, 1132, 489, 770, 1298, 534, 825, 1554};
inline constexpr unsigned hues[] = {0xffac79, 0x67ffde, 0xffdb80, 0xffb3cf, 0xffbf61,
                                    0xff8c77, 0x94e7ff, 0xd9a8ff, 0x89fff2};
struct Journal {
    struct Entry {
        int best = 0, count = 0;
    };
    array<Entry, 9> fish{};
    int shells = 0;
    bool silk = false, spool = false;
    int known() const {
        int total = 0;
        for (auto &q : fish)
            total += q.count > 0;
        return total;
    }
    int seen(int spot) const {
        int total = 0;
        for (int k = 0; k < 3; ++k)
            total += fish[spot * 3 + k].count > 0;
        return total;
    }
    bool allWaters() const { return seen(0) && seen(1) && seen(2); }
    bool master() const { return known() == 9; }
    bool unlocked(int id) const { return id % 3 != 2 || (fish[id - 2].count && fish[id - 1].count); }
    bool buy(int option) {
        if (option < 1 || option > 2)
            return false;
        bool &item = option == 1 ? silk : spool;
        int price = option == 1 ? 8 : 12;
        if (item || shells < price)
            return false;
        shells -= price;
        item = true;
        return true;
    }
    bool land(int id, int mm, int reward) {
        check(id >= 0 && id < 9 && unlocked(id) && mm > 0 && mm <= maximum[id] && reward > 0 && reward < 32,
              "Angling catch");
        auto &q = fish[id];
        bool record = q.best < mm;
        q.best = max(q.best, mm);
        q.count = min(q.count + 1, 999999);
        shells = min(shells + reward, 999999);
        return record;
    }
    json encode() const {
        auto rows = json::array();
        for (auto &q : fish)
            rows.push_back({q.best, q.count});
        return json{{"fish", rows}, {"shells", shells}, {"silk", silk}, {"spool", spool}};
    }
    void decode(const json &doc) {
        auto &rows = doc.at("fish");
        check(rows.is_array() && rows.size() == 9, "Angling journal");
        auto number = [](const json &x, int limit) {
            check(x.is_number_integer() && x >= 0 && x <= limit, "Angling journal range");
            return x.get<int>();
        };
        Journal next;
        next.shells = number(doc.at("shells"), 999999);
        next.silk = doc.at("silk").get<bool>();
        next.spool = doc.at("spool").get<bool>();
        for (int j = 0; j < 9; ++j) {
            auto &row = rows.at(j);
            check(row.is_array() && row.size() == 2, "Angling entry");
            auto &entry = next.fish[j];
            entry = {number(row.at(0), maximum[j]), number(row.at(1), 999999)};
            check(bool(entry.best) == bool(entry.count) && (!entry.best || next.unlocked(j)),
                  "Angling record");
        }
        *this = next;
    }
};
} // namespace angling
