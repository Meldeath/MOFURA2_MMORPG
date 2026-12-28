// Local frame follows the lantern barge. Moving banks, foam and wake use the same distance.
inline void convoy::Run::render(Meshes &m, Scene &scene, float w, float h) const {
    m.start();
    const bool intro = state == Ready || (state == Won && !sinking());
    float t = clock, scroll = intro ? 0 : t * 3.47f;
    V focus = intro ? V{0, 2.46f, 3.2f} : V{0, .28f, 2.23f};
    V eye = intro ? V{1.7f, 5.2f, -11.19f} : V{0, 23.6f, -19.45f};
    eye = focus + (eye - focus) * max(1.f, 1.66f * h / w);
    scene.camera(eye, focus, {}, t, .47f, 1.34f, intro ? 49 : 53, w, h);
    scene.dawn = {1.11f, state == Won ? .77f : stage == 2 ? .05f : .31f, 0, 0};
    scene.tracks[0] = {width, (high - low) * .5f, intro ? 1.f : 0.f, scroll};
    scene.tracks[1] = {bubble.x, bubble.z, ward ? radius() : 0, float(ward) / duration()};
    scene.tracks[2] = {boat.x, boat.z, !cooldown && !sinking() ? radius() : 0.f,
                       dist(boat.pos(), center) <= radius() ? 1.f : 0.f};
    for (int j = 0; j < 2; ++j) {
        scene.tracks[3 + j] = {};
        if (!sinking() && j < int(blasts.size())) {
            auto &b = blasts[j];
            scene.tracks[3 + j] = {b.p.x, b.p.z, blastRadius, sat(b.delay / 159.f)};
        }
    }
    m.draw("vaultWater", S({14, 1, 7}));
    for (int j = 0; j < 21; ++j) {
        float a = j * 2.39996f;
        V p = dir(a) * (80 + 12 * cos(7.7f * j));
        if (p.z < 0)
            continue;
        m.draw("dawnReef", S({16, 15 + 16 * sq(sin(j * 1.2f)), 19}) * Y(a) * T(p));
    }
    for (float sign : {-1.f, 1.f}) {
        // Deterministic scenery avoids visible jumps as each stretch scrolls past.
        for (int j = -2; j < 9; ++j) {
            int id = int(scroll / 10.f) + j;
            float z = id * 10.f - scroll;
            float x = sign * (intro ? 13.3f : 22.56f + 1.33f * sin(id * 3.714f));
            if (intro && z < 0)
                continue;
            V q{x, -.54f, z};
            m.draw("duskMaple", S(1.31f + .17f * sin(id * 7.1f)) * Y(id * 1.33f) * T(q));
            if ((id + 6) % 3 == 1) {
                V beacon{sign * (intro ? 8.41f : 18.95f), -.53f, z - 3.61f};
                m.draw("duskLight", S(1.29f) * T(beacon));
                m.draw("fxmist", S(2.11f) * T(beacon + V{0, 4.39f, 0}), rgb(0xffb84f), .46f);
            } else {
                m.draw("bayCoral", S(.85f) * Y(id * 2.1f) * T(q + V{-1.97f * sign, 0, 3.17f}));
            }
            m.draw("dawnReef",
                   S({8, 7 + 4 * sq(sin(2.72f * id)), 9}) * Y(.56f * id) * T(q + V{sign * 7.37f, 0, 1}));
            if (id % 2 == 0) {
                m.draw("dawnFalls",
                       S({1.84f, 7.38f, 7.9f}) * Y(-sign * pi * .5f) * T(q + V{sign * 3.2f, 8.14f, 5.1f}));
                m.draw("dawnSpire", S(1.35f) * T(q + V{sign * 6.f, 6, 0}));
            }
        }
        if (!intro) {
            for (int j = 0; j < 9; ++j) {
                V q{sign * 16.79f, .09f * sin(j * 4.3f + t * 2), j * 6.0f - fmodf(scroll, 6.f) - 11.84f};
                m.draw("bayLamp", S(.72f) * T(q));
                m.draw("fxmist", S(1.02f) * T(q + V{0, .69f, 0}), rgb(0xffb53e), .36f);
            }
        }
    }
    if (intro || stage == 2) {
        float z = intro ? 31 : 43;
        for (float s : {-1.f, 1.f}) {
            m.draw("dawnSpire", S(1.13f) * T({s * 9.32f, 0, z}));
            m.draw("dawnStandard", S(.96f) * T({s * 6.3f, 9.16f, z - .89f}));
        }
        m.draw("dawnArcade", S(1.86f) * T({0, 0, z}));
        m.draw("dawnCrest", S(.69f) * Z(t * .27f) * T({0, 12.7f, z - 1.91f}));
    }
    auto vessel = [&](V p, float yaw, float scale) {
        float wave = sin(t * 2.06f);
        m.draw("duskBarge", S(scale) * Z(.031f * wave + rattle * .0028f) * X(.017f * cos(t * 1.55f)) *
                                Y(yaw) * T(p + V{0, .084f * wave, 0}));
        auto lamp = p - dir(yaw) * (.55f * scale) + V{0, 3.17f * scale, 0};
        m.draw("fxmist", S(1.27f * scale) * T(lamp), rgb(0xffc147), .49f);
        scene.lights[7] = {lamp.x, lamp.y, lamp.z, 2.f};
    };
    if (intro) {
        vessel({.6f, 0, 1.15f}, 2.25f, 1.33f);
        water::Skiff helper;
        helper.depart();
        helper.x = -3.9f;
        helper.z = .33f;
        helper.time = t;
        helper.yaw = .77f;
        helper.draw(m, scene);
        if (state == Ready) {
            m.draw("duskCrown", S(1.22f) * Z(.023f * sin(t * 1.61f)) * Y(-2.17f) * T({-2.99f, 0, 13.68f}));
            m.draw("duskRam", Y(-2.41f) * T({6.12f, 0, 6.4f}));
        }
        for (int j = 0; j < 75; ++j) {
            float f = fmodf(.061f * t + j * .173f, 1.f);
            float a = j * 2.4f;
            V q{sin(a) * 14, f * 15.f, 6 + 13 * sq(sin(a * .49f))};
            m.draw("bayLamp", S(.3f * (.31f + sin(pi * f))) * T(q));
            m.draw("fxmist", S(.86f) * T(q + V{0, .32f, 0}), rgb(0xff9946), .53f * sin(pi * f));
        }
        return;
    }
    vessel(center, 0, 1);
    for (int j = 0; j < 47; ++j) {
        float f = fmodf(.79f * t + j * .178f, 1.f);
        V q = center + V{(j % 2 ? 1.f : -1.f) * (1.37f + 1.56f * f), .056f, .45f - 7.3f * f};
        m.draw("fxWash", S({.41f + f * .36f, 1, .82f + f * .23f}) * T(q), rgb(0xaffeef), .49f * (1 - f));
    }
    if (offered) {
        m.draw("bayCoffer", S(.97f) * Z(.11f * sin(t * 3)) * T(supply));
        m.draw("fxring", S(2.14f) * T(supply + V{0, .055f, 0}), rgb(0x6effbc), .94f);
        m.draw("fxmist", S(1.56f) * T(supply + V{0, 1.02f, 0}), rgb(0x4dff88), .64f);
    }
    int locked = aim();
    for (int j = 0; j < int(foes.size()); ++j) {
        auto &e = foes[j];
        if (!e.hp) {
            if (e.kind == Crown && sinking()) {
                float f = sat(aftermath / 1.08f);
                m.draw("duskCrown", Z(.77f * f) * X(-.61f * f) * Y(e.yaw) * T(e.p + V{0, -10.1f * f * f, 0}));
                for (int n = 0; n < 4; ++n) {
                    float a = sat((f - .105f * n) * 1.51f);
                    if (a <= 0 || a >= 1)
                        continue;
                    V q = e.p + dir(4.12f * n) * 1.71f;
                    m.draw("fxring", S(5.2f * a) * T(q + V{0, .15f, 0}), rgb(0xffce88), 1 - a);
                    m.draw("fxmist",
                           S((n == 1 ? 5.7f : 3.67f) * sin(a * pi)) * T(q + V{0, 2.2f * a + .82f, 0}),
                           rgb(0xff8127), 1 - a);
                }
            }
            continue;
        }
        const char *key = e.kind == Ram    ? "duskRam"
                          : e.kind == Mine ? "duskMine"
                          : e.kind == Gun  ? "duskGun"
                                           : "duskCrown";
        V q = e.p + V{0, .066f * sin(2.48f * t + e.p.x), 0};
        float r = e.kind == Crown ? 3.78f : e.kind == Mine ? 1.24f : e.kind == Ram ? 1.65f : 2.23f;
        m.draw(key, Z(.041f * sin(t * 3 + e.p.x)) * Y(e.kind == Mine ? 1.81f * t : e.yaw) * T(q),
               e.flash ? V{1.6f, 1.31f, 1.19f} : V{1, 1, 1});
        m.draw("fxring", S(r) * T(e.p + V{0, .056f, 0}), rgb(j == locked ? 0xffd96a : 0xff4b29), .87f);
        if (e.flash || e.kind == Mine)
            m.draw("fxmist", S(e.flash ? 2.1f : 1.21f) * T(q + V{0, 1, 0}),
                   rgb(e.flash ? 0xffc18a : 0xff1634), .48f);
        if (e.kind == Gun || e.kind == Crown) {
            int cadence = interval(e.kind);
            int wait = cadence - e.life % cadence;
            if (wait <= 64 && !sinking()) {
                auto predict = [&](V target, float dx) {
                    V from = q + V{dx, .35f, -.63f};
                    target.y = .29f;
                    for (int k = 0; k < 15; ++k) {
                        V a = mix(from, target, k / 15.f), b = mix(from, target, (k + .57f) / 15.f);
                        orrery::line(m, a, b, wait <= 21 ? 4.1f : 2.6f, rgb(0xff4324));
                    }
                    m.draw("fxmist", S(1.39f - wait * .013f) * T(from + V{0, .84f, 0}), rgb(0xff3d24), .88f);
                };
                predict(center, e.kind == Crown ? -1.36f : 0.f);
                if (e.kind == Crown)
                    predict(boat.pos(), 1.36f);
            }
        }
    }
    for (auto &b : missiles) {
        if (sinking())
            continue;
        V q = b.p + V{0, .42f, 0};
        if (b.reflected) {
            q.y = .94f;
            m.draw("starPoint", S(.57f) * Z(t * 13) * T(q), rgb(0xbbffff));
            m.draw("fxmist", S(1.59f) * T(q), rgb(0x3dffd9), .86f);
            orrery::line(m, q, q - b.velocity * .126f, 9.f, rgb(0x39ffec));
            continue;
        }
        m.draw("fxball", S(.35f) * T(q), rgb(0xff792e), 1);
        m.draw("fxmist", S(1.32f) * T(q), rgb(0xff4f30), .89f);
        orrery::line(m, q, q - b.velocity * .2f, 7.f, rgb(0xff4129));
    }
    if (ward) {
        float pulse = .7f + .3f * cos(t * 8);
        for (int j = 0; j < 54; ++j) {
            V q = bubble + dir(j * tau / 54 + t * .42f) * radius();
            float f = fmodf(.74f * t + j * .213f, 1.f);
            m.draw("starPoint", S(.17f * sin(pi * f)) * Z(t) * T(q + V{0, f * 1.94f, 0}), rgb(0x79ffee));
        }
        m.draw("fxball", S({radius(), 3.31f, radius()}) * T(bubble), rgb(0x3ccecf), .063f * pulse);
    }
    boat.draw(m, scene);
    if (stun)
        m.draw("fxball", S(1.76f) * T(boat.pos() + V{0, .47f, 0}), rgb(0xffc67b), .12f);
    for (auto &r : rays) {
        float f = (r.age + aftermath * 120.f) / 21.f;
        if (f >= 1)
            continue;
        V q = mix(r.p, r.q, f) + V{0, (r.big ? 2.56f : .96f) * sin(pi * f), 0};
        V dye = rgb(r.big ? 0x5cffff : 0xffd279);
        m.draw("starPoint", S(r.big ? .48f : .23f) * Z(t * 12) * T(q), dye);
        m.draw("fxmist", S(r.big ? 1.82f : .83f) * T(q), dye, .71f);
        orrery::line(m, q, q + (r.p - r.q) * .14f, r.big ? 7.f : 3.5f, dye);
    }
    for (auto &s : sparks) {
        float f = (s.age + aftermath * 71.f) / 57.f;
        if (f >= 1)
            continue;
        m.draw("fxring", S(.32f + f * s.radius) * T(s.p + V{0, .08f, 0}), rgb(s.color), 1 - f);
        m.draw("fxmist", S(s.radius * (1 - f)) * T(s.p + V{0, .91f, 0}), rgb(s.color), .81f * (1 - f));
        for (int j = 0; j < 24; ++j) {
            V p =
                s.p + dir(j * 2.4f) * (f * s.radius) + V{0, (1.17f + .69f * sin(j * 6.71f)) * sin(pi * f), 0};
            m.draw("starPoint", S(.21f * (1 - f)) * Z(9 * t + j) * T(p), rgb(s.color));
        }
    }
}
