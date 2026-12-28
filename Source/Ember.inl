// Shared geometry for the combat simulation, world effects, map and HUD.
constexpr V altar{9376, 144, -208};
constexpr float rim = 25.f;
constexpr int focusBoss = -2;
inline bool atAltar(V p) {
    return dist(p, altar) <= rim && abs(p.y - altar.y) < 1.3f;
}
struct Heart {
    enum Cast { Rest, Comets, Surge, Halo, Beams, Seal };
    bool active = false, heroic = false, revived = false;
    int phase = 0, cycle = 0, seals = 0, damage = 0;
    Cast cast = Rest, burst = Rest;
    float hp = 0, elapsed = 0, remain = 0, duration = 1, angle = 0, flash = 0, impact = 0, finish = 0;
    V target{}, rune{};
    float life() const { return heroic ? 8100.f : 5400.f; }
    float limit() const { return heroic ? 88.f : 100.f; }
    float fraction() const { return sat(1 - remain / duration); }
    float lineWidth() const { return heroic ? 3.2f : 2.55f; }
    float radius() const { return heroic ? 6.9f : 5.6f; }
    int rocks() const { return heroic ? 5 : 3; }
    V rock(int i) const { return i ? altar + dir(angle + tau * (i - 1) / (rocks() - 1)) * 13.5f : target; }
    const char *label() const {
        switch (cast) {
        case Comets:
            return "낙성";
        case Surge:
            return "태양 폭발";
        case Halo:
            return "월식 고리";
        case Beams:
            return "십자 광선";
        case Seal:
            return "봉인 해제";
        default:
            return "동력 충전";
        }
    }
    bool exposed(V p) const {
        V v = flat(p - altar);
        switch (cast) {
        case Comets:
            for (int i = 0; i < rocks(); i++)
                if (dist(p, rock(i)) <= radius())
                    return true;
            return false;
        case Surge:
            return v.length() <= 12;
        case Halo:
            return v.length() >= 9;
        case Beams:
            return min(abs(dot(v, dir(angle))), abs(dot(v, dir(angle + pi / 2)))) <= lineWidth();
        default:
            return false;
        }
    }
    void set(Cast next, float seconds) {
        cast = next;
        remain = duration = seconds;
    }
    void castNext(V p) {
        static constexpr Cast order[] = {Comets, Surge, Halo, Beams, Comets, Beams, Surge, Halo};
        Cast next = order[cycle++ % 8];
        angle = heading(p - altar);
        target = {p.x, altar.y, p.z};
        set(next, (next == Comets  ? 2.15f
                   : next == Beams ? 2.53f
                                   : 2.8f) -
                      (heroic ? .33f : 0) - phase * .13f);
    }
    void seal(float grace = 0) {
        rune = altar + dir((phase == 1 ? -1.f : 1.f) * (seals == 2 ? 2.43f : .98f)) * 13.f;
        set(Seal, (heroic ? 5.f : 7.5f) + grace);
    }
};
