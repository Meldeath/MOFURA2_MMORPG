void sanctumWorld() {
    using R = eclipse::Run;
    auto &r = g.raid;
    const V origin = R::center;
    float t = g.clock;
    V gold = rgb(0xffc452), violet = rgb(0xb361ff), red = rgb(0xff361d), aqua = rgb(0x32ffdd);
    m.draw("sanFloor", T(origin));
    for (int k = 0; k < 16; ++k) {
        float yaw = k * tau / 16;
        V p = origin + dir(yaw) * 15.86f;
        if (dot(p - g.hero.p, flat(scene.forward()).unit()) < -2.7f)
            continue;
        m.draw("sanArc", Y(yaw) * T(p));
        float outer = yaw + pi / 16;
        V q = origin + dir(outer) * 34.f;
        m.draw("sanArc", S({2.24f, 1.65f, 1.67f}) * Y(outer) * T(q + V{0, -1.4f, 0}));
        m.draw("fxmist", S(1.51f) * T(p + V{0, 6, 0}), violet, .45f);
    }
    V sun = origin + V{0, 8.75f, 13.82f};
    if (dot(sun - g.hero.p, flat(scene.forward()).unit()) > 0) {
        m.draw("sanSun", S(.8f) * Y(t * .108f) * X(pi * .5f) * T(sun));
        for (int j = 0; j < 32; ++j) {
            float f = t * .47f + j * tau / 32;
            m.draw("fxmist", S(.94f) * T(sun + V{1.94f * sin(f), 1.94f * cos(f), -.14f}), rgb(0xff5021),
                   .21f);
        }
    }
    for (int j = 0; j < 64; ++j) {
        float f = fmodf(t * .24f + j * .787f, 1.f);
        V p = origin + dir(j * 2.39f + .05f * t) * (12.38f + sin(f * pi) * .3f) + V{0, 6.4f * f, 0};
        m.draw("fxball", S(.036f + .04f * sin(pi * f)) * T(p), j % 3 ? gold : violet, sin(pi * f));
    }
    auto ring = [&](V p, float rad, V color, float strength = 1.f) {
        m.draw("fxring", S(rad) * T(p + V{0, .126f, 0}), color, strength);
    };
    auto &boss = g.enemies.back();
    if (r.binds()) {
        creature(boss);
        m.draw("fxball", S({3.28f, 3.72f, 3.28f}) * T(origin + V{0, 2.45f, 0}), violet, .085f);
        for (int j = 0; j < 3; ++j) {
            float f = fmodf(t * .31f + j / 3.f, 1.f);
            ring(origin + V{0, 5.8f * f, 0}, 2.43f + .6f * sin(pi * f), violet, .34f);
        }
        for (int j = R::hounds; j < R::boss; ++j) {
            auto &e = g.enemies[j];
            if (e.hp <= 0)
                continue;
            V p = e.p, from = p + V{0, 2.2f + .16f * sin(3.7f * t + j), 0}, to = origin + V{0, 3.5f, 0};
            m.draw("sanBase", T(p));
            m.draw("sanPrism", Y(1.64f * t) * T(from));
            m.draw("fxmist", S(1.47f) * T(from), rgb(0xff47d9), .68f);
            ring(p, 1.49f, violet);
            line(from, to, .103f, violet, .62f);
            for (int i = 0; i < 6; ++i) {
                float u = fmodf(.71f * t + i / 6.f, 1.f);
                m.draw("fxball", S(.113f) * T(mix(from, to, u)), rgb(0xff84ea), .94f);
            }
        }
    }
    if (r.stun > 0) {
        for (int j = 0; j < 5; ++j) {
            V p = origin + dir(j * tau / 5 + t * 2.18f) * 1.3f + V{0, 5.53f, 0};
            m.draw("starPoint", S(.34f) * Z(t) * T(p), aqua);
        }
        ring(origin, 2.46f, aqua);
    }
    if (r.wind <= 0)
        return;
    V p = r.aim;
    float f = 1 - r.wind / r.total;
    V danger = r.wind < .23f ? gold : red;
    float rad = r.radius();
    auto disc = [&](V center, float radius, V color, float alpha) {
        m.draw("fxSanDisc", S(radius) * T(center + V{0, .106f, 0}), color, alpha);
    };
    if (r.pattern == R::Cross) {
        for (float a : {r.angle, r.angle + pi / 2}) {
            V side = dir(a + pi / 2);
            V base = p + V{0, .125f, 0};
            m.draw("fxbar", S({r.width() * 2, .012f, 24.8f}) * Y(a) * T(base), danger, .2f + .16f * f);
            for (float s : {-1.f, 1.f}) {
                V offset = base + side * (s * r.width()), v = dir(a) * 12.2f;
                line(offset - v, offset + v, .067f, danger, .95f);
                line(base - v + side * (s * r.width() * f), base + v + side * (s * r.width() * f), .054f,
                     gold, .74f);
            }
        }
    } else if (r.pattern == R::Chant) {
        for (int j = 0; j < 9; ++j) {
            float a = t * 1.91f + j * tau / 9;
            V start = p + dir(a) * 6.4f, end = p + V{0, 6.98f, 0};
            line(start, end, .041f, violet, .67f);
            m.draw("fxmist", S(1.21f) * T(mix(start, end, f)), violet, .59f);
        }
        m.draw("fxball", S(.41f + 1.31f * f) * T(p + V{0, 6.98f, 0}), violet, .85f);
        ring(p, 11.8f * (1 - f), violet);
    } else if (r.pattern == R::Halo) {
        m.draw("fxSanHalo", T(origin + V{0, .114f, 0}), danger, .32f);
        disc(p, rad, aqua, .13f);
        ring(p, rad, aqua);
        ring(p, lerp(12.6f, rad, f), red);
    } else {
        bool link = r.pattern == R::Share;
        V c = link ? gold : danger;
        disc(p, rad, c, .19f + .13f * f);
        ring(p, rad, c);
        ring(p, rad * f, c, .61f);
        if (link)
            for (int k = 0; k < 4; ++k) {
                float a = k * pi * .5f;
                V u = dir(a), v = dir(a + pi * .5f);
                V tip = p + u * (rad - .44f - .36f * sin(6 * t)) + V{0, .55f, 0};
                for (float s : {-1.f, 1.f})
                    line(tip, tip + u * .92f + v * (s * .58f), .147f, c, .95f);
            }
        if (r.pattern == R::Starfall) {
            V orb = p + V{0, 1 + 9 * (1 - f * f), 0};
            m.draw("fxball", S(.53f) * T(orb), gold, .93f);
            m.draw("fxmist", S(1.93f) * T(orb), red, .73f);
        }
    }
}
