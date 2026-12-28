void belfryWorld() {
    using R = eclipse::Run;
    using C = frost::Chimes;
    auto &r = g.raid;
    auto &f = r.frost;
    const V origin = R::center, facing = flat(scene.forward()).unit();
    V frost = rgb(0x5be6ff), ivory = rgb(0xffecc5), warning = rgb(0xff4936), sun = rgb(0xffb434);
    float t = g.clock, drift = f.frostClock;
    float elapsed = r.wind > 0 ? 1 - r.wind / r.total : 0;
    auto circle = [&](V p, float rad, V c, float a = 1.f) {
        m.draw("fxring", S(rad) * T(p + V{0, .135f, 0}), c, a);
    };
    auto disk = [&](V p, float rad, V c, float a) {
        m.draw("fxSanDisc", S(rad) * T(p + V{0, .103f, 0}), c, a);
    };
    m.draw("bellFloor", T(origin));
    for (int j = 0; j < 16; ++j) {
        float yaw = j * tau / 16;
        V p = origin + dir(yaw) * 15.66f;
        if (dot(p - g.hero.p, facing) < -1.88f)
            continue;
        m.draw("bellBay", Y(yaw) * T(p));
        m.draw("fxmist", S(.84f) * T(p + V{0, 4.83f, 0}), sun, .49f);
        float depth = 30.f + 5.38f * cos(j * 5.43f);
        V ridge = origin + dir(yaw) * depth;
        m.draw("bellIce",
               S({1.9f, 1.f + .66f * sq(sin(j * 2.51f)), 1.23f}) * Y(yaw) * T(ridge + V{0, -3, 0}));
        if (j % 2 == 0)
            m.draw("bellBay", S(1.72f) * Y(yaw) * T(ridge + V{0, 3, 0}));
    }
    int flakes = r.pattern == R::Gale ? 303 : 112;
    for (int j = 0; j < flakes; ++j) {
        float u = fmodf(t * (.21f + .037f * cos(j * 4.1f)) + j * .2173f, 1.f);
        V p =
            origin + dir(j * 2.4f + .18f * t) * (3.5f + 10.8f * abs(sin(7.28f * j))) + V{0, 13 * (1 - u), 0};
        if (dot(p - g.hero.p, facing) < -2.f)
            continue;
        m.draw("fxball", S(.021f + .018f * sq(cos(j * 2.f))) * T(p), ivory, .77f * sin(pi * u));
    }
    m.draw("bellStand", T(origin));
    V core = origin + V{0, 3.49f + .176f * sin(1.85f * t) - (r.stun > 0 ? .72f : 0), 0};
    if (g.enemies.back().hp > 0) {
        float a = .49f * t + drift * .18f;
        V c = r.stun > 0 ? sun : r.lance() ? warning : frost;
        m.draw("bellGear", Y(a) * X(1.47f + .24f * sin(t * .72f)) * Y(.39f * t) * T(core));
        m.draw("bellGear", S(.83f) * Y(-a * 1.53f) * X(.71f) * Y(-.57f * t) * T(core));
        m.draw("bellGem", S(r.stun > 0 ? .76f : .86f) * Y(a * 1.17f) * T(core));
        m.draw("fxmist", S(1.55f + .46f * elapsed) * T(core), c, .48f);
        for (int j = 0; j < 6; ++j) {
            float theta = a + j * tau / 6;
            V q = core + dir(theta) * (2.99f + .14f * sin(t + j)) + V{0, .38f * cos(theta * 3), 0};
            if (r.stun > 0)
                q.y -= 1.54f;
            m.draw("crystal", S({.152f, .56f, .152f}) * Z(.24f) * Y(theta) * T(q), c);
            m.draw("fxmist", S(.41f) * T(q), c, .37f);
        }
        if (r.binds()) {
            V cell = g.enemies[C::cage].p;
            m.draw("bellCage", T(cell));
            line(core, cell + V{0, 3.55f, 0}, .097f, frost, .8f);
            circle(cell, 1.77f, sun);
            m.draw("fxball", S({2.91f, 3.66f, 2.91f}) * T(core), frost, .105f);
            for (int i = 0; i < 32; ++i) {
                float k = fmodf(t * .32f + .682f * i, 1.f);
                V pos = cell + dir(i * 2.4f + 1.58f * t) * 1.33f + V{0, k * 3.16f, 0};
                m.draw("fxball", S(.068f) * T(pos), frost, 1 - k);
            }
        }
    }
    if (f.brace > 0) {
        m.draw("fxball", S({1.45f, 1.62f, 1.45f}) * T(g.hero.p + V{0, 1, 0}), frost, .143f);
        for (int j = 0; j < 3; ++j)
            circle(g.hero.p + V{0, .37f + j * .39f, 0}, 1.19f, frost, .55f);
    }
    if (f.pulse > 0) {
        float u = 1 - f.pulse / .46f;
        V shade = f.reflected ? sun : frost;
        line(f.from, f.to, .105f, shade, 1 - u);
        if (f.reflected) {
            for (int j = 0; j < 7; ++j) {
                float k = sat(2.65f * u - j * .066f);
                V p = mix(f.from, f.to, k);
                m.draw("fxball", S(.235f - .023f * j) * T(p), j == 0 ? ivory : sun, 1 - u);
            }
        }
        m.draw("fxmist", S(1.38f + 1.57f * u) * T(f.to), shade, 1 - u);
    }
    if (r.wind <= 0)
        return;
    if (r.lance()) {
        V target = r.aim + V{0, 1.11f, 0};
        V shade = f.locked ? warning : f.brace ? frost : sun;
        circle(r.aim, 1.55f, shade);
        circle(r.aim, 1.55f * (1 - elapsed), shade, .8f);
        line(core, target, .07f, shade, .77f);
        for (int j = 0; j < 8; ++j) {
            V p = mix(core, target, fmodf(t * .68f + j * .125f, 1.f));
            m.draw("fxball", S(.105f) * T(p), shade, .84f);
        }
        V tip = r.aim + V{0, 5.52f - 2.18f * elapsed, 0};
        m.draw("crystal", S({.224f, .84f, .224f}) * Y(2.1f * t) * T(tip), shade);
        for (int j = 0; j < 4; ++j) {
            V p = tip + dir(j * pi * .5f + t) * .58f;
            line(p, tip + V{0, -1.07f, 0}, .061f, shade, .85f);
        }
    } else if (r.pattern == R::Gale) {
        V p = r.aim;
        disk(p, C::warmth, sun, .26f);
        circle(p, C::warmth, sun);
        circle(p, C::warmth * (1 - elapsed), ivory, .7f);
        for (int k = 0; k < 37; ++k) {
            float u = fmodf(t * .89f + k * .38f, 1.f);
            V q = p + dir(k * 2.37f) * C::warmth * .94f + V{0, .11f + u * 1.52f, 0};
            m.draw("fxmist", S(.41f) * T(q), sun, .76f * (1 - u));
        }
        circle(origin, 12.6f * (1 - elapsed), frost, .62f);
    } else if (r.pattern == R::Blade) {
        float angle = acosf(C::slope);
        disk(origin, 1.05f, warning, .5f);
        for (float yaw : {r.angle, r.angle + pi}) {
            m.draw("fxIceBlade", Y(yaw) * T(origin + V{0, .104f, 0}), warning, .29f + .22f * elapsed);
            V start = origin + V{0, .18f, 0};
            for (float side : {-1.f, 1.f}) {
                V edge = dir(yaw + side * angle);
                line(start, start + edge * 12.6f, .084f, warning, .96f);
                V d = dir(yaw + side * angle * elapsed);
                line(start, start + d * 12.6f, .061f, sun, .76f);
            }
        }
    }
}
