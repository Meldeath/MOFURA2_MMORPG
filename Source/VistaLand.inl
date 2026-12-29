// Keep the logical props for collision, travel, map markers and airship clearance.
// These draw substitutions change their exterior without duplicating their walls.
bool exterior(Meshes &m, const Prop &p, Mat model, float d, float forward) const {
    const V q = p.pos;
    if (p.key.starts_with("inn")) {
        bool upper = q.z > 75;
        bool street = upper && abs(q.x + 4) < 13;
        int type = p.key.back() - '0';
        bool gallery = street && q.z < 103;
        const char *key = gallery ? "vShop" : type == 0 ? "vInn" : type == 1 ? "vHouse" : "vHall";
        if (gallery) {
            float yaw = q.x < -4 ? pi * .5f : -pi * .5f;
            model = S({p.size.x * 1.21f, p.size.y, p.size.z * 1.11f}) * Y(yaw) * T(q);
        }
        m.draw(key, model);
        if (p.key == "inn0" && !upper && d < 80) {
            // The interactive inn keeps its doorstep even though the recessed shop wall is farther back.
            m.draw("vDoor", S({.41f, .45f, .58f}) * T({-.12f, .28f, 2.23f}) * model, rgb(0xdbac8c));
            for (int j = 0; j < 3; j++)
                m.draw("block",
                       S({3.17f, .22f, .58f}) * T({-.12f, .27f - j * .083f, 2.26f + j * .49f}) * model);
            for (float side : {-1.f, 1.f}) {
                m.draw("wood", S({.19f, 2.67f, .24f}) * T({-.12f + side * 1.37f, 1.55f, 2.39f}) * model);
                m.draw("vLantern", S(.85f) * T({-.12f + side * 1.73f, .17f, 3.01f}) * model);
            }
            m.draw("wood", S({3.61f, .153f, 1.38f}) * T({-.12f, 2.87f, 2.48f}) * model);
        }
        if (d < 53 && forward > -9 && type == 0 && !upper) {
            m.draw("grvPot", S(1.22f) * T({2.41f, .15f, 2.99f}) * model);
            m.draw("grvUrn", S(.86f) * T({-2.41f, .14f, 3.11f}) * model);
        }
        if (d < 62 && forward > -10 && (gallery || type == 1)) {
            if (gallery) {
                m.draw("vScreen", S({1.1f, .95f, 1}) * T({0, .19f, 2.25f}) * model);
                for (float side : {-1.f, 1.f}) {
                    m.draw("grvDrops", S(.82f) * T({side * 2.97f, 4.19f, 2.98f}) * model);
                    m.draw("grvTrough", S(.73f) * Y(pi / 2) * T({side * 2.03f, .13f, 2.86f}) * model);
                    for (int j = 0; j < 3; j++)
                        m.draw(j == 1 ? "grvSpray" : "grvIris",
                               S(.66f) * Y(j * 2.399f) * T({side * (1.53f + j * .51f), .75f, 2.86f}) * model);
                }
            }
            for (float side : {-1.f, 1.f})
                m.draw("vLantern", S(.78f) * T({side * 3.21f, .14f, 2.69f}) * model);
        }
        return true;
    }
    if (p.key == "tower0" || p.key == "tower1") {
        bool tall = p.key == "tower1";
        m.draw(tall ? "vBeacon" : "vWatch", (tall ? Y(pi) : Y(0)) * model);
        return true;
    }
    if (p.key == "wall") {
        m.draw("vWall", (q.x > 20 || q.z == 75 ? Y(pi) : Y(0)) * model);
        return true;
    }
    if (p.key == "gatehouse") {
        // Opening centre y=11.24. The sill is sunk below the road.
        m.draw("vRound", S({1.12f, 1.06f, 1.f}) * T({-4, 6.0f, 74.22f}));
        return true;
    }
    if (p.key == "roseFront") {
        m.draw("vRound", S({1.02f, 1.15f, .92f}) * T({-4, 7.22f, 108.87f}));
        m.draw("vDoor", S({1.13f, 1.47f, 1}) * Y(pi) * T({-4, 8.67f, 110.14f}));
        m.draw("vHall", S({2.28f, 1.75f, 1.58f}) * T({-4, 26.92f, 117.83f}));
        return true;
    }
    if (p.key == "lamp") {
        if (d < 90)
            m.draw("vLantern", model);
        return true;
    }
    if (p.key == "market") {
        bool kiosk = q.z == 88 || q.z == 100 || q.z == 17;
        m.draw(kiosk ? "vKiosk" : "vStand", model);
        if (d < 58 && forward > -5) {
            if (kiosk) {
                // The counter lip is 67 cm above the local origin.
                if (q.z == 100) {
                    m.draw("grvBasket", S(.59f) * T({.36f, .665f, .77f}) * model);
                    m.draw("grvPot", S(.64f) * T({-.57f, .665f, .8f}) * model);
                } else
                    m.draw("vGoods", S({.57f, .85f, .68f}) * T({0, -.162f, .52f}) * model);
                m.draw("grvLamp", S(.76f) * T({1.23f, 1.867f, .79f}) * model);
            } else {
                bool books = q.x > 0 || q.z == 92;
                m.draw(books ? "grvShelf" : "grvChest",
                       S({.74f, books ? .55f : .74f, .74f}) * Y(pi) * T({0, .054f, -.61f}) * model);
                m.draw("grvLamp", S(1.04f) * T({1.22f, 3.01f, .97f}) * model);
                m.draw("vLantern", S(.78f) * T({-1.46f, 0, .71f}) * model);
                m.draw("grvCounter", S(.84f) * Y(pi) * T({0, .052f, .55f}) * model);
                m.draw(books ? "grvDrum" : "grvBasket",
                       S(books ? .81f : .55f) * T({1.49f, .054f, .12f}) * model);
            }
        }
        return true;
    }
    if (p.key == "rock" && q.x > 13 && q.x < 54 && q.z > 56 && q.z < 75 && p.size.x >= 1) {
        bool boulder = p.size.x < 3;
        m.draw(boulder ? "vTalus" : p.size.y > 6 ? "vCrag" : "vShelf", model);
        return true;
    }
    if (p.key == "rock" && p.size.x < .99f && d < 36 && p.size.x > .43f && forward > -2) {
        m.draw("vStone", model);
        return true;
    }
    return false;
}

// Tall outer formations stand beyond the playable bounds and the flight lane.
void ridges(Meshes &m, const Scene &scene) const {
    for (int j = 0; j < 38; j++) {
        float a = j * tau / 38;
        float h = 29 + 21 * sin(a * 5 + .36f) + 13 * cos(a * 13);
        V q{13 + sin(a) * (137 + 12 * cos(a * 8)), .39f * h - 8, 46 + cos(a) * 152};
        if (dot(q - scene.pos(), scene.forward()) < -53)
            continue;
        m.draw(j % 4 == 1   ? "vPinnacle"
               : j % 3 == 1 ? "vBluff"
                            : "vKarst",
               S({18 + 7 * cos(11 * a), max(21.f, h), 22 + 7 * sin(a * 4)}) * Y(a) * T(q), rgb(0xb3cadf));
    }
}
