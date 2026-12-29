// The two stone guardians stand on the tower axis and leave the navigable arch untouched.
void landscapeGate() {
    for (float side : {-1.f, 1.f}) {
        V foot = land(-4 + side * 6.1f, 70.28f);
        put("block", foot + V{0, -.19f, 0}, {2.24f, 1.44f, 3.66f});
        put("wood", foot + V{0, .54f, 0}, {2.29f, .11f, 3.69f});
        put(side < 0 ? "grvWest" : "grvEast", foot + V{0, .585f, 0}, {.64f, .64f, .64f}, pi - side * .12f);
        solid(foot, 1.12f, 1.84f, 4.82f);
        for (float across : {-1.f, 1.f}) {
            V p = land(foot.x + across * 1.57f, foot.z - .47f);
            put("grvHedge", p, {1.04f, 1.52f, 1.27f}, .11f * side, rgb(0x61aa74));
            for (int j = 0; j < 5; j++)
                put("grvIris", land(p.x + .28f * sin(j * 3.6f), p.z - 1.34f + j * .61f), {.78f, .96f, .78f},
                    2.35f * j);
        }
        for (int i = 0; i < 4; i++) {
            float x = -4 + side * (9.78f + 4.62f * i);
            float z = 71.58f - 1.27f * (i % 2);
            put(i % 2 ? "grvCane" : "grvBamboo", land(x, z) - V{0, .29f, 0}, {.79f, .81f, .79f},
                side * (i + .48f), rgb(0xb0dfbc));
        }
        for (int i = 0; i < 4; i++) {
            float x = -4 + side * (4.42f + i * 2.03f);
            // Underside of vRound's pitched eaves at z=72.66.
            constexpr float eave[] = {17.39f, 16.8f, 16.35f, 15.79f};
            put("grvBell", {x, eave[i], 72.66f}, {.72f, .72f, .72f}, pi);
        }
    }
}

void blossom(Meshes &m, const Prop &p, Mat model, const Scene &scene, float d, float t) const {
    m.draw("grvCrown", S({1, .53f, .95f}) * model, p.yaw > 0 ? rgb(0xff95ba) : rgb(0xffadc6));
    if (d > 34 || scene.winter.x > 0)
        return;
    for (int i = 0; i < 26; i++) {
        float u = fmodf(t * (.133f + .016f * sin(i * 2.41f)) + i * .618034f + .052f * p.pos.z, 1.f);
        float phase = i * 2.39996f + p.yaw * .53f;
        float radius = 1.31f + 1.92f * abs(sin(phase * 3));
        float spin = phase + 7.84f * u;
        float sign = p.pos.x < -4 ? 1.f : -1.f;
        V q = p.pos + V{cos(phase) * radius + sign * (2.74f * u + .49f * sin(spin)),
                        (1 - u) * 5.91f + .088f + .174f * sin(spin) * sin(pi * u),
                        sin(phase) * radius + .64f * cos(spin)};
        float fade = sin(pi * u) * sat((34 - d) * .13f) * sat(((q - scene.pos()).length() - .81f) * 1.4f);
        m.draw("fxball", S({.041f, .012f, .066f}) * X(spin * 2.3f) * Y(spin) * T(q), rgb(0xffbbcf),
               fade * .73f);
    }
}

// Preserve the object tags and collision pivots used by gameplay, flight and the map.
bool gardenProp(Meshes &m, const Prop &p, Mat model, const Scene &scene, float d, float f, float t) const {
    V q = p.pos;
    if (p.key == "gBloom") {
        blossom(m, p, model, scene, d, t);
        return true;
    }
    if (p.key == "oak" && d < 83) {
        bool gold = p.color.x > .85f;
        const char *key = gold ? "grvMaple" : q.x > 0 ? "grvElm" : "grvCrown";
        float scale = gold ? .61f : q.x > 0 ? .83f : .68f;
        m.draw(key, S(scale) * T({0, -.14f, 0}) * model,
               gold ? rgb(0xffb14e) : mix(p.color, rgb(0x69b78a), .56f));
        if (gold && d < 33 && f > -7 && scene.frame.z == 0)
            leaves(m, p, scene.pos(), t);
        if (d < 44)
            m.draw("grvHedge", S({.75f, 1.1f, .7f}) * T({.54f, 0, .4f}) * model, rgb(0x56996b));
        return true;
    }
    if (p.key == "pine" && d < 68 && f > -12) {
        int tree = int(abs(q.z * 2.16f + q.x * .53f)) % 6;
        if (tree == 0)
            m.draw("grvPine", S(.54f) * model, rgb(0x4b956e));
        else
            m.draw(tree < 3 ? "grvCedar" : "grvFir", S(tree < 3 ? .58f : .91f) * T({0, -.24f, 0}) * model,
                   tree < 3 ? rgb(0x528779) : rgb(0x64987b));
        return true;
    }
    if (p.key == "rail") {
        m.draw("grvRail", model);
        if (d < 42) {
            m.draw("grvHedge", S({.57f, .91f, .84f}) * T({0, -.05f, q.x < 0 ? -.53f : .53f}) * model,
                   rgb(0x639e6b));
            m.draw("grvLily", S(.83f) * T({-.91f, .03f, q.x < 0 ? .29f : -.29f}) * model);
        }
        return true;
    }
    if (p.key == "festoon0" || p.key == "festoon1") {
        bool city = p.key == "festoon1";
        float base = city ? 8.8f : floorY(q.x, q.z);
        float height = q.y - base;
        Mat at = Y(p.yaw) * T(q);
        float span = city ? 4.62f : 3.97f;
        for (float side : {-1.f, 1.f}) {
            m.draw("wood", S({.115f, height + .98f, .115f}) * T({side * span, -.5f * height, 0}) * at);
            m.draw("grvLamp", S(.91f) * T({side * span, .64f, 0}) * at);
        }
        m.draw("grvCord", S({span / 3.98f, .72f, 1}) * at);
        for (int i = -3; i <= 3; i++) {
            float x = i * span * .242f;
            m.draw(i % 2 == 0 ? "grvLamp" : "grvBell", S(i % 2 == 0 ? .82f : .39f) * T({x, -.119f, 0}) * at);
            if (d < 62 && i % 2 == 0)
                m.draw("fxmist", S(.72f) * T(point({x, -.49f, 0}, at)), rgb(0xffb761),
                       .065f + .23f * (1 - scene.sun.w));
        }
        return true;
    }
    if (p.key == "cask" && q.z > 75) {
        m.draw(q.x < -4 ? "grvPot" : "grvUrn", S(1.19f) * model);
        return true;
    }
    if (p.key == "wagon" && q.z < 39) {
        m.draw("grvCart", S(.78f) * Y(pi * .5f) * model);
        return true;
    }
    return false;
}
