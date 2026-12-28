void fleetWorld(float t) {
    using namespace upland;
    const auto &s = g.trek.fleet;
    V p = g.hero.p, aqua = rgb(0x58f6ff), foam = rgb(0xbfffff), hot = rgb(0xff4d26), coin = rgb(0xffcc5c);
    auto boat = [&](const char *key, V at, float angle, float scale, float speed, float bank) {
        if (dist(at, p) > 1050)
            return;
        float u = t * 1.83f + at.x * .017f;
        Mat world = S(scale) * Z(bank + .028f * sin(u)) * X(.019f * sin(u * 1.21f) - .024f * speed) *
                    Y(angle) * T(at + V{0, .19f + .14f * cos(u), 0});
        m.draw(key, world);
        if (dist(at, p) > 260)
            return;
        m.draw("fxWash", S({4.81f * scale, 1, 9.63f * scale}) * Y(angle) * T(at + V{0, .14f, 0}), foam, .46f);
        for (float side : {-1.f, 1.f}) {
            V across = dir(angle + pi / 2) * side;
            V aft = dir(angle) * -1;
            for (int i = 0; i < 19; i++) {
                float v = fmodf(t * .94f + i / 19.f, 1.f);
                V q = at + aft * (scale * (v * 12 - 3) + v * v * speed * 21) +
                      across * (scale * (2.19f + v * 1.35f) + speed * v * 5);
                q.y = .13f + .063f * sin(t * 7.21f + i);
                m.draw("fxWash",
                       S({(.54f + speed * 1.33f + v) * scale, 1, (1.42f + v * 2.9f) * scale}) * Y(angle) *
                           T(q),
                       foam, (1 - v) * (.42f + .54f * speed));
                if (speed > .16f) {
                    q.y += .22f + speed * 1.13f * sin(pi * v);
                    m.draw("fxmist", S(.52f + .43f * v) * T(q), foam, (1 - v) * speed * .44f);
                }
            }
        }
    };
    float power = sat(abs(s.throttle) * .029f);
    boat("tideCutter", p, s.course, 1, power, -.093f * s.steer * power);
    for (float side : {-1.f, 1.f}) {
        V jet = p - dir(s.course) * 5.98f + dir(s.course + pi / 2) * (side * 2.78f) + V{0, 1.21f, 0};
        m.draw("fxmist", S(1.25f) * T(jet), aqua, .59f);
        for (int i = 1; i <= 18 && s.throttle > 0; i++) {
            float v = i / 18.f;
            V q = jet - dir(s.course) * (v * (3 + 15 * power));
            q.y -= v * (2 - v) * 1.1f;
            m.draw("fxmist", S(.56f + 1.15f * v) * T(q), aqua, (1 - v) * power * .56f);
        }
    }
    for (int j = 1; j <= lastBuoy; j++) {
        V q = channel[j], axis = dir(heading(q - channel[j - 1]) + pi / 2);
        if (dist(q, p) > 780)
            continue;
        for (float sign : {-1.f, 1.f}) {
            V x = q + axis * (sign * 24);
            m.draw("tideBuoy", T(x + V{0, sin(t * 2.1f + j) * .23f, 0}));
            m.draw("fxmist", S(2.6f) * T(x + V{0, 3.85f, 0}), aqua, .7f + .28f * sin(t * 3.4f));
        }
    }
    int supply = s.supplyTarget(p);
    if (s.active && (supply >= 0 || s.salvageTime > 0)) {
        bool hook = s.salvageTime > 0;
        int n = hook ? s.lastCrate : supply;
        V q = supplyCrate(n), green = rgb(0x53ffb0);
        if (hook) {
            float u = 1 - s.salvageTime / .58f;
            q = mix(q, p, u) + V{0, 3 + sin(u * pi) * 7, 0};
            line(p + V{0, 3, 0}, q, .068f, green, .91f);
        } else {
            m.draw("fxring", S(6.8f) * T(q + V{0, .24f, 0}), green, .81f);
            line(q, q + V{0, 13, 0}, .095f, green, .71f);
            q.y = .7f + .28f * sin(t * 3);
        }
        m.draw("bayCoffer", S(3.12f) * Z(.13f * sin(t * 2.16f)) * Y(channelCourse(crateMetres[n])) * T(q));
        m.draw("fxmist", S(3.8f) * T(q + V{0, 2, 0}), green, .53f);
    }
    if (dist(p, s.tender) < 1050) {
        bool moving = s.active && !s.waiting && !s.enemies();
        boat("tideTender", s.tender - V{0, s.sink * s.sink * 15, 0}, s.bearing(), 1.24f, moving ? .79f : 0,
             -.98f * s.sink);
        m.draw("fxring", S(12.7f) * T(s.tender + V{0, .21f, 0}),
               s.shield > 0 ? aqua
               : s.hurt > 0 ? hot
                            : coin,
               .72f * (1 - s.sink));
        if (s.shield > 0) {
            for (int i = 0; i < 6; i++)
                m.draw("fxring",
                       S(15.5f) * X(pi * .5f) * Y(i * pi / 6 + t * .43f) * T(s.tender + V{0, 2.3f, 0}), aqua,
                       .58f);
            for (int i = 0; i < 32; i++) {
                float u = fmodf(i / 32.f + t * .51f, 1.f);
                V q = s.tender + dir(i * 2.4f + t) * sqrtf(1 - u * u) * 15.5f + V{0, 2 + 15.5f * u, 0};
                m.draw("fxmist", S(1.69f) * T(q), aqua, .53f * sin(pi * u));
            }
        }
    }
    auto arc = [&](V a, V b, float u, float lift, V light, float thickness) {
        auto at = [&](float v) { return mix(a, b, v) + V{0, 4 * v * (1 - v) * lift, 0}; };
        for (int i = 1; i <= 9; i++) {
            float k = u - .039f * i;
            if (k >= 0)
                line(at(k), at(k + .039f), thickness, light, 1 - i * .083f);
        }
        m.draw("fxmist", S(thickness * 9) * T(at(u)), light, .94f);
        m.draw("fxball", S(thickness * 2) * T(at(u)), rgb(0xfff3cd), 1);
    };
    int locked = s.target(p);
    for (int j = 0; j < int(s.foes.size()); j++) {
        auto &e = s.foes[j];
        if (e.hp <= 0)
            continue;
        float scale = e.flagship ? 1.66f : 1.f;
        boat(e.flagship ? "tideFlagship" : "tideRaider", e.p, heading(s.tender - e.p), scale, .32f, 0);
        m.draw("fxring", S(7.6f * scale) * T(e.p + V{0, .17f, 0}), locked == j ? coin : hot, .88f);
        V gun = e.p + V{0, 3.32f * scale, 0};
        if (e.flash > 0)
            m.draw("fxmist", S(6.1f) * T(gun), coin, e.flash * 5.1f);
        if (s.alarm > 0 && s.alarm < 1.65f) {
            V hit = s.tender + V{0, 4.6f, 0};
            line(gun, hit, .064f, hot, .61f);
            if (s.alarm < .84f)
                arc(gun, hit, 1 - s.alarm / .84f, 11, hot, .29f);
            m.draw("fxmist", S(3.61f) * T(gun), hot, .76f);
        }
        if (s.burst > 0)
            arc(p + V{0, 3, 0}, gun, 1 - s.burst / .83f, 14, aqua, .31f);
    }
    if (s.tracer > 0)
        arc(s.muzzle, s.impact, 1 - s.tracer / .26f, 3.4f, coin, .23f);
    auto explosion = [&](V at, float u) {
        m.draw("fxring", S(19 * u) * T(at + V{0, .27f, 0}), coin, .9f * (1 - u));
        m.draw("fxmist", S(9 * (1 + u)) * T(at + V{0, 4, 0}), hot, 1 - u);
        for (int j = 0; j < 40; j++) {
            V q = at + dir(j * 2.4f) * (u * (4 + j % 10)) + V{0, 2 + u * (12 + (j % 8) * 3) - 14 * u * u, 0};
            m.draw("fxmist", S(.82f + 2.28f * u) * T(q), j % 3 ? hot : coin, .86f * (1 - u));
            m.draw("fxball", S(.24f * (1 - u)) * T(q), coin, 1 - u);
        }
    };
    if (s.blast > 0)
        explosion(s.wreck, 1 - s.blast / .91f);
    if (s.hurt > 0)
        explosion(s.tender, 1 - s.hurt / .81f);
}
