// The rod, float, shoals and their water rings use the simulation coordinates.
inline void angling::Session::render(Meshes &m, Scene &scene, float w, float h) const {
    m.start();
    float t = clock;
    bool inspect = journal || phase == Landed;
    int index = display(), place = index / 3;
    bool hookedNow = !inspect && phase == Fight;
    float day = place == 0 ? .92f : place == 1 ? .32f : .028f;
    V focus = inspect ? V{0, 2.12f, 4.5f} : V{0, .38f, 6.7f};
    V eye = inspect ? V{0, 3.57f, -6.9f} : V{0, 10.27f, -10.21f};
    eye = focus + (eye - focus) * max(1.f, 1.62f * h / w);
    scene.camera(eye, focus, focus, t, day, 1.08f, inspect ? 40 : 51, w, h);
    scene.dawn = {.84f, day, float(place), hookedNow ? 1.f : 0.f};
    for (int j = 0; j < 4; ++j)
        scene.tracks[j] = {};
    m.draw("vaultWater", S({14, 1, 7}));
    for (int j = 0; j < 24; ++j) {
        float a = (j - 11.5f) * .147f;
        V p = dir(a) * (70 + 16 * sin(j * 7.27f));
        m.draw("dawnReef", S({15, 18 + 9 * cos(1.83f * j), 15}) * Y(a) * T(p));
    }
    if (place == 0) {
        dawn::garden(m, {-11, 6.7f, 36}, .89f, 1);
        dawn::garden(m, {10.9f, 8.38f, 39}, 1.02f, 2);
    } else if (place == 1) {
        m.draw("dawnArcade", S(1.51f) * T({0, 0, 32}));
        m.draw("dawnCrest", S(.87f) * Z(.18f * t) * T({0, 10.9f, 30.23f}));
    } else {
        m.draw("angPrism", S(3.02f) * T({0, 0, 38}));
        for (int k = 0; k < 3; ++k)
            m.draw("fxring", S(3.f + .41f * k) * X(.22f) * Y(t * .4f) * T({0, 6.7f + k * 1.23f, 38}),
                   rgb(0x9af5ff), .77f);
    }
    for (float side : {-1.f, 1.f}) {
        for (int j = 0; j < 7; ++j) {
            float z = 1.2f + j * 5.4f;
            V p{side * ((inspect ? 12.6f : 14.88f) + sin(j * 2.f) + .228f * z), -.61f, z};
            float size = .97f + .27f * cos(j * 5.97f + side);
            if (place == 1) {
                m.draw("duskMaple", S(1.15f * size) * Y(j * 3.14f) * T(p));
                if (j == 2 || j == 5)
                    m.draw("duskLight", S(.94f) * T(p + V{-side * 3.83f, .17f, 1}));
            } else {
                m.draw("dawnReef", S({5.5f, 3.16f, 5.96f}) * Y(j * .67f) * T(p));
                if (place == 2) {
                    m.draw("angPrism", S(1.79f * size) * Y(side) * T(p + V{-side * 2.4f, .34f, 0}));
                    m.draw("fxmist", S(3.56f) * T(p + V{-side * 2.4f, 2.6f, 0}), rgb(0x5c9cff), .57f);
                } else {
                    for (int l = 0; l < 3; ++l)
                        m.draw(l == 1 ? "dawnCypress" : "dawnTree",
                               S(.86f * size) * Y(j * 2.73f + l) * T(p + V{side * l, 2.04f, l * 2.1f - 1}));
                }
            }
            if (j % 2 == 0)
                m.draw("bayLamp", S(.69f) * T({side * (6.46f + j * 2.47f), .07f * sin(t + j), z - .12f}));
        }
        if (place == 0 || inspect)
            for (int k = 0; k < 5; ++k) {
                float z = inspect ? 2.7f + k * 2.19f : 1.74f + k * 4.57f;
                V p{side * (inspect ? 3.8f + k : 6.27f + 1.87f * k), .024f + .017f * sin(t + k), z};
                m.draw("angLotus", S(.58f + .19f * cos(k * 1.91f)) * Y(side * k) * T(p));
            }
        if (!inspect) {
            V p{side * 6.1f, 0, 24.65f};
            if (place == 2)
                m.draw("angPrism", S(.8f) * Y(side) * T(p));
            else if (place == 1)
                m.draw("duskMaple", S(.86f) * Y(side) * T(p));
            else
                m.draw("angLotus", S(1.01f) * Y(side) * T(p));
        }
    }
    for (int j = 0; j < 97; ++j) {
        float u = fmodf(.144f * t + j * .137f, 1.f);
        V p{sin(j * 2.397f) * 16 + .59f * sin(t + j), u * (inspect ? 11 : 5),
            3.65f + 23 * sq(cos(j * 3.31f))};
        float v = sin(pi * u);
        m.draw("starPoint", S((place == 2 ? .102f : .078f) * v) * Z(t + j) * T(p),
               rgb(place == 0   ? 0xfff0ba
                   : place == 1 ? 0xffad64
                                : 0x84eaff));
    }
    if (inspect) {
        float grow = journal ? 1.f : smooth(age / 54.f);
        V p{journal ? 1.04f * max(w / h, 1.62f) : -.24f, 2.07f + .084f * sin(2.06f * t), 4.27f};
        bool known = book.fish[index].count > 0;
        float r = index % 3 == 2 ? 1.43f : index == 7 ? 1.38f : 1.81f;
        if (journal)
            r *= .93f;
        if (known) {
            m.draw(format("fin{}", index), S(r * (.54f + .46f * grow)) * Z(-.084f + .036f * sin(t * 2.72f)) *
                                               Y(.35f * sin(t * .89f)) * T(p));
        } else {
            V q = p + V{0, -1.57f, 0};
            m.draw("bayCoffer", S(1.64f) * Y(.33f * t) * T(q));
            m.draw("fxmist", S(2.8f) * T(p), rgb(hues[index]), .45f);
        }
        for (int k = 0; k < 4; ++k) {
            float u = fmodf(t * .41f + .25f * k, 1.f);
            m.draw("fxring", S(1.59f + u * 2.47f) * T({p.x, .052f, p.z}), rgb(hues[index]), (1 - u) * .82f);
        }
        for (int k = 0; k < 45; ++k) {
            float a = k * 2.399f + t * .23f;
            float u = fmodf(t * .39f + .343f * k, 1.f);
            V q = p + V{3.46f * cos(a), 2.48f * sin(a) + .27f * u, .69f * sin(k * 3.42f)};
            m.draw("starPoint", S(.15f * sin(u * pi)) * Z(t + a) * T(q), rgb(hues[index]));
        }
        return;
    }

    m.draw("angPier", T({0, 0, -1.33f}));
    for (int k = 0; k < 3; ++k) {
        if (hookedNow)
            break;
        V q = shoal(k);
        bool selected = k == rank();
        float r = 2.33f - .43f * k;
        scene.tracks[k] = {q.x, q.z, r, selected ? 1.f : 0.f};
        unsigned tone = book.unlocked(spot * 3 + k) ? hues[spot * 3 + k] : 0x8b95af;
        m.draw("fxring", S(r) * T(q + V{0, .072f, 0}), rgb(tone), selected ? .91f : .36f);
        if (!selected)
            continue;
        for (int j = 0; j < 34; ++j) {
            V p = q + dir(j * tau / 34 + .36f * t) * r;
            m.draw("fxball", S(.067f) * T(p + V{0, .11f, 0}), rgb(tone), .91f);
        }
        if (phase != Aim && phase != Charging)
            continue;
        float u = fmodf(t * .29f + .19f * k, 1.f);
        if (u < .26f) {
            float f = u / .26f;
            V p = q + V{(1 - 2 * f) * 1.14f, -.32f + 4.34f * f * (1 - f), 0};
            if (book.unlocked(spot * 3 + k))
                m.draw(format("fin{}", spot * 3 + k), S(.47f) * Z((f - .5f) * 1.85f) * T(p));
        }
    }
    V pivot{-1.07f, .44f, -.39f};
    V target = phase == Charging ? dir(arc()) * castDistance() : shoal(rank());
    if (phase == Flight || phase == Waiting || phase == Bite)
        target = strikePoint();
    if (hookedNow)
        target = hooked();
    float pressure = hookedNow ? tension : 0;
    V forward = (flat(target) - flat(pivot)).unit();
    float flex = phase == Charging ? .66f * power() : phase == Flight ? .55f * (1 - smooth(age / 24.f)) : 0;
    V tip = pivot;
    for (int k = 1; k <= 17; ++k) {
        float f = k / 17.f;
        V q = pivot + forward * ((2.06f - 1.82f * flex + pressure * .84f) * f);
        q.y += f * (2.49f + .44f * flex) - f * f * (1.74f * pressure + .42f) + .049f * f * sin(t * 2.15f);
        orrery::line(m, tip, q, 5.98f - 4.72f * f, rgb(k % 4 == 1 ? 0xffdb83 : 0x985331));
        tip = q;
    }
    bool preparing = phase == Aim || phase == Charging || phase == Missed;
    if (preparing) {
        for (int j = 0; j < 21; ++j) {
            float u = fmodf(j / 21.f + t * .38f, 1.f);
            V q = mix(tip, target, u) + V{0, 2.41f * 4 * u * (1 - u), 0};
            m.draw("fxball", S(.061f) * T(q), rgb(0xffe9ab), .84f);
        }
        if (phase == Charging)
            m.draw("fxring", S(.61f) * T(target + V{0, .11f, 0}), rgb(0xfff3aa), 1);
        return;
    }
    if (phase == Flight) {
        float f = age / float(flightTime);
        target = mix(tip, target, f) + V{0, 2.41f * 4 * f * (1 - f), 0};
    } else
        scene.tracks[3] = {target.x, target.z, hookedNow ? 1.3f : .75f, sat(splashAge * 1.45f)};
    V end;
    if (!hookedNow) {
        target.y += phase == Bite ? -.47f + .1f * sin(t * 23)
                                  : .062f * sin(t * 5.8f) - .17f * max(0.f, 1 - splashAge * 4);
        Mat floatPose = Z(.14f * sin(t * 4)) * T(target);
        m.draw("angFloat", floatPose);
        end = point({0, .43f, 0}, floatPose);
        m.draw("fxmist", S(.53f) * T(target + V{0, .65f, 0}), rgb(0xffb840), .65f);
    } else {
        float scale = .49f + .13f * rank();
        float lateral = firstPull() * cos((age / float(period()) - .5f) * pi);
        float yaw = atan2(-.44f, -lateral);
        V q = target + V{0, .099f + .046f * sin(t * 7), 0};
        Mat fishPose = S(scale) * Z(-.067f + .10f * sin(t * 9)) * Y(yaw) * T(q);
        m.draw(format("fin{}", index), fishPose);
        end = point({-1.328f, -.055f, 0}, fishPose);
        m.draw("fxring", S(1.11f + scale * .37f) * T({q.x, .071f, q.z}), rgb(hues[index]), .83f);
    }
    V prev = tip;
    for (int k = 1; k <= 27; ++k) {
        float u = k / 27.f;
        V q = mix(tip, end, u) - V{0, sin(u * pi) * (.51f - .48f * pressure), 0};
        orrery::line(m, prev, q, 1.37f, rgb(pressure > .78f ? 0xff6642 : 0xfff4c4));
        prev = q;
    }
    if (splashAge < .68f) {
        for (int j = 0; j < 39; ++j) {
            float u = sat(splashAge * (1.49f + .48f * sq(sin(j * 3.18f))));
            V q = flat(target) + dir(2.39f * j) * (u * (.65f + 1.27f * abs(cos(j * 9.2f))));
            q.y = 4 * u * (1 - u) * (.38f + 1.19f * sq(sin(j * 8.64f)));
            m.draw("fxball", S(.074f * (1 - u)) * T(q), rgb(0xacffff), .93f);
        }
    }
}
