#pragma once
#include "Basin.h"
#include "Belfry.h"
#include "Airship.h"
#include "Quay.h"
#include "Reed.h"

float river(float z) {
    return 26 + 4.8f * sin(z * .083f);
}
float road(float z) {
    return -2.45f * sin(z * .095f) - smooth((z - 46) / 29) * 4;
}
float valleyGround(float x, float z) {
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
    return aerie::elevation(x, z, lunar::elevation(x, z, quay::bank(x, z, h)));
}
float field(float x, float z) {
    return reed::ground(x, z, valleyGround(x, z));
}
float floorY(float x, float z) {
    if (float y = quay::surface(x, z); y > 0)
        return y;
    if (abs(z - 32) < 3.27f && abs(x - 28) < 15.2f)
        return 2.39f + 1.39f * max(0.f, 1 - sq((x - 28) / 15));
    return field(x, z);
}
V land(float x, float z) {
    return {x, floorY(x, z), z};
}
float originalRoad(float x, float z) {
    float r = abs(x - road(z)) - 2.35f;
    r = min(r, abs(z - 32) - 2.52f + max(0.f, max(-33 - x, x - 68)));
    if (z > 75 && x < 16 && x > -34 && z < 122)
        r = min(r, min(abs(remainderf(x + 4, 11)), abs(remainderf(z - 79, 11))) - 2.31f);
    return r;
}
float pathWidth(float x, float z) {
    if (x >= 38 && x <= 58)
        return min(originalRoad(x, z), reed::path(x, z));
    if (x >= 0 && x <= quay::east && abs(z - quay::z) < 4.3f)
        return min(originalRoad(x, z), quay::path(x, z));
    if (x > 58)
        return min(originalRoad(x, z), aerie::roadEdge(x, z));
    return x < -30 ? min(originalRoad(x, z), lunar::path(x, z)) : originalRoad(x, z);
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
    if (x < -32 && lunar::reach(x, z) < 17.2f) {
        float r = lunar::reach(x, z);
        float t = .5f + .34f * sin(x * 1.64f + z * .586f) + .16f * sin(z * 1.482f);
        V moss = mix(rgb(0x17645e), rgb(0x488d78), t);
        V paving = mix(rgb(0x718a9d), rgb(0xb5b9c4), t);
        return mix(meadow(x, z), mix(moss, paving, smooth(.46f - lunar::path(x, z))), smooth((17.2f - r) / 2.86f));
    }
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
            lamps.push_back(p + V{0, 3.19f * scale.y, 0});
    }
    void solid(V p, float w, float d, float high = 7.8f) { solids.push_back({p, w, d, high}); }
    bool blocked(V p, float pad = .3f) const {
        // The narrow gold ring is centred at the measured inner radius of vRound.
        if (abs(p.x + 4) < 5 && p.y > 7.5f && p.y < 24.5f) {
            if (abs(p.z - 75.02f) < .14f + pad && sq(abs(p.x + 4) + pad) + sq(p.y - 11.2f) > sq(3.05f))
                return true;
            if (p.y > 14.35f && p.z > 73.6f - pad && p.z < 77.52f + pad)
                return true;
        }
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
            if (blocked(p, .04f) || quay::overhead(p, .04f) || p.y < floorY(p.x, p.z))
                return false;
        }
        return true;
    }
    // Camera is a swept sphere. The final bisection keeps it off wall faces
    // even at photo-mode distances, where a fixed number of samples would tunnel.
    float cameraLimit(V focus, V backwards, float radius) const {
        auto free = [&](float d) {
            V p = focus + backwards * d;
            return !blocked(p, .19f) && !quay::overhead(p, .19f) && p.y > floorY(p.x, p.z) + .23f &&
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
                if (t.y > 11 && abs(t.z - 75) < 2.7f && abs(t.x + 4) < 5 &&
                    blocked(t + V{0, 1.62f, 0}))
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
        // Join the southern edge at full resolution, then stretch the sampling interval out to the foothills.
        auto skirt = [](float z) { return -39.f - z * (1 + .016f * z); };
        for (int i = -185; i < 245; i++) {
            float x = i * .5f;
            auto a = terrain(x, -39), b = terrain(x + .5f, -39);
            for (int row = 1; row <= 60; row++) {
                float z = skirt(float(row));
                auto c = terrain(x, z), d = terrain(x + .5f, z);
                v.insert(v.end(), {a, c, b, b, c, d});
                a = c;
                b = d;
            }
        }
        m.add("land", v);
        // Match the ground triangles exactly, interpolating signed bed height in red.
        auto waterVertex = [](float x, float z) {
            float bed = field(x, z);
            return Vertex({x, 0, z}, {0, 1, 0}, {.5f - bed * .3f, 0, 0}, 8);
        };
        for (int i = 21; i < 97; i++) {
            float x = i * .5f;
            auto a = waterVertex(x, -39), b = waterVertex(x + .5f, -39);
            for (int j = -77; j <= 305; j++) {
                float z = j * .5f;
                auto c = waterVertex(x, z), d = waterVertex(x + .5f, z);
                if (max({a.color, b.color, c.color, d.color}) >= ((8u << 24) | 126u))
                    v.insert(v.end(), {a, b, c, b, d, c});
                a = c;
                b = d;
            }
        }
        for (int i = -116; i < -76; i++)
            for (int j = 90; j < 130; j++) {
                float x = i * .5f, z = j * .5f;
                auto a = waterVertex(x, z), b = waterVertex(x + .5f, z), c = waterVertex(x, z + .5f),
                     d = waterVertex(x + .5f, z + .5f);
                if (max({a.color, b.color, c.color, d.color}) >= ((8u << 24) | 126u))
                    v.insert(v.end(), {a, b, c, b, d, c});
            }
        for (int i = 24; i < 84; i++) {
            float x = i * .5f;
            auto a = waterVertex(x, -39), b = waterVertex(x + .5f, -39);
            for (int row = 1; row <= 60; row++) {
                float z = skirt(float(row));
                auto c = waterVertex(x, z), d = waterVertex(x + .5f, z);
                if (max({a.color, b.color, c.color, d.color}) >= ((8u << 24) | 126u))
                    v.insert(v.end(), {a, c, b, b, c, d});
                a = c;
                b = d;
            }
        }
        m.add("river", v);
        // Six broken sheets accelerate over the lip on ballistic trajectories.
        for (int k = 0; k < 6; k++) {
            float x0 = 27.45f + 1.82f * k;
            auto drop = [&](int i, int j) {
                float u = i / 16.f, t = j / 58.f;
                float x = x0 + (u - .5f) * (1.83f + t * t * .45f) + .3f * sin(5.51f * k) * t;
                float altitude = 22.94f + .32f * sin(k * 1.9f);
                float z = 64.4f + .44f * cos(k * 2.45f) - t * (4.92f + .85f * sin(k * 2.44f));
                z += .155f * cos(x * 3.1f) + .123f * sin(x * 7.8f + t * 9) + .049f * sin(x * 15 + t * 6);
                return Vertex({x, altitude * (1 - t * t) - .37f, z},
                              V{.29f * sin(x * 4), .123f, -max(.01f, t)}.unit(), {u, t, k / 5.f}, 9);
            };
            for (int i = 0; i < 16; i++)
                for (int j = 0; j < 58; j++) {
                    auto a = drop(i, j), b = drop(i + 1, j), c = drop(i, j + 1), d = drop(i + 1, j + 1);
                    v.insert(v.end(), {a, b, c, b, d, c});
                }
        }
        m.add("falls", v);
        // The imported bridge follows floorY along its full span. Retain the piers below the deck.
        put("vBridge", {28, 2.39f, 32}, {1, 1, 1}, pi * .5f);
        for (int i = 0; i < 30; i++) {
            float x = 13.5f + i, y = floorY(x, 32);
            if (i % 6 < 2)
                put("block", {x, .42f, 32}, {1, y + .75f, 6.04f});
        }
        for (float x : {13.61f, 42.39f})
            for (float side : {-1.f, 1.f}) {
                V base{x, floorY(x, 32), 32 + side * 3.02f};
                put("block", base + V{0, .21f, 0}, {.53f, .94f, .51f});
                put("wood", base + V{0, .68f, 0}, {.59f, .13f, .56f});
                put("lamp", base + V{0, .73f, 0}, {.71f, .71f, .71f});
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
        tower(-4, 117, 1.93f, 1);
        put("block", {-4, 17.8f, 118}, {26.2f, 20.75f, 12.9f});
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
            if (originalRoad(x, z) < 3 || (valleyGround(x, z) < 1 && !lunar::reserve(x, z)) ||
                blocked(p, 2) || dist(p, {72, 0, 69}) < 14 || dist(p, {0, 0, 0}) < 12 ||
                dist(p, {55, 0, 34}) < 10 || dist(p, {43, 0, 49}) < 12 || dist(p, {58, 0, 52}) < 6 ||
                dist(p, {-26, 0, 24}) < 8 || dist(p, {-18, 0, 32}) < 4 || dist(p, {46, 0, 32}) < 6 ||
                dist(p, {54, 0, 46}) < 8)
                continue;
            if (x > -34 && x < 18 && z < 121 && z > -7 && random(0, 1) < .82f)
                continue;
            float r = random(.57f, 1.56f);
            bool pine = x > 37 || z > 89 || x < -38;
            unsigned colors[] = {0x77a741, 0xa0b643, 0x548652, 0x418058, 0xfabe39, 0xf69526};
            put(pine ? "pine" : "oak", p, {r, r * random(.91f, 1.31f), r}, random(0, tau),
                pine ? rgb(0xb7e1d4) : rgb(colors[rng() % 6]));
            if (lunar::reserve(x, z) || aerie::reserve(x, z) || quay::reserve(x, z) || reed::reserve(x, z)) {
                props.pop_back();
                continue;
            }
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
            if (dist(p, {72, 0, 69}) < 12 || originalRoad(x, z) < .48f ||
                (valleyGround(x, z) < -.5f && !lunar::reserve(x, z)))
                continue;
            float r = random(.07f, .66f);
            float light = random(.61f, 1);
            if (lunar::reserve(x, z) || aerie::reserve(x, z))
                continue;
            if (!quay::reserve(x, z) && !reed::reserve(x, z) && (abs(z - 32) > 3.82f || abs(x - 28) > 15.7f))
                put("rock", p, {r * 1.27f, r * .73f, r}, x, rgb(0xb2aba0) * light);
        }
        for (int i = 0; i < 33; i++)
            for (int j = 0; j < 36; j++) {
                float x = -43.4f + i * .63f + random(-.08f, .08f), z = 11 + j * .5f;
                if (abs(z - 23) < 1.3f || dist({x, 0, z}, {-30, 0, 16}) < 3.6f)
                    continue;
                put("wheat", land(x, z), {1, random(.68f, 1.08f), 1}, random(-.41f, .41f));
            }
        aerie::place(*this);
        mt19937 firs{389};
        auto seed = [&]() { return uniform_real_distribution<float>(0.f, 1.f)(firs); };
        for (int i = 0; i < 550; i++) {
            float x = -81 + 196 * seed(), z = -39 - 64 * seed();
            if (abs(x - river(z)) < 7.58f || aerie::reserve(x, z))
                continue;
            float r = .77f + .86f * seed();
            put("pine", land(x, z) - V{0, .18f, 0}, {r, r * (.95f + .21f * seed()), r}, tau * seed(),
                rgb(0xa8d3cd));
        }
        solid(land(-4, 110.41f), 2.34f, 1.09f, 5.5f);
        // Dress the existing routes without moving the navigation surface.
        for (float x : {17.f, 23.f, 29.f, 35.f}) {
            float h = floorY(x, 32);
            put("viaduct", {x, h * .19f, 32}, {1, h * .307f, 1});
        }
        for (float x : {14.f, 20.f, 26.f, 32.f, 38.f}) {
            float h = floorY(x, 32);
            put("buttress", {x, h * .19f, 32}, {1, h * .307f, 1});
        }
        for (auto p : mills)
            put("millwork", p);
        for (auto &p : props) {
            if (p.key == "oak" || p.key == "pine")
                for (auto mill : mills)
                    if (abs(p.pos.x - mill.x) < 11.f && abs(p.pos.z - mill.z - 3) < 6.43f)
                        p.size = p.size * .34f;
        }
        put("gatehouse", {-4, 12.42f, 75});
        for (float z : {9.f, 20.3f, 28.f, 42.25f}) {
            float x = road(z);
            put("festoon0", land(x, z) + V{0, 4.31f, 0}, {1.052f, 1, 1}, .09f * sin(z));
        }
        for (int k : {0, 2, 4}) {
            float z = 79.84f + k * 6.15f;
            float lift = k == 2 ? 1.47f : 1.f;
            V anchor = land(-4, z) + V{0, (4.48f + .21f * cos(float(k))) * lift, 0};
            put("festoon1", anchor, {.965f, lift, 1}, .058f * sin(float(k)));
        }
        mt19937 bank(351);
        auto rand01 = [&]() { return uniform_real_distribution<float>(0, 1)(bank); };
        for (int j = 0; j < 1450; j++) {
            float z = rand01() * 110 - 20;
            if (abs(z - 32) < 3.66f)
                continue;
            float x = river(z) + (j % 2 ? 1 : -1) * (4.4f + rand01() * 3.34f);
            if (j % 3 == 0) {
                float a = j * 2.39996f, d = .83f + rand01() * .26f;
                x = 32 + cos(a) * 14 * d;
                z = 55 + sin(a) * 12 * d;
            }
            float h = field(x, z);
            float scale = .56f + .6f * rand01();
            if (h > -.24f && h < .15f && sin(z * 1.32f + x) > .01f)
                put("rushes", {x, h, z}, {scale, scale, scale}, x);
            else if (h < -.34f && h > -.95f && j % 3 == 0 && z < 57)
                put("lotus", {x, .006f, z}, {scale, scale, scale}, x);
        }
        for (int k = 0; k < 27; k++) {
            float x = 23 + rand01() * 18, z = 64 + rand01() * 4;
            float h = 21.6f + .9f * cos(x);
            put("rock", {x, h - 2.5f, z + 2.4f}, {3.32f, 3.65f, 2.91f}, x, rgb(0x698079));
            float s = .4f + .59f * rand01();
            put("pine", {x, h, z + 2.3f}, {s, s, s}, x, rgb(0x98ccc0));
        }
        for (int k = 0; k < 28; k++) {
            float side = k % 2 ? 1.f : -1.f;
            float y = 1.2f + rand01() * 21, x = 32 + side * (5.04f + rand01() * 2.41f);
            float z = 57.82f + y * .136f + .53f * rand01();
            float s = .56f + rand01() * .51f;
            put("rock", {x, y - .52f, z + .75f}, {1.47f * s, .67f * s, 1.23f * s}, x, rgb(0x59695f));
            put("cascadeFern", {x, y - .15f, z - .22f}, {s, s, s}, side * .31f);
        }
        for (const auto *model : {"archTrim", "roseFront", "balcony0", "balcony1", "wallGarden", "joinery0",
                                  "joinery1", "joinery2", "bridgeIvy", "ledge0", "ledge1", "shingle0", "shingle1",
                                  "rearWork", "sailTrim", "millTrim", "firTips", "sycamoreLeaf"})
            check(m.batches.contains(model), format("Missing exterior {} in Content/Lumen.mesh", model));
        // Decorative dressing uses a separate random sequence. No change to the
        // collision surface, scatter seeds used by the village, or NPC pathing.
        for (float side : {-1.f, 1.f}) {
            for (float z : {80.3f, 96.2f})
                put("gBloom", land(-4 + side * 6.15f, z + 1.54f * side), {.658f, 1.34f, .764f}, side * z);
            put("gBloom", land(-4 + side * 5.86f, 105.62f), {.72f, 1.47f, .72f}, side);
        }
        put("roseFront", {-4, 8.8f, 110.205f});
        // Broken terraces of slate and greenery along the waterfall shoulders.
        for (float side : {-1.f, 1.f}) {
            for (int i = 0; i < 19; i++) {
                float y = .43f + i * 1.12f + .66f * rand01();
                float dx = 5.08f + 2.34f * (i % 3) + rand01() * 1.57f + (i < 7 ? 1.45f : 0.f);
                float z = 56.51f + .159f * y + rand01() * .93f;
                float s = .56f + rand01() * .57f;
                V p = {32 + side * dx, y, z};
                put("rock", p + V{0, -1.497f, 1.31f}, {s * 2.31f, 2.52f, s * 1.92f}, y, rgb(0x737571));
                float angle = side * (.67f * rand01() - .38f);
                if ((i * 7 + (side > 0 ? 4 : 1)) % 13 < 7)
                    put(i % 2 ? "ledge1" : "ledge0", p, {s, .62f + .29f * s, s}, angle);
            }
        }
        // Follow a sampled waterline, rather than an assumed fixed river width.
        for (int i = 0; i < 1600; i++) {
            float angle = i * 2.399963f;
            float z = -22 + rand01() * 114;
            float x = river(z) + (i % 2 ? 1 : -1) * (5.14f + rand01() * 3.52f);
            if (i % 4 == 0) {
                float r = .82f + .4f * rand01();
                x = 32 + 14 * r * cos(angle);
                z = 55 + 12 * r * sin(angle);
            }
            if (abs(z - 32) < 3.41f)
                continue;
            float y = field(x, z);
            if (y < -.163f || y > .78f)
                continue;
            float s = .55f + rand01() * .834f;
            put(y > .037f && i % 3 ? "shingle1" : "shingle0", {x, y - .056f, z}, {s, s, s}, angle);
        }
        // Small rock clusters embedded into the road shoulders.
        for (int i = 0; i < 230; i++) {
            float z = rand01() * 70 + .165f;
            if (abs(z - 32) < 3.2f || abs(z - 12) < 1.62f)
                continue;
            float x = road(z) + (i % 2 ? -1 : 1) * (2.23f + .47f * rand01());
            float s = .178f + .337f * rand01();
            put("shingle0", land(x, z) - V{0, .017f, 0}, {s * .72f, s * .69f, s}, z);
        }
        for (auto p : lunar::mirrors)
            solid(p, .68f, .68f, 3.2f);
        solid(lunar::center, 1.13f, 1.13f, 2.37f);
        solid(land(-48, 64), 1.83f, 1.81f, 11.5f);
        for (auto p : {land(-48, 40), land(-59.93f, 60.9f), land(-36.07f, 60.9f)}) {
            float yaw = heading(lunar::center - p);
            for (float side : {-1.f, 1.f})
                solid(p + dir(yaw + pi * .5f) * (2.978f * side), .57f, .57f, 6.4f);
        }
        landscapeGate();
        quay::roof.build(m);
        landing();
        eastWatch(m);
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
        for (int j = 0; j < 2; ++j) {
            float inside = j ? 4.8f : .002f, outside = j ? 12.6f : 1.f;
            for (int i = 0; i < 96; ++i) {
                V a = dir(i * tau / 96), b = dir((i + 1) * tau / 96);
                quad(a * inside, a * outside, b * outside, b * inside, {0, 1, 0}, {1, 1, 1}, 0);
            }
            m.add(j ? "fxSanHalo" : "fxSanDisc", v);
        }
        float opening = acosf(frost::Chimes::slope);
        for (int i = 0; i < 44; ++i) {
            V a = dir(opening * (i / 22.f - 1)), b = dir(opening * ((i + 1) / 22.f - 1));
            quad(a * 1.05f, a * 12.6f, b * 12.6f, b * 1.05f, {0, 1, 0}, {1, 1, 1}, 0);
        }
        m.add("fxIceBlade", v);
        // Camera-facing translucent particles use the local corners for a soft radial falloff.
        quad({-1, -1, 0}, {-1, 1, 0}, {1, 1, 0}, {1, -1, 0}, {0, 0, 1}, {1, 1, 1}, 15);
        m.add("fxmist", v);
        quad({-1, 0, -1}, {-1, 0, 1}, {1, 0, 1}, {1, 0, -1}, {0, 1, 0}, {1, 1, 1}, 40);
        m.add("fxWash", v);
        quad({-21, 0, -41}, {-21, 0, 42}, {21, 0, 42}, {21, 0, -41}, {0, 1, 0}, {.92f, 0, 0}, 8);
        m.add("vaultWater", v);
        m.batches["fxball"] = m.batches.at("spark");
        m.batches["fxbar"] = m.batches.at("dye");
    }
    void leaves(Meshes &m, const Prop &tree, V eye, float t) const {
        // A blade hangs briefly at the edge of the canopy, drifts in a gust,
        // then settles. Use its own clock to freeze the landing point.
        for (int j = 0; j < 19; j++) {
            float seed = tree.pos.z * .913f + tree.pos.x * 1.42f + j * 2.39996f;
            float age = fmodf(120.f + t * (.8f + .17f * cos(seed)) + float(j) * 4.383f + sin(seed) * 2, 12.f);
            float elapsed = min(age, 8.14f), f = elapsed / 8.14f;
            float phase = seed + elapsed * (2.27f + .38f * cos(seed));
            V q = tree.pos + dir(seed) * tree.size.x * (2.34f + .57f * cos(seed * 7));
            q += V{f * (3.7f + 2.82f * cos(seed * 5)) + .67f * sin(phase), 0,
                   1.29f * cos(seed * 4 + f * 5) + .345f * sin(phase)};
            float ground = field(q.x, q.z);
            if (ground < .35f)
                continue;
            float height = max(0.f, (tree.pos.y + 5.67f * tree.size.y - ground) * (1 - f * (.72f + .28f * f)));
            q.y = ground + .034f + height + .189f * sin(phase * 2) * smooth(height);
            float scale =
                smooth(age * 1.74f) * smooth((12 - age) * .93f) * smooth(((q - eye).length() - 1.12f) / 1.36f);
            scale *= .603f + .251f * sin(seed * 7);
            if (scale < .012f)
                continue;
            float roll = .89f * sin(phase * 1.61f) * smooth(height * 2.1f);
            m.draw("sycamoreLeaf", S(scale) * Z(roll) * X(.7f * roll) * Y(seed + elapsed * 1.66f) * T(q),
                   j % 3 ? rgb(0xffac27) : rgb(0xf66a14));
        }
    }
#include "VistaLand.inl"
#include "GroveLand.inl"
#include "QuayLand.inl"
#include "ReedLand.inl"
    void submit(Meshes &m, const Scene &scene, float t, const aerie::Flight *control = nullptr,
                float rotor = 0, int quest = -1) {
        V eye = scene.pos();
        for (string key : {"mountains", "land", "falls"})
            m.draw(key, S(1));
        ridges(m, scene);
        waterfallSeal(m, scene, t, quest);
        // A conservative frustum check avoids a second landscape pass on dry streets.
        V right{scene.right.x, scene.right.y, scene.right.z}, up{scene.up.x, scene.up.y, scene.up.z};
        for (int z = -152; z <= 154; z += 6) {
            float r = abs(z - 55) <= 17 ? 23.f : 11.8f;
            V q = V{river(float(z)), 0, float(z)} - eye;
            float f = dot(q, scene.forward());
            if (f < -r || abs(dot(q, right.unit())) > f * right.length() + r * (1 + right.length()) ||
                abs(dot(q, up.unit())) > f * up.length() + r * (1 + up.length()))
                continue;
            m.draw("river", S(1));
            break;
        }
        if (dist(eye, lunar::center) < 38 && m.batches.at("river").items.empty())
            m.draw("river", S(1));
        for (auto &p : props) {
            float d = dist(p.pos, eye);
            V a = scene.forward();
            float f = dot(p.pos - eye, a);
            if ((p.key == "oak" || p.key == "pine" || p.key == "rock" || p.key == "crystal" ||
                 p.key == "banner" || p.key == "gBloom") &&
                f < 7 && f > -5 &&
                dist(p.pos, eye + a * f) < (p.key == "oak"    ? 4.15f
                                            : p.key == "pine" ? 2.66f
                                                              : 1.39f))
                continue;
            if (d > 178 || (d > 38 && dot(p.pos - eye, scene.forward()) < -23))
                continue;
            if (f < .94f && (p.key == "grvBell" || p.key == "grvLamp" || p.key == "grvDrops") && d < 1.45f)
                continue;
            // Don't let a close trail lamp cover the party while turning towards the seal.
            if (d < 3.1f && f > -.48f &&
                (p.key == "grvBeacon" || p.key == "grvPearl" || p.key == "grvSilk")) {
                V ray = eye + a * f;
                float height = p.key == "grvBeacon" ? .655f : -1.19f;
                float dy = (ray.y - p.pos.y) / (height * p.size.y);
                if (dist(p.pos, ray) < .56f && dy > -.48f && dy < 1.54f)
                    continue;
            }
            if (p.key == "wheat" && d > 53)
                continue;
            if ((p.key == "rushes" || p.key == "lotus") && d > 52)
                continue;
            if (p.key == "rock" && d > 65 && p.size.x < 1)
                continue;
            if (p.key.starts_with("shingle") && (d > 37 || f < -3))
                continue;
            if (p.key.starts_with("ledge") && (d > 72 || f < -8))
                continue;
            Mat model = S(p.size) * Y(p.yaw) * T(p.pos);
            if (gardenProp(m, p, model, scene, d, f, t) || exterior(m, p, model, d, f))
                continue;
            m.draw(p.key == "oak" ? (d < 29 ? "oak0" : "oak1") : p.key, model, p.color);
            if (f >= -13 && d < 58) {
                if (p.key == "mill")
                    m.draw("millTrim", model);
                if (p.key == "viaduct")
                    m.draw("bridgeIvy", model);
            }
        }
        for (V p : mills) {
            Mat rotor = Z(t * .38f) * T(p + V{0, 7.6f, 4.07f});
            m.draw("sail", rotor);
            if (dist(eye, p) < 70)
                m.draw("sailTrim", rotor);
        }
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
                    if (quay::reserve(xx, zz) || reed::reserve(xx, zz) ||
                        (abs(zz - 32) < 3.6f && abs(xx - 28) < 15.5f))
                        continue;
                    V p = land(xx, zz);
                    if (dot(p - eye, scene.forward()) < -1)
                        continue;
                    if ((xx < -32 && lunar::reach(xx, zz) < 14.85f) || (xx > 64 && aerie::radius(xx, zz) < 10.24f))
                        continue;
                    bool flower = seed < .072f + .065f * sin(xx * 1.36f + zz * .65f);
                    // Soften near-camera blades on uphill approaches and low-angle shots.
                    float h =
                        (.54f + .71f * a) * sat((34 - sqrt(d2)) * .25f) * smooth((sqrt(d2) - .64f) / 2.33f);
                    if (h < .01f)
                        continue;
                    if (flower && d2 < 625 && j == 0 && seed < .078f) {
                        float scale = (.62f + .42f * a) * smooth((25 - sqrt(d2)) / 6);
                        if (scale > .08f)
                            m.draw(a < .46f  ? "grvStars"
                                   : a < .8f ? "grvLily"
                                             : "grvSpray",
                                   S(scale) * Y(a * tau) * T(p));
                        continue;
                    }
                    m.draw(flower ? "flower" + to_string(int(a * 3) % 3) : "grass" + to_string(j % 4),
                           S({1, h, 1}) * Y(a * 6.28f) * T(p),
                           flower ? V{1, 1, 1} : mix(meadow(xx, zz), rgb(0x589d6b), .38f) * 1.11f);
                }
            }
        }
        if (dist(eye, {32, 0, 59}) < 84)
            for (int i = 0; i < 248; i++) {
                float f = fmodf(t * (.69f + .21f * sin(i * 6.87f)) + i * .137f, 1);
                V p{32.f + 4.8f * sin(i * 7.f) + f * cos(i * 3.84f), .13f + f * (1 - f) * (4 + 3 * sin(i * 3.3f)),
                    59.8f - f * 3.4f + cos(i * 1.6f)};
                if (i % 2 == 0)
                    m.draw("fxmist", S(.66f + f * 1.77f) * T(p + V{0, f * .8f, 0}), rgb(0xb2faff),
                           (.008f + .039f * scene.sun.w) * (1 - f));
                m.draw("fxball", S(.033f * (1 - f)) * T(p), rgb(0xb7e8ff), (.19f + .55f * scene.sun.w) * (1 - f));
            }
        aerie::draw(m, scene, t, control, rotor);
        for (V lamp : lamps) {
            if (dist(lamp, eye) > 46)
                continue;
            bool hanging = abs(lamp.x - quay::x) < quay::half && abs(lamp.z - quay::z) < quay::half;
            float glow = (hanging ? .14f : .38f) * (1.13f - scene.sun.w);
            m.draw("fxmist", S(hanging ? .78f : 1.65f) * T(lamp), rgb(0xffa647), glow);
        }
        for (auto &[key, b] : m.batches)
            b.scenery = unsigned(b.items.size());
    }
};
