// The same world points drive current forces, water shading and radar.
inline void bay::Voyage::render(Meshes &m, Scene &scene, float w, float h) const {
    m.start();
    float t = clock;
    V p = boat.pos();
    bool intro = state == Briefing || state == Won;
    V look = intro ? V{0, 2.79f, 3.2f} : p + V{0, 0, .6f};
    V eye = intro ? V{-1.46f, 5.85f, -12.8f} : look + V{0, 18.8f, -15.6f};
    eye = look + (eye - look) * max(1.f, 1.48f * h / w);
    scene.camera(eye, look, p, t, .47f, 1.18f, intro ? 51 : 55, w, h);
    scene.dawn = {1.42f, hard ? .12f : .42f, 0, 0};
    scene.tracks[0] = {radius, port, intro ? 1.f : 0.f, swirl};
    scene.tracks[1] = {sonar.x, sonar.z, sweep(), float(ping) / 156};
    for (int k = 0; k < 4; ++k) {
        V v = vortex(k);
        scene.tracks[2 + k] = {v.x, v.z, danger(), !intro && k < hazards() ? 1.f : 0.f};
    }
    scene.tracks[6] = {p.x, p.z, ward ? 1.f : 0.f, gas ? 1.f : 0.f};
    m.draw("vaultWater", S({14, 1, 7}));
    for (int k = 0; k < 40; ++k) {
        float a = k * 2.39996f;
        V q = dir(a) * (89 + 13 * sin(k * 1.84f));
        m.draw("dawnReef", S({15, 12 + 22 * sq(cos(k * .67f)), 14}) * Y(a) * T(q));
        if (k % 5 == 0)
            dawn::garden(m, q * .79f + V{0, 8 + 4 * cos(a), 0}, .74f, k);
    }
    for (int j = 0; j < 27; ++j) {
        float a = j * tau / 27;
        V q = dir(a) * (51 + 3 * sin(j * 3.4f));
        if (dot(q - eye, scene.forward()) < 2 || dist(q, p) > 68)
            continue;
        m.draw("bayCoral", S(1.24f + .57f * cos(j * 13.1f)) * Y(a + pi) * T(q));
        if (j % 3 == 2)
            m.draw("dawnSpire", S(.87f) * Y(a) * T(q * 1.14f));
    }
    auto chest = [&](V q, float a, float scale, int k) {
        V c = rgb(hue[k]);
        float motion = sin(t * 2.52f + q.x);
        q.y += .085f * motion;
        m.draw("bayCoffer", S(scale) * Z(.069f * motion) * Y(a) * T(q));
        m.draw("fxmist", S(1.51f * scale) * T(q + V{0, 1.16f * scale, 0}), c, .34f);
        for (int j = 0; j < 16; ++j) {
            float f = fmodf(.49f * t + j * .0617f, 1.f);
            V spot = q + (dir(j * 2.39f + f) * 1.03f + V{0, 2.52f * f, 0}) * scale;
            m.draw("starPoint", S(.095f * scale * sin(pi * f)) * Z(j + t) * T(spot), c);
        }
    };
    if (intro) {
        m.draw("bayWreck", S(.91f) * Z(-.24f) * X(.094f) * Y(.94f) * T({1.1f, -1.47f, 9.3f}));
        for (float s : {-1.f, 1.f}) {
            m.draw("bayCoral", S(1.43f) * Y(s * .41f) * T({s * 8.48f, 0, 5}));
            m.draw("bayLamp", S(.92f) * T({s * 5.51f, .074f * sin(2 * t + s), -.87f}));
        }
        for (int j = 0; j < 3; ++j)
            if (state == Won || j == 0)
                chest({2.59f - j * 2.59f, .10f, 1.59f}, -.39f + j * .42f, 1.12f, j);
        if (state == Briefing) {
            water::Skiff display;
            display.depart();
            display.x = -1.49f;
            display.z = 1.87f;
            display.time = t;
            display.yaw = 1.03f;
            display.draw(m, scene);
        }
        return;
    }
    for (int k = 0; k < 3; ++k) {
        V q = wreck(k);
        if (dot(q - eye, scene.forward()) > 9)
            m.draw("bayWreck",
                   Z((k % 2 ? .29f : -.35f)) * X(.12f) * Y(headingTo(k) + 1.09f) * T(q + V{0, -1.62f, 0}));
        auto &c = boxes[k];
        if (!banked(k) && c.seen) {
            V point = c.p + V{0, -1.18f * sq(c.rise / 106.f), 0};
            chest(point, c.yaw, .99f, k);
            if (tow != k) {
                m.draw("fxring", S(1.74f + .13f * sin(t * 3)) * T(c.p + V{0, .055f, 0}), rgb(hue[k]), .82f);
                for (int i = 0; i < 3; ++i) {
                    float f = fmodf(t * .58f + i / 3.f, 1.f);
                    m.draw("fxring", S(1.48f - .87f * f) * T(c.p + V{0, .13f + 1.8f * f, 0}), rgb(hue[k]),
                           .34f * (1 - f));
                }
            }
        }
        if (banked(k)) {
            float a = 2.15f + k * 1.01f;
            float f = k == last ? smooth((183 - arrival) / 104.f) : 1.f;
            V anchor = mix(pulse, dir(a) * 3.17f, f);
            chest(anchor, -a, lerp(.99f, .64f, f), k);
        }
    }
    for (int k = 0; k < 10; ++k) {
        float a = k * tau / 10 - .31f;
        V q = dir(a) * port + V{0, .078f * sin(2.31f * t + k), 0};
        if (dist(q, p) < 1.8f || (tow >= 0 && dist(q, boxes[tow].p) < 1.7f))
            continue;
        m.draw("bayLamp", S(.68f) * T(q));
        m.draw("fxmist", S(.83f) * T(q + V{0, .76f, 0}), rgb(0xffb53c), .68f);
    }
    for (int k = 0; k < hazards(); ++k) {
        V q = vortex(k);
        for (int j = 0; j < 64; ++j) {
            float a = j * 2.4f + t * (k % 2 ? -1 : 1);
            float f = fmodf(j * .242f + .47f * t, 1.f);
            V at = q + dir(a + f * 2.2f) * (4.94f - 3.15f * f);
            at.y = .11f + .5f * f * sin(pi * f);
            m.draw("fxball", S(.093f * sin(pi * f)) * T(at), rgb(0xffc996), .88f);
        }
        m.draw("fxmist", S(2.37f) * T(q + V{0, .05f, 0}), rgb(0xff355b), .31f);
    }
    if (tow >= 0) {
        V from = p + V{0, 1.03f, 0}, to = boxes[tow].p + V{0, 1.13f, 0};
        float slack = sat(1 - dist(from, to) / 4.7f);
        V prev = from;
        for (int i = 1; i <= 16; ++i) {
            float f = i / 16.f;
            V q = mix(from, to, f) - V{0, .98f * slack * sin(f * pi), 0};
            orrery::line(m, prev, q, 5.7f, rgb(i % 2 ? 0xffb239 : 0xffecae));
            prev = q;
        }
    }
    if (arrival) {
        float f = 1 - arrival / 183.f;
        for (int k = 0; k < 56; ++k) {
            V q = pulse + dir(k * 2.39996f) * (f * (2 + 3 * sq(sin(k * 7.2f))));
            q.y = .48f + f * (13.f + 3 * cos(k * 3.4f) - 15 * f);
            m.draw("starPoint", S(.17f * (1 - f)) * Z(t + k) * T(q), rgb(hue[last]));
        }
    }
    boat.draw(m, scene);
    if (ward || safe) {
        V c = rgb(ward ? 0x78fff0 : 0xffbf63);
        m.draw("fxball", S(2.08f) * T(p + V{0, .48f, 0}), c, .125f);
        if (tow >= 0 && ward)
            m.draw("fxball", S(1.57f) * T(boxes[tow].p + V{0, .4f, 0}), c, .115f);
    }
}
