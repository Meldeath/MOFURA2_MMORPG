// The same gate frame controls navigation, score checks, flags and the chart.
inline void harbor::Voyage::render(Meshes &m, Scene &scene, float w, float h) const {
    m.start();
    float t = clock;
    V p = boat.pos(), ahead = dir(boat.yaw);
    bool result = mode == Result, course = mode == Course;
    float speed = sat(boat.speed / 17.7f);
    float reveal = result && raised ? smooth(age / 186.f) : 1.f;
    float tiers = lights() - (1 - reveal);
    float dawn = .20f + .16f * tiers;
    V eye = p - ahead * (9.31f + .84f * speed) + V{0, 5.42f + .51f * speed, 0};
    V look = p + ahead * 8.7f + V{0, .49f, 0};
    if (result) {
        look = tower + V{0, 5.19f + 1.51f * tiers, 0};
        eye = tower + V{12.3f + 1.5f * sin(.22f * age / hz), 6.36f + tiers, -19.41f - 1.35f * tiers};
    }
    eye = look + (eye - look) * max(1.f, 1.48f * h / w);
    scene.camera(eye, look, result ? tower : p, t, .71f, 1.25f, result ? 54 : 58 + 3 * speed, w, h);
    scene.dawn = {.71f, dawn, 0, 0};
    scene.tracks[0] = {p.x, p.z, boat.yaw, speed};
    V focus = goal();
    scene.tracks[1] = {focus.x, focus.z, course && gate < count() ? 0 : dockRange, 0};
    for (int j = 0; j < 3; ++j) {
        scene.tracks[2 + j] = {};
        if (j < hazards()) {
            V q = eddy(j);
            scene.tracks[2 + j] = {q.x, q.z, 3.35f, 0};
        }
    }
    m.draw("vaultWater", S({15, 1, 8}));
    auto visible = [&](V point, float width) {
        V q = point - p;
        return result || dot(q, ahead) > -1.7f ||
               (abs(q.x * ahead.z - q.z * ahead.x) > width + 1.67f && dot(q, ahead) > -11);
    };
    auto light = [&](V q, float scale, unsigned color, float alpha = .66f) {
        m.draw("fxmist", S(scale) * T(q), rgb(color), alpha);
    };
    for (int k = 0; k < 46; ++k) {
        float a = tau * k / 46;
        V q = dir(a) * (146 + 11 * cos(k * 5.83f));
        if (dot(q - eye, scene.forward()) < -21)
            continue;
        m.draw("dawnReef", S({21, 18 + 32 * sq(cos(k * 3.51f)), 23}) * Y(a) * T(q));
        if (k % 5 == 1)
            dawn::garden(m, q * .889f + V{0, 9.7f + 6 * sin(a * 4), 0}, 1.14f, k);
    }
    // Landmarks bound the four usable lanes without putting foliage between camera and boat.
    for (int k = 0; k < 4; ++k) {
        V q = rock(k);
        if (visible(q, 6.8f)) {
            m.draw("dawnReef", S({5.25f, 4.14f, 5.24f}) * Y(k * 2.1f) * T(q));
            if (k == 1 || k == 3)
                m.draw("angPrism", S(1.47f) * Y(k) * T(q + V{0, 1.75f, 0}));
            else
                m.draw("duskMaple", S(.84f) * Y(k) * T(q));
            m.draw("dawnSpire", S(.66f) * T(q + V{0, 3.36f, 0}));
        }
        V n = axis(k), v = side(k), base = outpost(k);
        float angle = k * pi * .5f;
        Mat island = Y(angle) * T(base);
        if (visible(base, 9)) {
            m.draw("dawnReef", S({7.93f, 4.23f, 6.53f}) * island);
            m.draw("angPier", S({1.54f, 1, 1.05f}) * T({0, 0, -5.85f}) * island);
            if (k == 0) {
                m.draw("portMarket", S(1.03f) * T({0, 0, -3.88f}) * island);
                m.draw("dawnDome", S(.89f) * T({0, 3.4f, 1.65f}) * island);
                for (int j = 0; j < 5; ++j)
                    m.draw("dawnTree", S(.79f) * Y(1.51f * j) *
                                           T({(j % 2 ? 1 : -1) * (3.5f + j * .47f), 2.f, j - 1.71f}) *
                                           island);
            }
            if (k == 1) {
                m.draw("bayWreck", S(.82f) * Z(.41f) * Y(1.09f) * T({-.84f, 1.6f, 0}) * island);
                for (float s : {-1.f, 1.f})
                    m.draw("angPrism", S(1.64f) * T({5 * s, 1.73f, -.41f}) * island);
                m.draw("bayCoffer", S(1.34f) * T({0, .48f, -6}) * island);
            }
            if (k == 2) {
                m.draw("duskLight", S(1.77f) * T({0, 2.73f, 0}) * island);
                for (float s : {-1.f, 1.f})
                    m.draw("duskMaple", S(.81f) * T({5 * s, .91f, 2}) * island);
                m.draw("duskBarge", S(.91f) * Y(1.52f) * T({0, .1f, -7.74f}) * island);
            }
            if (k == 3) {
                m.draw("dawnArcade", S(1.4f) * T({0, 1.6f, 0}) * island);
                m.draw("dawnCrest", Z(-t * .42f) * T({0, 10.76f, -.76f}) * island);
                for (float s : {-1.f, 1.f})
                    m.draw("angPrism", S(1.51f) * T({4.8f * s, 1.5f, -1.76f}) * island);
            }
            if (log.best[k])
                m.draw("portLens", S(.75f) * Y(t * 1.2f) * T(base + V{0, 16.84f, .0f}));
        }
        if (visible(pier(k), 4.4f)) {
            for (float s : {-1.f, 1.f}) {
                V pos = pier(k) + v * (s * 5.98f);
                m.draw("bayLamp", S(1.03f) * T(pos));
                light(pos + V{0, .76f, 0}, 1.12f, colors[k]);
                if (k == 0)
                    m.draw("angLotus", S(.85f) * T(pos + n * 2.2f));
            }
            m.draw("fxring", S(dockRange) * T(pier(k) + V{0, .083f, 0}), rgb(colors[k]), .84f);
        }
    }
    if (visible(market, 6)) {
        m.draw("angPier", S(1.51f) * Y(-.64f) * T(market));
        m.draw("portMarket", S(1.22f) * Y(-.64f) * T(market + V{0, .19f, 0}));
        m.draw("duskLight", S(.92f) * T(market + V{2.34f, -.22f, 2.73f}));
    }
    if (visible(tower, 6.69f)) {
        m.draw("portBase", T(tower));
        float y = 1.72f;
        for (int j = 0; j < lights(); ++j) {
            float build = j == lights() - 1 ? reveal : 1.f;
            if (build > .006f)
                m.draw(format("portFloor{}", j),
                       S({1 - j * .065f, build, 1 - j * .065f}) * Y(j * .194f) * T(tower + V{0, y, 0}));
            y += 3.59f * build;
        }
        m.draw("portCrown", T(tower + V{0, y, 0}));
        V core = tower + V{0, y + 2.23f, 0};
        m.draw("portLens", S(.68f + .06f * tiers) * Y(t * 1.19f) * T(core));
        light(core, 2.03f + tiers * .64f, 0xffd477);
        if (lights()) {
            V ray = dir(.76f * t);
            for (int k = 1; k <= 27; ++k) {
                float f = k / 27.f;
                light(core + ray * (f * 23), 1.2f + f * 4.16f, 0xffce85, .19f * (1 - f));
            }
        }
        if (result && raised) {
            for (int j = 0; j < 113; ++j) {
                float f = fmodf(.39f * t + j * .313f, 1.f);
                V s = tower + dir(j * 2.3996f + f) * (3.6f + f * 4.1f) + V{0, 1 + f * (y + 7), 0};
                m.draw("starPoint", S(.29f * sin(pi * f)) * Z(t + j) * T(s), rgb(colors[j % 4]));
            }
        }
    }
    m.draw("fxring", S(dockRange) * T({0, .079f, 0}), rgb(colors[4]), .83f);
    for (int j = 0; j < 12; ++j) {
        V q = dir((j + .5f) * tau / 12) * 8.17f;
        if (abs(q.x) < 3.5f || abs(q.z) < 3.5f)
            continue;
        m.draw("bayLamp", S(.91f) * T(q + V{0, .042f * cos(t + j), 0}));
    }
    if (course) {
        for (int j = gate; j < min(gate + 4, count()); ++j) {
            V q = mark(j), across = edge(j);
            float a = heading(facing(j));
            for (float s : {-1.f, 1.f}) {
                V flag = q + across * (s * post);
                m.draw("portFlag", Y(a + (s < 0 ? pi : 0)) * T(flag));
                light(flag + V{0, 3.69f, 0}, 1.17f, j == gate ? 0xffca5c : 0x5ae9ff);
            }
            V prev = q - across * post;
            for (int l = 1; l <= 34; ++l) {
                float b = l * pi / 34;
                V pos = q - across * (post * cos(b)) + V{0, 5.65f * sin(b), 0};
                if (j == gate || l % 2)
                    orrery::line(m, prev, pos, j == gate ? 6.33f : 2.79f,
                                 rgb(j == gate ? 0xffd263 : 0x72ffee));
                prev = pos;
            }
            if (j == gate) {
                m.draw("starPoint", S(.58f) * Z(t) * T(q + V{0, 3.59f + .21f * cos(t * 3), 0}),
                       rgb(0xffdb78));
                for (int k = 0; k < 21; ++k) {
                    V r = q + across * (post * (k / 10.f - 1));
                    m.draw("fxball", S(.079f) * T(r + V{0, .12f, 0}),
                           rgb(k >= 6 && k <= 14 ? 0x64fff6 : 0xffc784), .89f);
                }
            }
        }
        for (int j = 0; j < hazards(); ++j) {
            V q = eddy(j);
            for (int k = 0; k < 43; ++k) {
                float f = fmodf(k * .316f + t * .71f, 1.f);
                V r = q + dir(k * 2.39f - t * 1.63f) * (3.31f - f * 2.81f);
                m.draw("fxball", S(.09f) * T(r + V{0, .18f + .47f * f, 0}), rgb(0xff683c), 1 - f);
            }
        }
        if (glow)
            for (int k = 0; k < 48; ++k) {
                float f = 1 - glow / 69.f;
                V r = burstAt + dir(k * 2.4f) * (f * 4.92f);
                r.y = .38f + f * (12.67f + 4.95f * sin(k * 2.78f) - 11.86f * f);
                m.draw("starPoint", S(.19f * (1 - f)) * Z(k + t) * T(r), rgb(colors[run]));
            }
    }
    if (!result) {
        boat.draw(m, scene);
        if (ward) {
            m.draw("fxball", S({2.64f, 1.96f, 2.64f}) * T(p + V{0, .62f, 0}), rgb(0x60ffff), .146f);
            m.draw("fxring", S(2.61f) * T(p + V{0, .083f, 0}), rgb(0x56ffe5), .93f);
        }
        if (course && run < lap) {
            V q = p + V{0, 2.41f + .19f * cos(3 * t), 0};
            m.draw("portLens", S(.43f) * Y(1.83f * t) * T(q));
            light(q, 1.18f, colors[run]);
        }
    }
}