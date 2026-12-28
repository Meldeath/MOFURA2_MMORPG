void siegeWorld(float t, V camera) {
    using namespace upland;
    auto &r = g.trek;
    auto &s = r.siege;
    for (int n = 0; n < 3; n++) {
        V q = forts[n], o = q + V{0, .15f, 0};
        float distance = (q - camera).length();
        if (distance > 2750)
            continue;
        bool active = s.active && s.site == n, finish = s.finish > 0 && s.site == n;
        bool held = r.log.vanguard[n] != 0;
        V light = rgb(banners[n]), green = rgb(0x48ffe0), red = rgb(0xff4127);
        V color = held && !active ? green : light;
        float lift = .84f * smooth((distance - 42) / 133);
        m.draw(n == 0 ? "fortDeck0" : n == 1 ? "fortDeck1" : "fortDeck2", T(q + V{0, lift, 0}));
        if (distance < 1120)
            m.draw(n == 0 ? "fortWall0" : n == 1 ? "fortWall1" : "fortWall2", T(q));
        if (n == 2) {
            V bank = q + V{0, 0, 34};
            if (distance > 65 || dist(camera, bank) > 10)
                m.draw("fortFlue", T(bank));
            if (distance < 410)
                for (float sign : {-1.f, 1.f})
                    for (int i = 0; i < 16; ++i) {
                        float u = fmodf(t * .25f + i / 16.f, 1.f);
                        V v = bank +
                              V{sign * 3.2f + u * u * 9, 23.5f + u * 21, sin(i * 2.399f + t) * u * 1.47f};
                        m.draw("fxmist", S(2.56f + u * 6.4f) * T(v), i % 3 ? rgb(0xff8d47) : rgb(0xffdbc0),
                               (.32f - .28f * u) * (active ? 1.f : .54f));
                    }
        }
        if (distance > 100) {
            line(o, o + V{0, 145, 0}, .91f, color, .69f);
            m.draw("fxmist", S(16) * T(o + V{0, 73, 0}), color, .69f);
            m.draw("moonGate", S(14.f) * Z(t * .3f) * Y(n * 1.6f + .6f) * T(o + V{0, 76, 0}));
        }
        if (distance > 700)
            continue;
        if (n == 0) {
            for (int j = 0; j < 3; j++) {
                V v = s.turret(j);
                auto &u = s.units[j];
                if ((active && !u.hp) || finish) {
                    m.draw("fxWash", S(3.2f) * T(v + V{0, .13f, 0}), green, .38f);
                    continue;
                }
                float aim = heading((active ? s.strike : q) - v);
                float recoil = active ? s.impact : 0;
                m.draw("fortGun", S({1, 1 - .37f * recoil, 1}) * Y(aim) * T(v));
                if (active && (s.target == j || u.flash > 0)) {
                    m.draw("fxring", S(3.86f) * T(v + V{0, .15f, 0}), u.flash > 0 ? green : light, .74f);
                }
                if (active) {
                    for (float side : {-1.f, 1.f}) {
                        V a = v + dir(aim) * 3.33f + dir(aim + pi / 2) * (.84f * side) + V{0, 5.46f, 0};
                        m.draw("fxmist", S(1.61f + 2 * recoil) * T(a), light, .71f);
                    }
                }
            }
            if (active) {
                V a = s.strike + V{0, .19f, 0};
                float u = s.fraction();
                m.draw("fxSanDisc", S(6.4f) * T(a), red, .19f);
                m.draw("fxring", S(6.4f) * T(a), red, .76f);
                m.draw("fxring", S(6.4f * max(.01f, u)) * T(a), rgb(0xffce47), .59f);
                V rock = a + V{0, 31 * (1 - u * u), 0};
                line(rock, a, .08f, light, .49f);
                m.draw("fxball", S(1.12f) * T(rock), red, .77f);
                m.draw("fxmist", S(3.7f) * T(rock), light, .64f);
            }
        } else if (n == 1) {
            V p = s.source();
            if (dist(camera, p) > 5.f)
                m.draw("fortDam", T(q + V{0, 0, 23}));
            if (dist(camera, p) > 5.f)
                m.draw("fortWheel", Z(t * (active ? .92f : .28f)) * T(p));
            if (distance < 590)
                for (float side : {-1.f, 1.f}) {
                    V mouth = q + V{side * 12, 0, 41};
                    for (int j = 0; j < 12; j++) {
                        float u = j / 11.f;
                        V begin = mouth + V{u * 3.9f, 0, 0};
                        V end = begin + V{.78f, -q.y, 18 + sin(j * .51f + t) * 1.5f};
                        line(begin, end, .43f, light, .53f);
                        m.draw("fxmist", S(5.32f) * T(end), rgb(0xbcf4ff), .39f);
                    }
                }
            if (distance < 185)
                for (int k = 0; k < 66; k++) {
                    float u = fmodf(t * .74f + k * .54321f, 1.f);
                    V w = q + V{sin(2.4f * k) * 7.15f, 16 * (1 - u * u), 22.1f};
                    line(w, w + V{0, -min(w.y - q.y, 1 + u * 2), 0}, .11f, light, .39f);
                    if (u > .76f)
                        m.draw("fxmist", S(1.3f) * T(w), light, .31f);
                }
            if (active) {
                V pad = s.pad() + V{0, .21f, 0};
                V c = s.blue() ? green : s.lock > 0 ? red : rgb(0xffb54c);
                m.draw("fxSanDisc", S(4.2f) * T(pad), c, .25f);
                for (int k = 0; k < 4; k++) {
                    float a = k * tau / 4;
                    V v = pad + dir(a) * 4.2f;
                    line(v, v + V{0, 2.8f, 0}, .093f, c, .59f);
                }
                m.draw("fxring", S(4.2f) * T(pad), c, .8f);
                m.draw("fxring", S(4.2f + 7 * s.wind / s.period) * T(pad), c, .5f);
                V head = p + V{0, 0, -2};
                float u = s.fraction();
                V ball = mix(head, pad, u) + V{0, 7 * sin(u * pi), 0};
                line(pad, head, .079f, c, .42f);
                m.draw("fxmist", S(4.59f) * T(ball), c, .79f);
                m.draw("fxball", S(1.21f) * T(ball), c, .8f);
                if (s.parry > 0)
                    line(s.blast + V{0, 1, 0}, head, .69f, green, s.parry * 1.74f);
            }
        } else {
            m.draw("fortForge", T(q));
            m.draw("emberSeal", S(2.55f) * Y(t * 1.75f) * T(o + V{0, 7 + .65f * sin(t * 2), 0}));
            m.draw("fxmist", S(6) * T(o + V{0, 5, 0}), light, .67f);
            for (int j = 0; j < 3; ++j) {
                if (active && !s.units[j].hp)
                    continue;
                if (finish)
                    continue;
                V foot = active ? s.units[j].p : q + dir(tau * j / 3) * 17;
                V loc = foot + V{0, 1.93f + .32f * sin(t * 3 + j), 0};
                m.draw("fortMine", Z(.32f * sin(t * 5 + j)) * Y(t * 2.4f) * T(loc));
                if (active) {
                    m.draw("fxring", S(2.03f) * T(foot + V{0, .139f, 0}), s.target == j ? green : red, .6f);
                    line(foot + V{0, .19f, 0}, o, .16f, red, .59f);
                    m.draw("fxmist", S(2.3f) * T(loc), red, .36f);
                }
            }
        }
        if (distance > 270)
            continue;
        m.draw("fxring", S(25) * T(o), color, active ? .31f : .12f);
        if (active && s.impact > 0) {
            V p = s.blast + V{0, .2f, 0};
            m.draw("fxring", S(1 + 16 * (.5f - s.impact)) * T(p), red, s.impact);
            m.draw("fxmist", S(8) * T(p + V{0, 1, 0}), rgb(0xff9b56), s.impact * 2);
            for (int j = 0; j < 32; j++) {
                V d = dir(j * 2.41f) * 11 + V{0, float(4 + j % 12), 0};
                line(p + d * (.5f - s.impact), p + d * (.58f - s.impact), .106f, light, s.impact * 2);
            }
        }
        if (finish) {
            for (int j = 0; j < 64; j++) {
                float u = fmodf(t * .43f + j * .853f, 1.f);
                V p = o + dir(j * 2.399f + t * .4f) * (17 + 6 * u) + V{0, u * 17, 0};
                m.draw("fxmist", S(1.72f) * T(p), green, (1 - u) * .76f);
                m.draw("fxball", S(.099f) * T(p), green, 1 - u);
            }
        }
    }
}