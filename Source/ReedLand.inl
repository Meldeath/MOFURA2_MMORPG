// A two-sided compass fills the gap between the twin curved eaves.
void watchCrest(Meshes &m) {
    vector<Vertex> v;
    auto polar = [](float r, float a, float depth) { return V{depth, r * cos(a), r * sin(a)}; };
    auto tri = [&](V a, V b, V c, unsigned color, unsigned id = 6) {
        V n = cross(b - a, c - a).unit();
        for (V p : {a, b, c})
            v.emplace_back(p, n, rgb(color), id);
    };
    auto belt = [&](float r1, float x1, float r2, float x2, unsigned color, unsigned id = 6) {
        for (int k = 0; k < 64; k++) {
            float a = tau * k / 64, b = tau * (k + 1) / 64;
            V p = polar(r1, a, x1), q = polar(r2, a, x2), s = polar(r2, b, x2), t = polar(r1, b, x1);
            tri(p, q, s, color, id);
            tri(p, s, t, color, id);
        }
    };
    belt(2.49f, .105f, 2.49f, -.105f, 0xd49343);
    belt(2.19f, -.105f, 2.19f, .105f, 0x9a5823);
    for (float side : {-1.f, 1.f}) {
        auto band = [&](float r1, float x1, float r2, float x2, unsigned color, unsigned id = 6) {
            if (side > 0)
                belt(r1, x1, r2, x2, color, id);
            else
                belt(r2, -x2, r1, -x1, color, id);
        };
        band(2.19f, .105f, 2.24f, .146f, 0xf8bd58);
        band(2.24f, .146f, 2.41f, .146f, 0x1a315c, 0);
        band(2.41f, .146f, 2.49f, .105f, 0xffd982);
        band(2.25f, .15f, 2.28f, .15f, 0xffab38, 7);
        band(.002f, .156f, .79f, .142f, 0x173460, 0);
        band(.79f, .142f, .89f, .09f, 0xffca6d);
        band(.28f, .223f, .41f, .19f, 0xffcb71);
        for (int j = 0; j < 16; j++) {
            float a = j * tau / 16;
            float reach = j % 2 ? 1.84f : j % 4 ? 1.63f : 2.26f;
            V tip = polar(reach, a, .142f * side);
            V root = polar(j % 2 ? 2.425f : .377f, a, .204f * side);
            float r = j % 2 ? 2.16f : .74f;
            float angle = (j % 2 ? .049f : .31f) * side;
            V left = polar(r, a - angle, .172f * side), right = polar(r, a + angle, .172f * side);
            if (j % 2)
                swap(left, right);
            unsigned color = j % 2 ? 0x57d9d6 : j % 4 ? 0x86e0ed : 0xffda72;
            tri(root, left, tip, color, 7);
            tri(root, tip, right, j % 2 ? 0x3298ae : j % 4 ? 0x287da8 : 0xbd732a);
        }
    }
    m.add("rdCompass", v);
    put("rdCompass", reed::crest);
    quay::crossing.stamp(m, "rdCompass", reed::crest - reed::portal, -3);
}
// A riverside checkpoint on the far end of the bridge. Keep the existing contact at (45,32).
void eastWatch(Meshes &m) {
    using namespace reed;
    erase_if(props, [](const Prop &p) {
        return reserve(p.pos.x, p.pos.z) &&
               (p.key == "lotus" || p.key == "rushes" || p.key.starts_with("shingle"));
    });
    put("rdArch", portal, {1, 1, 1}, pi * .5f);
    quay::crossing.build(m, "rdArch", portal, 172, 12.84f, pi * .5f);
    watchCrest(m);
    for (float side : {-1.f, 1.f}) {
        V pier = land(postX, 32 + side * 4.066f);
        solid(pier, .27f, 1.03f, 7.21f);
        solid(pier, .58f, 1.15f, .72f);
        put("block", pier + V{0, .19f, 0}, {1.13f, .58f, 2.26f});
        put("wood", pier + V{0, .49f, 0}, {1.17f, .11f, 2.32f});
        for (float along : {-1.f, 1.f}) {
            put("grvVotive", pier + V{along * .357f, .485f, -side * .27f}, {1.35f, 1.78f, 1.27f},
                along * pi * .5f);
            put("grvPearl", {portal.x + along * 2.78f, portal.y + 15.64f, 32 + side * 2.51f},
                {1.1f, 1.1f, 1.1f});
            put("grvSilk", {portal.x + along * 2.78f, portal.y + 15.64f, 32 + side * 1.7f},
                {1.16f, 1.32f, 1.16f});
        }
        V standard = land(47.3f, 32 + side * 3.28f);
        put("grvPole", standard, {.322f, .322f, .322f}, -side * pi * .5f);
        solid(standard, .215f, .215f, 5.56f);
        put("grvPearl", standard + V{0, 4.914f, -side * 1.33f}, {1.17f, 1.17f, 1.17f});
        lamps.push_back(standard + V{0, 4.36f, -side * 1.33f});
        put("grvUrn", standard + V{-.42f, 0, side * .21f}, {.83f, .86f, .83f});
        put("lamp", land(55.29f, 32 + side * 3.11f), {.8f, .8f, .8f});
        solid(land(55.29f, 32 + side * 3.11f), .21f, .21f, 2.85f);
    }
    // Quartermaster, watchtower and a covered signal post protecting the fork.
    V barracks = land(48.02f, 23.79f);
    put("rdHouse", barracks - V{0, .145f, 0}, {1, 1, 1}, pi);
    solid(barracks, 5.29f, 3.24f, 6.45f);
    put("grvShade", barracks + V{-.34f, 0, 3.64f}, {.74f, .79f, .79f});
    solid(barracks + V{-.34f, 0, 3.52f}, 2.21f, .84f, 2.95f);
    put("wood", barracks + V{-.34f, 3.07f, 4.35f}, {4.62f, .148f, .19f});
    put("wood", barracks + V{-.34f, 3.07f, 3.04f}, {4.62f, .148f, .19f});
    put("grvShelf", barracks + V{-.34f, 0, 3.48f}, {.71f, .76f, .63f}, pi);
    put("grvCounter", barracks + V{-.34f, .015f, 4.12f}, {.97f, .92f, .95f}, pi);
    for (float side : {-1.f, 1.f}) {
        V post = barracks + V{-.34f + side * 2.12f, 0, 4.39f};
        put("wood", post + V{0, 1.49f, 0}, {.115f, 3.02f, .115f});
        put("wood", post + V{0, 2.98f, -.62f}, {.158f, .112f, 1.45f});
        put("grvPearl", post + V{0, 2.94f, .15f}, {.57f, .62f, .57f});
        put("grvDrum", barracks + V{-.34f + side * .86f, 1.25f, 4.14f}, {.57f, .48f, .57f});
        put("grvBasket", barracks + V{-.34f + side * 1.81f, 0, 4.15f}, {.67f, .67f, .67f});
        put("grvPot", barracks + V{side * 4.46f, 0, 3.67f});
        put("grvBeacon", barracks + V{side * 3.43f, 0, 4.08f}, {1.42f, 1.42f, 1.42f});
        put("grvHedge", barracks + V{side * 5.74f, -.09f, 1.42f}, {.83f, 1.29f, 1.15f}, 0, rgb(0x78bd89));
    }
    V tower = land(54.34f, 37.54f);
    put("rdWatch", tower - V{0, .09f, 0}, {1, 1, 1}, -pi * .5f);
    solid(tower, 2.51f, 1.95f, 11.42f);
    put("wood", tower + V{-1.69f, 6.52f, -1.52f}, {1.22f, .115f, .124f});
    put("grvDrops", tower + V{-2.18f, 6.49f, -1.52f}, {.92f, .92f, .92f});
    V post = land(42.03f, 37.3f);
    put("grvEntry", post, {.83f, .87f, .81f}, pi);
    solid(post, 1.41f, 1.07f, 4.84f);
    for (float side : {-1.f, 1.f}) {
        put("grvPearl", post + V{side * 1.26f, 3.04f, -1.37f}, {.77f, .78f, .77f});
        put("grvChest", post + V{side * .72f, 0, -.39f}, {.59f, .66f, .6f});
        put("grvHedge", post + V{side * 1.72f, 0, 0}, {.53f, 1.2f, .81f}, 0, rgb(0x649973));
        put("grvUrn", post + V{side * 1.67f, 0, -1.6f}, {.82f, .95f, .82f});
    }
    // Bright foliage frames the bridge and the entrance without blocking the mounted route.
    for (V p : {land(40.24f, 26.12f), land(55.83f, 26.78f), land(49.42f, 38.14f), land(40.59f, 40.52f)}) {
        put("gBloom", p, {.74f, 1.25f, .72f}, p.z * .62f);
        solid(p, .255f, .255f, 6.4f);
    }
    for (int i = 0; i < 5; i++) {
        V root = land(39.18f + .3f * cos(i * 5.f), 35.76f + i * 1.42f);
        put(i % 2 ? "grvBamboo" : "grvCane", root - V{0, .22f, 0}, {.56f, .7f, .56f}, i * 1.92f,
            rgb(0x94c4bd));
    }
    for (int j = 0; j < 18; j++) {
        float z = 37.95f + .408f * j;
        float x = bend(z) + (j % 2 ? -1 : 1) * (1.96f + .18f * sin(j * 3.22f));
        put(j % 3 == 0   ? "grvIris"
            : j % 3 == 1 ? "grvLily"
                         : "grvStars",
            land(x, z), {.67f, .79f, .64f}, j * 2.399f);
        if (j % 5 == 0) {
            V p = land(x, z);
            put("vStone", p, {.476f, .33f, .44f}, j);
            put("grvBeacon", p + V{0, .225f, 0}, {1.14f, 1.19f, 1.14f}, j);
        }
    }
    // The carved rim is flush with the plateau. The banners stand behind the interaction radius.
    const Mat ring = Y(facing) * T(seal);
    put("grvSeal", seal - V{0, .172f, 0}, {1.87f, 1.28f, 1.87f}, facing);
    for (float side : {-1.f, 1.f}) {
        solid(point({side * 2.093f, 0, -1.54f}, ring), .3f, .28f, 2.94f);
        solid(point({side * .64f, 0, -2.58f}, ring), .22f, .22f, 3.14f);
        V relic = point({side * 3.19f, -.33f, -1.09f}, ring);
        put("vShelf", relic - V{0, .584f, 0}, {1.23f, .89f, 1.16f}, side * .14f);
        put("rdStone", relic, {.461f, .704f, .461f}, facing + side * .36f);
        solid(relic, .449f, .449f, 3.85f);
        put("grvIris", relic + V{-.334f, .034f, .5f}, {.9f, 1.1f, .91f});
    }
    for (int i = 0; i < 13; i++) {
        float a = facing + pi + (i - 6) * .218f;
        V p = seal + dir(a) * (3.65f + .26f * cos(i * 1.79f));
        float k = .89f + .183f * sin(i * 1.28f);
        put(i % 3 ? "vTalus" : "vCrag", {p.x, .043f, p.z}, {k * 1.13f, 1.236f + .09f * sin(i * 2.36f), k},
            i * 1.618f);
        if (i % 2)
            put("grvSpray", p - V{0, .34f, 0}, {.71f, .86f, .71f}, a);
    }
}
void waterfallSeal(Meshes &m, const Scene &scene, float t, int quest) const {
    using namespace reed;
    float d = dist(seal, scene.pos());
    if (d > 78)
        return;
    bool awake = quest > 8, active = quest == 8;
    V light = rgb(awake ? 0xffbd57 : active ? 0x57ebff : 0x5b91b3);
    float intensity = active ? .89f : awake ? .56f : .14f;
    float breathing = sin(t * 2.42f);
    for (float side : {-1.f, 1.f}) {
        V p = crest + V{.224f * side, 0, 0};
        m.draw("crystal", S({.218f, .39f, .314f}) * T(p), light);
        m.draw("fxmist", S(1.09f) * T(p), light, intensity * .5f);
        if (active || awake) {
            float a = t * .48f + (side > 0 ? 0 : pi);
            V star = crest + V{0, 1.98f * cos(a), 1.98f * sin(a)};
            m.draw("fxball", S(.114f) * T(star), light, .98f);
            m.draw("fxmist", S(.54f) * T(star), light, .35f);
        }
    }
    // Both faces are visible from the shoreline and from the approach.
    for (float side : {-1.f, 1.f}) {
        V socket = seal + dir(facing + pi + side * 1.243f) * 3.375f;
        V p = socket + V{0, 3.84f + .073f * breathing, 0};
        m.draw("crystal", S({.18f, .42f, .18f}) * Y(t * side) * T(p), light);
        m.draw("fxmist", S(.94f) * T(p), light, .37f * intensity);
    }
    V origin = seal + V{0, .15f, 0};
    m.draw("fxring", S(2.02f) * T(origin), light, intensity * (.77f + .13f * breathing));
    m.draw("fxring", S(1.87f) * T(origin), light, intensity * .46f);
    if (!active && !awake)
        return;
    if (active) {
        V p = seal + V{0, 1.41f + .09f * breathing, 0};
        m.draw("crystal", S({.305f, .66f, .305f}) * Y(t * 1.15f) * T(p), light);
        m.draw("fxmist", S(1.22f) * T(p), light, .34f);
        m.draw("fxring", S(.77f) * X(pi * .5f) * Y(facing) * T(p), light, .5f);
        m.draw("fxring", S(.93f) * X(pi * .5f + .39f) * Y(t * .81f) * T(p), light, .28f);
    }
    if (d > 40)
        return;
    for (int j = 0; j < 32; j++) {
        float u = fmodf(t * (.143f + .052f * cos(j * 2.6f)) + .618f * j, 1.f);
        float angle = j * 2.39996f + u * 2.86f;
        V p = origin + dir(angle) * (1.93f - u * .82f) + V{0, u * (active ? 2.83f : 1.21f), 0};
        m.draw("fxball", S(.02f + .016f * sin(pi * u)) * T(p), light, sin(pi * u) * intensity);
    }
}
