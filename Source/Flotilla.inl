// The same polyline is used for navigation, the chart, buoys and pursuit.
constexpr V channel[] = {{8590, 0, -467}, {8556, 0, -160}, {8624, 0, 137}, {8816, 0, 285},  {9060, 0, 329},
                         {9300, 0, 312},  {9016, 0, 292},  {8840, 0, 120}, {8850, 0, -164}, {8920, 0, -548},
                         {9160, 0, -790}, {9472, 0, -852}, {9716, 0, -761}};
constexpr int lastBuoy = int(size(channel)) - 1;
constexpr int blockades[] = {2, 5, 8, 11};
constexpr const char *straits[] = {"서쪽 물길", "해류 수문", "제단 해협", "황혼 앞바다"};
inline float channelLength(int end = lastBuoy) {
    float d = 0;
    for (int i = 1; i <= end; i++)
        d += dist(channel[i - 1], channel[i]);
    return d;
}
inline V alongChannel(float m) {
    for (int i = 1; i <= lastBuoy; i++) {
        V a = channel[i - 1], b = channel[i];
        float length = dist(a, b);
        if (m <= length)
            return mix(a, b, m / length);
        m -= length;
    }
    return channel[lastBuoy];
}
inline float channelCourse(float m) {
    return heading(alongChannel(m + 18) - alongChannel(m - 18));
}
constexpr float crateMetres[] = {180, 437, 745, 1090, 1530, 1870, 2145, 2450, 2770, 3045};
inline V supplyCrate(int i) {
    float m = crateMetres[i];
    return alongChannel(m) + dir(channelCourse(m) + pi * .5f) * (i % 2 ? 28.f : -7.f);
}
struct Corsair {
    V p{};
    float hp = 0, life = 0, flash = 0;
    bool flagship = false;
};
struct Fleet {
    bool aboard = false, active = false, follow = false, won = false, lost = false, waiting = false;
    int stage = 0, sunk = 0, blocks = 0, volley = 0;
    float sailed = 0, elapsed = 0, throttle = 0, course = 0, swing = 0, steer = 0, foam = 0;
    float cargo = 100, gun = 0, salvo = 0, ward = 0, shield = 0, repair = 0, alarm = 0, hurt = 0, burst = 0;
    float tracer = 0, blast = 0, panorama = 0, salvageTime = 0, sink = 0;
    int recovered = 0, plating = 0, lastCrate = -1;
    array<bool, size(crateMetres)> taken{};
    int supplyTarget(V p) const {
        int choice = -1;
        float closest = 155;
        for (int i = 0; i < int(taken.size()); i++) {
            if (taken[i] || abs(sailed - crateMetres[i]) > 165)
                continue;
            float d = dist(supplyCrate(i), p);
            if (d < closest) {
                closest = d;
                choice = i;
            }
        }
        return choice;
    }
    V tender = channel[0], impact{}, muzzle{}, wreck{};
    array<Corsair, 5> foes{};
    bool finished() const { return won || lost; }
    int enemies() const {
        int count = 0;
        for (auto &e : foes)
            count += e.hp > 0;
        return count;
    }
    float bearing() const { return channelCourse(sailed); }
    int damage() const {
        int hit = 0;
        for (auto &e : foes)
            if (e.hp > 0)
                hit += e.flagship ? 24 : 7;
        return hit;
    }
    int target(V p) const {
        float nearest = 1e6f;
        int id = -1;
        for (int i = 0; i < int(foes.size()); i++) {
            auto &e = foes[i];
            float d = dist(p, e.p);
            if (e.hp <= 0 || d > 104)
                continue;
            float priority = d + (e.flagship ? 150.f : 0.f);
            if (priority < nearest) {
                nearest = priority;
                id = i;
            }
        }
        return id;
    }
    int incoming() const { return max(0, damage() - plating); }
    const char *grade() const { return cargo >= 90 ? "S" : cargo >= 65 ? "A" : "B"; }
};
