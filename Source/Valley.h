#pragma once
#include "Common.h"

float river(float z) {
    return 26 + 4.8f * sin(z * .083f);
}
float road(float z) {
    return -2.45f * sin(z * .095f) - smooth((z - 46) / 29) * 4;
}
float field(float x, float z) {
    float d = abs(x - river(z));
    float pond = sq((x - 32) / 14) + sq((z - 55) / 12);
    float valley =
        1.6f + .55f * sin(z * .118f) + .34f * sin(x * .255f + z * .084f) + .32f * sin(x * .127f - z * .143f);
    float hills = 6 * smooth((-x - 19) / 36) + 4 * smooth((x - 50) / 34) + 4 * smooth((-z - 7) / 27);
    hills += (sin(x * .171f) + sin(z * .12f)) * smooth((abs(x) - 23) / 20);
    float h = valley + hills + 3.8f * smooth((14 - z) / 24) * smooth((18 - abs(x)) / 15);
    h = lerp(h, 2.3f, smooth((14 - abs(z - 32)) / 11));
    h = lerp(h, 8.8f, smooth((z - 54) / 22) * smooth((27 - x) / 14));
    h += 7 * smooth((x - 49) / 28) * smooth((z - 44) / 22);
    h = lerp(-1.2f, h, smooth((d - 4.45f) / 5.7f) * smooth((pond - .54f) / .8f));
    float ring = sqrt(sq(x - 72) + sq(z - 69));
    h = lerp(8.45f, h, smooth((ring - 14) / 9));
    return h;
}
float floorY(float x, float z) {
    if (abs(z - 32) < 3.27f && abs(x - 28) < 15.2f)
        return 2.39f + 1.39f * max(0.f, 1 - sq((x - 28) / 15));
    return field(x, z);
}
V land(float x, float z) {
    return {x, floorY(x, z), z};
}
float pathWidth(float x, float z) {
    float r = abs(x - road(z)) - 2.35f;
    r = min(r, abs(z - 32) - 2.52f + max(0.f, max(-33 - x, x - 68)));
    if (z > 75 && x < 16 && x > -34 && z < 122)
        r = min(r, min(abs(remainderf(x + 4, 11)), abs(remainderf(z - 79, 11))) - 2.31f);
    return r;
}
float innWalk(float x, float z) {
    return max(abs(z - 12.36f) - 1.19f, abs(x + 5.72f) - 3.62f);
}
V meadow(float x, float z) {
    float f = .45f + .25f * sin(.4f * x + .23f * z) + .21f * cos(.56f * z) + .12f * sin(x * 1.8f - z * .7f);
    return mix(rgb(0x50843d), rgb(0xc2c551), f);
}
V earth(float x, float z) {
    float r = sqrt(sq(x - 72) + sq(z - 69));
    if (r < 12)
        return mix(rgb(0x645162), rgb(0xae8866), .35f + .21f * cos(r * 3) + .29f * sin(x + z));
    V grass = meadow(x, z);
    float f = min(pathWidth(x, z), innWalk(x, z)) + .24f * sin(5 * x + z) + .23f * cos(z * 3 - x * .57f);
    V dirt = mix(rgb(0xc19662), rgb(0xe4be86), .45f + .23f * cos(z * 1.7f));
    if (z > 73 && x < 17 && x > -35 && z < 122)
        return mix(rgb(0xbbab9a), rgb(0xd4c9b4), smooth(1 - f));
    return mix(mix(grass, dirt, smooth(.83f - f)), rgb(0xb6a580), smooth((.85f - field(x, z)) / .86f));
}
struct Prop {
    string key;
    V pos, size, color;
    float yaw;
};
struct Solid {
    V p;
    float w, d;
    float high;
};
struct Valley {
    vector<Prop> props;
    vector<Solid> solids;
    vector<V> lamps, mills;
    mt19937 rng{926};
    float random(float l, float r) { return uniform_real_distribution<float>(l, r)(rng); }
    void put(string key, V p, V scale = {1, 1, 1}, float yaw = 0, V dye = {1, 1, 1}) {
        props.push_back({key, p, scale, dye, yaw});
        if (key == "lamp")
            lamps.push_back(p + V{0, 3.2f, 0});
    }
    void solid(V p, float w, float d, float high = 7.8f) { solids.push_back({p, w, d, high}); }
    bool blocked(V p, float pad = .3f) const {
        if (p.y > 14.7f && p.y < 18.9f && abs(p.z - 75) < 1.44f && abs(p.x + 4) < 5)
            return true;
        for (auto &s : solids)
            if (abs(p.x - s.p.x) < s.w + pad && abs(p.z - s.p.z) < s.d + pad && p.y < s.p.y + s.high)
                return true;
        return false;
    }
    static bool onParapet(V p, float pad) {
        return abs(p.x - 28) < 15 + pad && abs(abs(p.z - 32) - 3) < .24f + pad;
    }
    bool walkable(V p, float pad = .3f) const {
        if (p.x < -64 || p.x > 94 || p.z < -38 || p.z > 131 || p.y < .04f)
            return false;
        // Keep feet on the bridge deck, inside its parapets.
        if (onParapet(p, pad))
            return false;
        return !blocked(p, pad);
    }
    bool clearWalk(V a, V b, float pad = .3f) const {
        int n = max(1, int(ceil(dist(a, b) / .33f)));
        float y = floorY(a.x, a.z);
        for (int i = 1; i <= n; i++) {
            V p = mix(a, b, float(i) / n);
            p.y = floorY(p.x, p.z);
            if (!walkable(p, pad) || abs(p.y - y) > .53f)
                return false;
            y = p.y;
        }
        return true;
    }
    bool sight(V a, V b) const {
        int n = max(1, int(ceil((b - a).length() / .29f)));
        for (int i = 1; i < n; i++) {
            V p = mix(a, b, float(i) / n);
            if (blocked(p, .04f) || p.y < floorY(p.x, p.z))
                return false;
        }
        return true;
    }
    // Camera is a swept sphere. The final bisection keeps it off wall faces
    // even at photo-mode distances, where a fixed number of samples would tunnel.
    float cameraLimit(V focus, V backwards, float radius) const {
        auto free = [&](float d) {
            V p = focus + backwards * d;
            return !blocked(p, .19f) && p.y > floorY(p.x, p.z) + .23f &&
                   !(onParapet(p, .16f) && p.y < floorY(p.x, 32) + 1.02f);
        };
        float safe = 0;
        for (float t = .22f; t < radius + .22f; t += .22f) {
            float end = min(radius, t);
            if (!free(end)) {
                for (int i = 0; i < 6; ++i) {
                    float mid = (safe + end) * .5f;
                    if (free(mid))
                        safe = mid;
                    else
                        end = mid;
                }
                return safe;
            }
            safe = end;
        }
        return radius;
    }
    V move(V p, V dx) const {
        V q = p;
        int steps = max(1, int(ceil(dx.length() / .24f)));
        dx = dx * (1.f / steps);
        for (int i = 0; i < steps; i++)
            for (int axis = 0; axis < 2; axis++) {
                V t = q;
                if (axis)
                    t.z += dx.z;
                else
                    t.x += dx.x;
                if (t.y > 12.75f && t.y < 18.8f && abs(t.z - 75) < 1.42f && abs(t.x + 4) < 5)
                    continue;
                if (t.x < -64 || t.x > 94 || t.z < -38 || t.z > 131 || blocked(t))
                    continue;
                if (onParapet(t, .25f) && !onParapet(q, .25f) && t.y < floorY(t.x, 32) + .77f)
                    continue;
                if (floorY(t.x, t.z) < -.12f && p.y < .4f)
                    continue;
                q = t;
            }
        return q;
    }
    void shape(Meshes &m) {
        vector<Vertex> v;
        auto quad = [&](V a, V b, V c, V d, V n, V col, int id) {
            for (V p : {a, b, c, a, c, d})
                v.emplace_back(p, n, col, id);
        };
        // Continuous height field. Draw the bridge deck separately from the riverbed.
        auto terrain = [](float x, float z) {
            float h = field(x, z);
            V n{field(x - .25f, z) - field(x + .25f, z), .5f, field(x, z - .25f) - field(x, z + .25f)};
            return Vertex({x, h, z}, n.unit(), earth(x, z), z > 73 && x < 17 && x > -35 && z < 122 ? 3 : 10);
        };
        for (int i = -185; i < 245; i++) {
            auto a = terrain(i * .5f, -39), b = terrain(i * .5f + .5f, -39);
            for (int j = -77; j <= 305; j++) {
                auto c = terrain(i * .5f, j * .5f), d = terrain(i * .5f + .5f, j * .5f);
                v.insert(v.end(), {a, b, c, b, d, c});
                a = c;
                b = d;
            }
        }
        m.add("land", v);
        quad({-92, 0, -40}, {122, 0, -40}, {122, 0, 151}, {-92, 0, 151}, {0, 1, 0}, {1, 1, 1}, 8);
        m.add("river", v);
        quad({27, 0, 60}, {37, 0, 60}, {37, 23, 63}, {27, 23, 63}, {0, 0, -1}, {1, 1, 1}, 9);
        m.add("falls", v);
        for (int i = 0; i < 30; i++) {
            float x = 13.5f + i, y = floorY(x, 32);
            put("block", {x, y - .245f, 32}, {1.01f, .48f, 6.2f});
            for (float s : {-1, 1}) {
                put("block", {x, y + .29f, 32 + 2.99f * s}, {1, .66f, .34f});
                put("block", {x, y + .65f, 32 + 2.99f * s}, {1, .13f, .46f});
                if (i % 6 == 0) {
                    put("block", {x, y + .32f, 32 + 2.99f * s}, {.68f, 1.14f, .68f});
                    put("lamp", {x, y + .86f, 32 + 2.99f * s}, {.7f, .7f, .7f});
                }
            }
            if (i % 6 < 2)
                put("block", {x, .42f, 32}, {1, y + .75f, 6.04f});
        }
        // Distant serrated ridgeline with snowcaps.
        auto peak = [&](float a, float d, float h, float r) {
            V o = dir(a) * d + V{0, -9, 38};
            auto at = [&](int i, int j) {
                float f = j / 12.f, b = tau * i / 21;
                float radius = r * (1 - f) * (1 + .21f * sin(i * 5.983f + j * .7f) + .14f * cos(i * 6.9f));
                return o + dir(b) * radius +
                       V{r * .21f * f, h * f + sin(b * 5 + j) * h * .051f * (1 - f), r * .15f * sin(f * 6)};
            };
            for (int j = 0; j < 12; j++)
                for (int i = 0; i < 21; i++) {
                    V a = at(i, j), b = at((i + 1) % 21, j), c = at(i, j + 1), d = at((i + 1) % 21, j + 1);
                    V n = cross(b - a, c - a).unit();
                    V col = mix(rgb(0x424e60), rgb(0x92949f), random(.12f, .95f));
                    if (a.y > 43 + random(-5, 8))
                        col = rgb(0xe3ecf7);
                    quad(a, b, d, c, n, col, 12);
                }
        };
        for (int i = 0; i < 100; i++)
            peak(i * 2.4f, random(155, 248), random(44, 105), random(34, 68));
        m.add("mountains", v);
        for (int i = 0; i < 34; i++) {
            float a = i * .195f, x = 32 + cos(a) * 16, z = 56 + sin(a) * 11;
            if (z < 59)
                continue;
            float h = random(13, 24);
            put("rock", {x, h * .39f, z + 4}, {random(4, 9), h * .72f, random(3, 6)}, a, rgb(0x938984));
            solid({x, 18, z + 4}, 3, 3);
        }
        for (float x : {25.f, 39.f})
            for (int j = 0; j < 6; j++) {
                put("rock", {x + random(-1, 1), j * 3.51f, 61 + j * .51f}, {3.7f, 5, 3.91f}, float(j),
                    rgb(0x988982));
            }
        // Village and mill
        auto house = [&](float x, float z, int type, float a, float scale) {
            V p = land(x, z);
            p.y -= .22f;
            put("inn" + to_string(type), p, {scale, scale, scale}, a);
            put("block", p - V{0, .6f, 0}, {6.99f * scale, 1.37f, 6 * scale}, a);
            solid(p, scale * (abs(sin(a)) > .6f ? 3.19f : 3.73f), scale * (abs(sin(a)) > .6f ? 3.73f : 3.19f));
        };
        house(-12, 14, 0, 1.95f, 1.07f);
        house(-16, 24, 2, 1.57f, .87f);
        house(10, 25, 1, -1.74f, .89f);
        for (int i = 0; i < 3; i++) {
            house(-9 - i * 2, 41 + i * 10, i, 1.57f, .93f);
            house(9, 41 + i * 10, 2 - i, -1.57f, .84f);
            house(-26, 40 + i * 11, i, 0, .88f);
        }
        for (auto p : {land(-30, 16), land(58, 18)}) {
            put("mill", p);
            mills.push_back(p);
            solid(p, 2.8f, 2.8f);
        }
        for (float x : {-5.f, 4.f}) {
            for (int i = 0; i < 5; i++)
                if (x > 0 || i < 3)
                    put("rail", land(x, 1.5f + i * 3), {1, 1, 1}, pi / 2);
        }
        for (int j = 0; j < 8; j++) {
            float z = 4 + j * 9.f;
            for (float s : {-1, 1}) {
                float x = road(z) + s * 3.71f;
                if (s < 0 && j == 1)
                    z = 15.38f;
                put(j % 2 ? "lamp" : "banner", land(x, z), {1, 1, 1}, pi * .91f);
            }
        }
        // Fortified upper district. The central street and gate are kept open.
        auto tower = [&](float x, float z, float scale, int tall) {
            V p = land(x, z);
            put("tower" + to_string(tall), p, {scale, scale, scale});
            solid(p, 3.38f * scale, 3.38f * scale, scale * (tall ? 27 : 19));
        };
        for (float s : {-1, 1}) {
            for (int j = 0; j < 3; j++) {
                float x = -4 + s * (10 + 10 * j);
                V p = land(x, 75);
                put("wall", p);
                solid(p, 5, 1.31f);
            }
            tower(-4 + s * 6, 75, 1.06f, 0);
            tower(-4 + s * 32, 75, 1.16f, 1);
            for (int j = 0; j < 4; j++) {
                float x = -4 + s * 31, z = 80 + j * 10;
                V p = land(x, z);
                put("wall", p, {1, 1, 1}, pi * .5f);
                solid(p, 1.32f, 5);
                for (int k = 0; k < 2; k++)
                    house(-4 + s * (10 + k * 11), z + 3, (j + k) % 2, pi, .84f);
            }
            tower(-4 + s * 8, 109, 1.2f, 1);
            tower(-4 + s * 14, 119, 1.37f, 0);
        }
        put("block", {-4, 16.8f, 75}, {10, 3.72f, 2.5f});
        tower(-4, 117, 1.93f, 1);
        put("block", {-4, 18, 118}, {28, 22, 13});
        solid({-4, 12, 118}, 14, 6.5f);
        for (int i = 0; i < 6; i++)
            for (float s : {-1, 1})
                put("lamp", land(-4 + s * 3.7f, 78 + i * 5));
        // Ritual ring
        for (int i = 0; i < 12; i++) {
            if (i == 6 || i == 7 || i == 8)
                continue;
            V p = dir(i * tau / 12) * 11 + V{72, 0, 69};
            p = land(p.x, p.z);
            put("rock", p, {1.25f, random(1.7f, 4.7f), 1.25f}, float(i), rgb(0x5a5771));
            put("crystal", p + V{0, 4, 0}, {.38f, 1.62f, .38f}, float(i), rgb(0xff7653));
        }
        // Market booths leave the main quest road clear, with a small courtyard
        // between the royal gate and the observatory.
        auto stall = [&](float x, float z, float angle, unsigned tint) {
            V p = land(x, z);
            put("market", p, {1, 1, 1}, angle, rgb(tint));
            solid(p, 1.01f, 1.84f, 2.85f);
            V barrel = land(x, z + 2.38f);
            put("cask", barrel, {.92f, .92f, .92f}, angle);
            solid(barrel, .4f, .4f, 1.1f);
        };
        stall(4.76f, 17, -1.64f, 0x903327);
        stall(-9.2f, 24, pi * .5f, 0x27617b);
        for (int j = 0; j < 3; j++) {
            stall(-8.16f, 84 + j * 8.f, pi * .5f, j % 2 ? 0x315b66 : 0x8d3541);
            stall(.25f, 88 + j * 8.f, -pi * .5f, j % 2 ? 0x3a5584 : 0xc87b31);
        }
        for (V p : {land(-6.2f, 8), land(6, 37), land(4, 78), land(-21, 16)}) {
            put("wagon", p, {1, 1, 1}, .27f);
            solid(p, 1.06f, 1.19f, 1.8f);
        }
        for (int i = 0; i < 940; i++) {
            float x = random(-84, 106), z = random(-34, 141);
            auto p = land(x, z);
            if (pathWidth(x, z) < 3 || p.y < 1 || blocked(p, 2) || dist(p, {72, 0, 69}) < 14 ||
                dist(p, {0, 0, 0}) < 12 || dist(p, {55, 0, 34}) < 10 || dist(p, {43, 0, 49}) < 12 ||
                dist(p, {58, 0, 52}) < 6 || dist(p, {-26, 0, 24}) < 8 || dist(p, {-18, 0, 32}) < 4 ||
                dist(p, {46, 0, 32}) < 6 || dist(p, {54, 0, 46}) < 8)
                continue;
            if (x > -34 && x < 18 && z < 121 && z > -7 && random(0, 1) < .82f)
                continue;
            float r = random(.57f, 1.56f);
            bool pine = x > 37 || z > 89 || x < -38;
            unsigned colors[] = {0x77a741, 0xa0b643, 0x548652, 0x418058, 0xfabe39, 0xf69526};
            put(pine ? "pine" : "oak", p, {r, r * random(.91f, 1.31f), r}, random(0, tau),
                pine ? rgb(0xb7e1d4) : rgb(colors[rng() % 6]));
            solid(p, .26f * r, .26f * r);
        }
        for (auto p : {land(-8, 4), land(9, 11), land(-6, 24), land(14, 40), land(15, 20), land(-11, 0)}) {
            put("oak", p, {1.24f, 1.36f, 1.24f}, p.x, rgb(p.x < 0 ? 0xffb62b : 0x82bc4e));
            solid(p, .46f, .46f);
        }
        for (int i = 0; i < 1900; i++) {
            float x = random(-56, 91), z = random(-25, 93);
            if (i < 500)
                x = river(z) + (rng() % 2 ? 1 : -1) * random(5, 8);
            V p = land(x, z);
            if (dist(p, {72, 0, 69}) < 12 || pathWidth(x, z) < .48f || p.y < -.5f)
                continue;
            float r = random(.07f, .66f);
            put("rock", p, {r * 1.27f, r * .73f, r}, x, rgb(0xb2aba0) * random(.61f, 1));
        }
        for (int i = 0; i < 33; i++)
            for (int j = 0; j < 36; j++) {
                float x = -43.4f + i * .63f + random(-.08f, .08f), z = 11 + j * .5f;
                if (abs(z - 23) < 1.3f || dist({x, 0, z}, {-30, 0, 16}) < 3.6f)
                    continue;
                put("wheat", land(x, z), {1, random(.68f, 1.08f), 1}, random(-.41f, .41f));
            }
        solid(land(-4, 110.41f), 2.34f, 1.09f, 5.5f);
        // Reusable blade patches, with individual clumps scattered across the ground.
        for (int k = 0; k < 4; k++) {
            for (int j = 0; j < 37; j++) {
                V p{random(-.43f, .43f), -.043f, random(-.43f, .43f)};
                float h = random(.11f, .44f);
                V d = dir(random(0, tau)) * .027f;
                V tip = p + V{random(-.13f, .13f), h, random(-.1f, .1f)};
                V n{0, 1, 0}, base{.62f, .69f, .57f};
                v.emplace_back(p - d, n, base, 1);
                v.emplace_back(p + d, n, base, 1);
                v.emplace_back(tip, n, V{1, 1, .89f}, 1);
            }
            m.add("grass" + to_string(k), v);
        }
        for (int i = 0; i < 96; i++) {
            float a = i * tau / 96, b = (i + 1) * tau / 96;
            quad(dir(a) * .94f, dir(a), dir(b), dir(b) * .94f, {0, 1, 0}, {1, 1, 1}, 0);
        }
        m.add("fxring", v);
        // Camera-facing translucent particles use the local corners for a soft radial falloff.
        quad({-1, -1, 0}, {-1, 1, 0}, {1, 1, 0}, {1, -1, 0}, {0, 0, 1}, {1, 1, 1}, 15);
        m.add("fxmist", v);
        m.batches["fxball"] = m.batches.at("spark");
        m.batches["fxbar"] = m.batches.at("dye");
    }
    void submit(Meshes &m, const Scene &scene, float t) {
        V eye = scene.pos();
        for (string key : {"mountains", "land", "river", "falls"})
            m.draw(key, S(1));
        for (auto &p : props) {
            float d = dist(p.pos, eye);
            V a = scene.forward();
            float f = dot(p.pos - eye, a);
            if ((p.key == "oak" || p.key == "pine" || p.key == "rock" || p.key == "crystal" ||
                 p.key == "banner") &&
                f < 7 && f > -5 &&
                dist(p.pos, eye + a * f) < (p.key == "oak"    ? 4.15f
                                            : p.key == "pine" ? 2.66f
                                                              : 1.39f))
                continue;
            if (d > 178 || (d > 38 && dot(p.pos - eye, scene.forward()) < -23))
                continue;
            if (p.key == "wheat" && d > 53)
                continue;
            if (p.key == "rock" && d > 65 && p.size.x < 1)
                continue;
            m.draw(p.key == "oak" ? (d < 29 ? "oak0" : "oak1") : p.key, S(p.size) * Y(p.yaw) * T(p.pos), p.color);
        }
        for (V p : mills)
            m.draw("sail", Z(t * .38f) * T(p + V{0, 7.6f, 2.81f}));
        mt19937 gen;
        uniform_real_distribution<float> u(0, 1);
        for (int z = int(eye.z) - 33; z < int(eye.z) + 34; z++) {
            gen.seed(41771 + z);
            for (int x = -88; x < 116; x++) {
                if (abs(eye.x - x) > 33) {
                    gen.discard(24);
                    continue;
                }
                for (int j = 0; j < 6; j++) {
                    float xx = x + u(gen), zz = z + u(gen), seed = u(gen), a = u(gen);
                    float d2 = sq(xx - eye.x) + sq(zz - eye.z);
                    if (d2 > 1070 || d2 > 400 && j > 1 || d2 > 98 && j > 3 ||
                        zz > 73 && xx < 17 && xx > -35 && zz < 122)
                        continue;
                    if (sq(xx - 72) + sq(zz - 69) < 136 ||
                        min(pathWidth(xx, zz), innWalk(xx, zz)) < .21f + seed * .35f || field(xx, zz) < .32f)
                        continue;
                    V p = land(xx, zz);
                    if (dot(p - eye, scene.forward()) < -1)
                        continue;
                    bool flower = seed < .072f + .065f * sin(xx * 1.36f + zz * .65f);
                    float h = (.56f + .75f * a) * sat((34 - sqrt(d2)) * .25f);
                    m.draw(flower ? "flower" + to_string(int(a * 3) % 3) : "grass" + to_string(j % 4),
                           S({1, h, 1}) * Y(a * 6.28f) * T(p), flower ? V{1, 1, 1} : meadow(xx, zz) * 1.22f);
                }
            }
        }
        for (int i = 0; i < 154; i++) {
            float f = fmodf(t * .38f + i * .137f, 1);
            V p{32 + 4.8f * sin(i * 7.f) + f * cos(i * 3.84f), .18f + f * 2.42f, 59.8f - f * 3 + cos(i * 1.6f)};
            m.draw("fxmist", S(.82f + f * 2.3f) * T(p), rgb(0xb2faff), .11f * (1 - f));
            m.draw("fxball", S(.043f * (1 - f)) * T(p + V{0, .24f, 0}), rgb(0xb7e8ff), .62f * (1 - f));
        }
        for (V lamp : lamps) {
            if (dist(lamp, eye) > 46)
                continue;
            m.draw("fxmist", S(1.65f) * T(lamp), rgb(0xffa647), .38f * (1.13f - scene.sun.w));
        }
    }
};
