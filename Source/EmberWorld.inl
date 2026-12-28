void emberWorld(float t, V camera) {
    using H = upland::Heart;
    auto &a = g.trek.heart;
    V ground = upland::altar;
    V o = ground + V{0, .128f, 0};
    float d = dist(camera, o);
    if (d > 3500)
        return;
    // At long viewing distances a single raised silhouette avoids sub-centimetre z-fighting.
    float lift = smooth(((camera - ground).length() - 32) / 140) * .74f;
    m.draw("emberFloor", T(ground + V{0, lift, 0}));
    bool shield = a.active && a.cast == H::Seal;
    bool ending = a.finish > 0;
    V cyan = rgb(0x49fbe1), fire = rgb(a.heroic ? 0xff397c : 0xff582e);
    V color = shield ? cyan : ending ? rgb(0xffd36b) : fire;
    V hub = o + V{0, 7 + .47f * sin(2.1f * t), 0};
    if (!a.active && d > 105) {
        line(hub, hub + V{0, 240, 0}, 1.16f, color, .62f);
        m.draw("fxmist", S(21) * T(hub + V{0, 119, 0}), color, .87f);
        m.draw("emberOrbit", S(4) * X(.33f) * Y(.25f * t) * T(hub + V{0, 72, 0}));
    }
    if (d > 820)
        return;
    float endingSize = ending ? .26f + .74f * smooth((a.finish - 4) * 1.21f) : 1;
    // Keep the player's silhouette unobstructed as the camera orbits across the core.
    V view = camera - g.hero.p;
    V closest = g.hero.p + view * sat(dot(hub - g.hero.p, view) / max(.1f, dot(view, view)));
    float visible = a.active ? clamp(((closest - hub).length() - 1.1f) * .33f, .12f, 1.f) : 1.f;
    Mat frame = S(endingSize * visible) * T(hub);
    float spin = t * (a.active ? 1.42f : .55f);
    m.draw("emberStar", Y(t * 1.24f) * frame, shield ? rgb(0x9fabff) : V{1, 1, 1});
    m.draw("emberOrbit", Y(spin) * X(1.16f) * Y(.44f * t) * frame);
    m.draw("emberOrbit", S(1.28f) * Y(-spin) * Z(.96f) * Y(.57f * t) * frame);
    m.draw("fxmist", S(6.2f) * frame, color, .47f + .13f * sin(t * 6));
    if (a.active && !shield && a.phase > 0) {
        int satellites = a.phase * 3;
        for (int i = 0; i < satellites; ++i) {
            float alpha = t * 1.43f + tau * i / satellites;
            V v = hub + dir(alpha) * 9 + V{0, 1.66f * sin(alpha * 2 + t), 0};
            m.draw("emberStar", S(.155f) * Y(alpha) * T(v));
            m.draw("fxmist", S(1.83f) * T(v), color, .73f);
        }
    }
    if (d > 240)
        return;
    for (int j = 0; j < 8; j++) {
        float f = (j + .5f) * tau / 8;
        V q = ground + dir(f) * 31.5f + V{0, 17.7f * (j % 2 ? 1.07f : 1.53f), 0};
        m.draw("fxmist", S(4.1f) * T(q), color, .63f);
        if (a.active)
            line(q, hub + dir(f) * 4, .063f, color, .46f);
    }
    if (ending) {
        float elapsed = 5 - a.finish;
        m.draw("fxring", S(3 + 24 * elapsed) * T(o), color, .8f * sat(1 - elapsed));
        for (int j = 0; j < 135; ++j) {
            float phase = fmodf(t * .55f + j * .617f, 1.f);
            V q = hub + dir(j * 2.343f) * (phase * 19) + V{0, sin(phase * pi) * 13 - 5 * phase, 0};
            m.draw("fxball", S(.103f) * T(q), color, 1 - phase);
            m.draw("fxmist", S(1.7f) * T(q), color, .54f * (1 - phase));
        }
    }
    m.draw("fxring", S(25) * T(o), color, a.active ? .46f : .14f);
    for (int j = 0; j < 31; ++j) {
        float u = fmodf(.36f * t + j * .73f, 1.f);
        V s = o + dir(j * 2.4f + u * 3.14f) * (2 + u * 2.5f) + V{0, u * 10, 0};
        m.draw("fxball", S({.049f, .16f, .049f}) * T(s), color, 1 - u);
    }
    if (!a.active)
        return;
    if (shield) {
        V q = a.rune + V{0, .144f, 0};
        line(hub, q + V{0, 2, 0}, .16f, cyan, .69f);
        m.draw("emberSeal", S(1.65f) * Y(t * 1.3f) * T(q + V{0, 2.6f + .32f * sin(t * 5), 0}));
        m.draw("fxring", S(3.6f) * T(q), cyan, .83f);
        m.draw("fxSanDisc", S(3.6f) * T(q), cyan, .16f);
        m.draw("fxmist", S(4.f) * T(q + V{0, 2.26f, 0}), cyan, .5f);
        for (int k = 0; k < 8; k++) {
            V v = q + dir(t * .36f + k * tau / 8) * 3.5f;
            line(v, v + V{0, 4, 0}, .07f, cyan, .53f);
        }
        for (int k = 0; k < 4; ++k)
            m.draw("fxring", S(7.7f) * Z(t * .61f + k * .73f) * Y(t * .21f) * T(hub), cyan, .32f);
        return;
    }
    if (a.cast == H::Rest && a.impact <= 0)
        return;
    bool hit = a.impact > 0;
    auto spell = hit ? a.burst : a.cast;
    float u = hit ? 1 : a.fraction(), power = hit ? sat(a.impact * 2) : .29f + u * .32f;
    V warning = hit ? rgb(0xff9c46) : rgb(0xff3723);
    auto blast = [&](V q, float radius) {
        m.draw("fxSanDisc", S(radius) * T(q), warning, .29f * power);
        m.draw("fxring", S(radius) * T(q), warning, power);
        m.draw("fxring", S(max(.01f, radius * u)) * T(q), rgb(0xffb53d), power * .71f);
        if (hit) {
            line(q, q + V{0, 12, 0}, .97f, warning, power);
            m.draw("fxmist", S(9) * T(q), warning, power);
        }
    };
    if (spell == H::Comets) {
        for (int i = 0; i < a.rocks(); ++i) {
            V q = a.rock(i) + V{0, .14f, 0};
            blast(q, a.radius());
            if (!hit) {
                V v = q + V{0, 23 * (1 - u * u) + .6f, 0};
                m.draw("fxball", S(1.06f) * T(v), warning, .91f);
                m.draw("fxmist", S(4) * T(v), warning, .83f);
                line(v, q, .048f, warning, .51f);
            }
        }
    }
    if (spell == H::Surge)
        blast(o, 12);
    if (spell == H::Halo) {
        m.draw("fxSanHalo", S(1.875f) * T(o), warning, power * .39f);
        m.draw("fxring", S(9.26f) * T(o), warning, power);
        m.draw("fxring", S(25 - 16 * u) * T(o), rgb(0xffac45), power);
        m.draw("fxring", S(8.22f) * T(o), cyan, .45f);
    }
    if (spell == H::Beams)
        for (int j = 0; j < 2; j++) {
            float angle = a.angle + j * pi / 2;
            V along = dir(angle) * 25, side = dir(angle + pi / 2) * a.lineWidth();
            m.draw("fxbar", S({2 * a.lineWidth(), .042f, 50}) * Y(angle) * T(o), warning, power * .31f);
            for (float s : {1.f, -1.f}) {
                V q = o + side * s;
                line(q - along, q + along, .153f, warning, power);
            }
            line(o - along * u, o + along * u, hit ? 1.36f : .19f, rgb(0xffb744), power);
        }
}