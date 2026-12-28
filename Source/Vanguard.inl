// Three independent operations on the inner sea. Positions are also used to build their islands.
constexpr V forts[] = {{8704, 46, -360}, {9424, 30, 336}, {9824, 68, -704}};
constexpr const char *fortNames[] = {"잔화 포대", "해류 수문", "황혼 용광로"};
constexpr const char *fortOrders[] = {"포격을 피하며 포탑 3기 파괴", "푸른 빛이 켜질 때 F로 4회 반사",
                                      "폭뢰를 요격해 용광로 방어"};
constexpr const char *aids[] = {"보스에게 주는 피해 +15%", "봉인 해제 시간 +2초", "전투당 1회 자동 부활"};
constexpr unsigned banners[] = {0xff743b, 0x29e3f0, 0xffc754};
constexpr float deadlines[] = {70, 45, 55};
constexpr int fortCode(int i) {
    return -3 - i;
}
constexpr int fortIndex(int k) {
    return k >= -5 && k <= -3 ? -3 - k : -1;
}
inline int fortNear(V p, float distance = 25.f) {
    for (int i = 0; i < 3; ++i)
        if (dist(p, forts[i]) <= distance)
            return i;
    return -1;
}
inline int fortFloor(V p) {
    int i = fortNear(p);
    return i >= 0 && abs(forts[i].y - p.y) < 1.1f ? i : -1;
}
struct Siege {
    int site = -1;
    bool active = false;
    float elapsed = 0, finish = 0, wind = 0, period = 0, impact = 0, parry = 0, lock = 0, flash = 0;
    int round = 0;
    int progress = 0, wave = 0, hull = 3, target = -1, damage = 0;
    V strike{}, blast{};
    struct Device {
        V p{};
        int hp = 0;
        float flash = 0;
    };
    array<Device, 3> units{};
    float fraction() const { return sat(1 - wind / max(.01f, period)); }
    V turret(int j) const { return forts[0] + dir(tau * j / 3) * 14; }
    V source() const { return forts[1] + V{0, 9, 21}; }
    V pad() const {
        constexpr V steps[] = {{-8, 0, -8}, {8, 0, -5}, {-7, 0, 6}, {9, 0, 4}};
        return forts[1] + steps[round % 4];
    }
    bool blue() const { return wind <= .68f && wind > 0 && lock <= 0; }
    bool canReflect(V p) const { return blue() && dist(p, pad()) <= 4.2f; }
    V port(int index) const { return forts[2] + dir(tau * index / 3 + .66f * wave) * 22; }
    int goal() const { return site == 0 ? 3 : site == 1 ? 4 : 9; }
    void countdown(float seconds) { wind = period = seconds; }
    void launch(int waveNo) {
        wave = waveNo;
        for (int i = 0; i < 3; ++i)
            units[i] = {port(i), 190 + wave * 36};
    }
    // Only live, grounded machinery blocks movement. The center of the dam is a passage.
    V slide(V p) const {
        int n = fortNear(p, 47);
        if (n < 0)
            return p;
        V q = forts[n];
        auto push = [&](V center, float radius, float height) {
            V d = flat(p - center);
            if (p.y > center.y + height || d.length() >= radius)
                return;
            p += (d.length() > .002f ? d.unit() : V{0, 0, -1}) * (radius - d.length());
        };
        for (int j = 0; j < 8; j++)
            for (int k = -2; k <= 2; k++)
                push(q + dir((j + .5f) * tau / 8 + k * .09f) * 36.4f, 1.25f, 1.6f);
        if (n == 0) {
            for (int j = 0; j < 3; ++j)
                if (site != 0 || (!active && !finish) || (active && units[j].hp > 0))
                    push(turret(j), 3.52f, 5.5f);
        } else if (n == 1) {
            for (float side : {-1.f, 1.f}) {
                push(q + V{side * 10, 0, 23}, 2.9f, 17);
                push(q + V{side * 16, 0, 23}, 2.9f, 12);
            }
            if (p.y >= q.y + 1.4f && p.y < q.y + 17.8f && abs(p.x - q.x) < 7.4f &&
                abs(p.z - q.z - 21) < 2.51f) {
                p.z = q.z + (p.z < q.z + 21 ? 18.49f : 23.51f);
            }
        } else {
            push(q, 3.42f, 5);
            for (float side : {-1.f, 1.f})
                push(q + V{side * 3.2f, 0, 34}, 3.23f, 23.6f);
        }
        return p;
    }
    int nearest(V p) const {
        int j = -1;
        for (int i = 0; i < 3; i++)
            if (units[i].hp > 0 && (j < 0 || dist(p, units[i].p) < dist(p, units[j].p)))
                j = i;
        return j;
    }
};
