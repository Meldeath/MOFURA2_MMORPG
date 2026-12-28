#pragma once
namespace harbor {
struct Log {
    // Slots 0..3 are the return routes, slot 4 is the open regatta.
    array<int, 5> best{};
    int cargo = -1;
    int lights() const {
        return int(count_if(best.begin(), best.begin() + 4, [](int x) { return x > 0; }));
    }
    bool restored() const { return lights() == 4; }
    bool finish(int run, int ms) {
        check(run >= 0 && run <= 4 && ms > 0 && ms <= 86400000 && (run == 4 ? cargo == -1 : run == cargo),
              "Harbor result");
        bool faster = !best[run] || ms < best[run];
        if (faster)
            best[run] = ms;
        cargo = -1;
        return faster;
    }
    json encode() const { return json{{"cargo", cargo}, {"ms", best}}; }
    void decode(const json &data, int earned) {
        auto read = [](const json &v, int low, int high) {
            check(v.is_number_integer() && v >= low && v <= high, "Harbor record range");
            return v.get<int>();
        };
        int parcel = read(data.at("cargo"), -1, 3);
        const auto &rows = data.at("ms");
        check(rows.is_array() && rows.size() == 5 && (parcel < 0 || (earned & (1 << parcel))),
              "Harbor record");
        array<int, 5> decoded{};
        for (int j = 0; j < 5; ++j) {
            decoded[j] = read(rows.at(j), 0, 86400000);
            check(j == 4 || !decoded[j] || (earned & (1 << j)), "Harbor route unavailable");
        }
        cargo = parcel;
        best = decoded;
    }
};
} // namespace harbor