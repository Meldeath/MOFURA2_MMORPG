// Built last so none of the existing scatter streams depend on the landing.
void landing() {
    using namespace quay;
    erase_if(props, [](const Prop &p) {
        return quay::reserve(p.pos.x, p.pos.z) &&
               (p.key == "lotus" || p.key == "rushes" || p.key.starts_with("shingle") || p.key == "rock");
    });
    put("qDeck", {x, deck - 6.343f, z});
    put("qStep", {west - 1.001f, base, z}, {1, 1, 1}, -pi * .5f);
    put("qHall", {x, deck - .027f, z});

    // The open octagonal hall has eight real posts. Match both faces of each corner.
    for (float u : {-1.f, 1.f}) {
        for (float v : {-1.f, 1.f}) {
            for (bool rotate : {false, true}) {
                V col{x + u * (rotate ? 1.1f : 2.416f), deck, z + v * (rotate ? 2.416f : 1.1f)};
                solid(col, rotate ? .18f : .264f, rotate ? .264f : .18f, 2.78f);
                V lamp{x + u * (rotate ? .764f : 2.457f), deck + 2.955f, z + v * (rotate ? 2.457f : .764f)};
                put("grvLamp", lamp, {.99f, .99f, .99f});
                if (!rotate)
                    lamps.push_back(lamp - V{0, .416f, 0});
            }
            put("qPost", {x + u * rim, deck, z + v * rim});
            put("grvBell", {x + u * 1.48f, deck + 2.824f, z + v * 2.05f}, {.34f, .34f, .34f}, u * .25f);
        }
        // A north/south rail of three open panels, with two posts and a planter.
        for (int j = -1; j <= 1; j++)
            put("grvRail", {x + j * 2.39f, deck, z + u * rim}, {.795f, .856f, .83f}, u < 0 ? 0 : pi);
        solid({x, deck, z + u * rim}, rim + .09f, .104f, 1.1f);
        for (float v : {-1.f, 1.f})
            put("qPost", {x + v * 1.195f, deck, z + u * rim}, {.84f, .86f, .84f});
        put("qPost", {east - .16f, deck, z + u * 1.195f}, {.84f, .86f, .84f});
        put("qScreen", {west + .16f, deck, z + u * 2.614f}, {1, 1, 1}, u > 0 ? pi : 0);
        solid({west + .16f, deck, z + u * 2.614f}, .107f, .965f, 1.1f);
        put("qPost", {west + .16f, deck, z + u * 1.646f});
        put("grvPot", {west + .64f, deck, z + u * 2.98f}, {.84f, .84f, .84f});
        // Border stones run along the outer edges of the five steps.
        for (int j = 0; j < 5; j++) {
            V p{foot + (j + .5f) * .421f, base, z + u * 1.71f};
            float height = .192f * (j + 1) + .135f;
            put("block", p + V{0, height * .5f - .035f, 0}, {.422f, height + .07f, .226f});
        }
        solid({west - 1.02f, base, z + u * 1.71f}, 1.09f, .119f, 1.23f);
        V post{west - .488f, base, z + u * 2.06f};
        put("lamp", post, {.69f, .69f, .69f});
        solid(post, .21f, .21f, 2.5f);
        put("grvHedge", {west - .59f, base - .05f, z + u * 2.49f}, {.81f, 1.26f, .49f}, 0, rgb(0x699873));
        for (int j = 0; j < 5; j++)
            put(j % 2 ? "grvLily" : "grvStars",
                {west - 1.01f - .42f * j, base - .07f, z + u * (1.85f + .16f * cos(j * 4.f))},
                {.61f, .68f, .61f}, j * 2.4f);
    }
    for (int j = -1; j <= 1; j++)
        put("grvRail", {x + rim, deck, z + j * 2.39f}, {.795f, .856f, .83f}, pi * .5f);
    solid({x + rim, deck, z}, .104f, rim + .09f, 1.1f);

    // The west bank is cut under the cap. Rock ledges anchor the support below the waterline.
    for (float side : {-1.f, 1.f}) {
        for (int j = 0; j < 5; j++) {
            float dx = 13.4f + j * 1.28f, dz = z + side * (3.9f + .54f * sin(j * 2.42f));
            float y = field(dx, dz);
            float h = max(.35f, min(1.56f, y + .54f));
            put(j % 2 ? "vShelf" : "vTalus", {dx, min(.1f, y - .32f), dz}, {1.42f, h, 1.22f}, j * 1.72f);
            if (y > -.33f)
                put(j % 2 ? "grvLily" : "grvIris", {dx, y - .04f, dz + side * .41f}, {.95f, 1.02f, .93f},
                    j * 2.44f);
        }
        for (int i = 0; i < 4; i++) {
            float dx = 13.2f + i * .97f, dz = z + side * (5.78f + .39f * cos(i * 3.64f));
            V root = land(dx, dz);
            if (root.y > .12f)
                put(i == 1 ? "grvBamboo" : "grvCane", root - V{0, .28f, 0}, {.56f, .57f, .56f}, 2.3f * i,
                    rgb(0xb3dbaf));
        }
        for (int j = 0; j < 4; j++)
            put("grvDrops", {x + 3.73f, deck - .28f, z + side * (.85f + j * .81f)}, {.56f, .52f, .56f},
                side * .3f);
    }
}
