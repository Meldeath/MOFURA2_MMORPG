#pragma once
// Grid metres and expedition sites are baked together by Tools/HighlandsMap.py.
namespace upland {
#include "Ember.inl"
#include "Vanguard.inl"
#include "Flotilla.inl"
constexpr int edge = 4096, span = edge * 2, grid = 2049, columns = grid * 2 - 1, plateSites = 90, count = 180;
constexpr int siteType(int i) {
    return i % 10 == 0 ? 0 : i % 10 <= 2 ? 1 : i % 10 <= 5 ? 2 : i % 10 <= 7 ? 3 : 4;
}
constexpr int plate(V p) {
    return p.x >= edge ? 1 : 0;
}
constexpr const char *continents[] = {"운해 대륙", "적월 대륙"};
constexpr float laneHeight = 366, laneZ = -304;
constexpr int gates = 8;
constexpr V arch(int i) {
    return {3750.f + 215.f * i, laneHeight, laneZ};
}

constexpr const char *regions[] = {"남풍 언덕",   "연무 왕도",   "진홍 수림",   "백사 군도",   "파도 들판",
                                   "유리 협곡",   "만년 설령",   "자운 고원",   "황금 골짜기", "노을 관문",
                                   "월식 궁성",   "홍사 사막",   "산호 해안",   "소금 호수",   "흑요 절벽",
                                   "잿불 분화구", "별바늘 고원", "비취 정원",   "노을 해협",   "적월 제단",
                                   "잔화 포대",   "해류 수문",   "황혼 용광로", "적월 내해"};
constexpr const char *kind[] = {"하늘탑", "바람 비석", "유물 상자", "유적 수호자", "상승 기류"};
constexpr unsigned tint[] = {0x77ba62, 0x68ab83, 0xb7904a, 0x84c49b, 0x62b38c, 0x698f99,
                             0x89a9b9, 0x927ca5, 0xd5ae48, 0xcc7544, 0xdb9859, 0xf4bb61,
                             0xdda38c, 0xb8dbcf, 0x836074, 0x694557, 0xac5451, 0x47a387};
// Keep the brighter cartography swatches independent of the terrain palette.
constexpr unsigned groundTint[] = {0x558d77, 0x428682, 0xad744c, 0x639b89, 0x539076, 0x587e89,
                                   0x80a1b8, 0x786996, 0xb39a58, 0xaa5643, 0xb77e59, 0xe19760,
                                   0xc69187, 0xa1c2ba, 0x594b6b, 0x51384c, 0x884e5e, 0x377d73};
constexpr unsigned leaves[] = {0x74bf58, 0x369476, 0xff5232, 0x3eb998, 0x51c676, 0x43acc3,
                               0x648a99, 0xd580ed, 0xffaf28, 0x44b7a3, 0x77c59f, 0x91b779,
                               0xff7074, 0x80e5ff, 0xe98ada, 0xff5832, 0xff873d, 0x58efc1};
constexpr unsigned marks[] = {0x68eeff, 0x68eeff, 0xffce62, 0xff775b, 0x8effb6};
struct Site {
    V p;
    int type, region;
};
struct Cell {
    int16_t y;
    uint8_t zone, path;
};
struct Land {
    vector<Cell> cells;
    array<Site, count> sites;
    const Cell &at(int x, int z) const {
        return cells[clamp(z, 0, 2048) * columns + clamp(x, 0, columns - 1)];
    }
    const Cell &nearby(V p) const { return at(int((p.x + 4098) * .25f), int((p.z + 4098) * .25f)); }
    float h(int x, int z) const { return at(x, z).y / 16.f; }
    float height(float x, float z) const {
        float a = clamp((x + edge) * .25f, 0.f, float(columns - 1)),
              b = clamp((z + edge) * .25f, 0.f, 2048.f);
        int i = min(columns - 2, int(a)), j = min(2047, int(b));
        a -= i;
        b -= j;
        float p = h(i, j), q = h(i + 1, j + 1);
        return b > a ? p * (1 - b) + q * a + h(i, j + 1) * (b - a)
                     : p * (1 - a) + q * b + h(i + 1, j) * (a - b);
    }
    V ground(float x, float z) const { return {x, max(0.f, height(x, z)), z}; }
    V normal(int i, int j) const { return V{h(i - 1, j) - h(i + 1, j), 8, h(i, j - 1) - h(i, j + 1)}.unit(); }
    V colorAt(int i, int j) const {
        const auto &v = at(i, j);
        float y = v.y / 16.f;
        V c = rgb(groundTint[v.zone]) *
              (.96f + .058f * sin(i * .41f + j * .088f) + .055f * sin(j * .64f - i * .14f));
        if (v.zone >= 9) {
            c = mix(c, rgb(0xd09972), v.path * .0034f);
            c = mix(c, rgb(0xffcf99), smooth((14 - y) / 11));
            return mix(c, rgb(0x352f45), .78f * smooth((y - 730) / 451));
        }
        c = mix(c, rgb(0xb19d79), v.path * .00372f);
        c = mix(c, rgb(0xeacf93), smooth((9 - y) / 7));
        c = mix(c, rgb(0xb0acb3), smooth((y - 418) / 233));
        return mix(c, rgb(0xf2faff), smooth((y - 630) / 85));
    }
    struct Prop {
        V p;
        float size, yaw, radius, height;
        const char *key;
        V dye;
    };
    vector<Prop> ruins;
    static float randAt(int x, int z, unsigned tag) {
        unsigned a = unsigned(x) * 748519u + unsigned(z) * 1376312589u + tag * 214013u;
        a ^= a >> 16;
        a *= 0x7feb352d;
        a ^= a >> 15;
        a *= 0x846ca68b;
        a ^= a >> 16;
        return (a & 0xffffff) * (.000000059604645f);
    }
    template <class F> void trees(V p, int range, F put) const {
        int i = int(floor(p.x / 19)), j = int(floor(p.z / 19));
        for (int a = i - range; a <= i + range; ++a)
            for (int b = j - range; b <= j + range; ++b) {
                float x = (a + randAt(a, b, 1)) * 19, z = (b + randAt(a, b, 2)) * 19;
                if (x < -3920 || x > span + 3920 || abs(z) > 3920 ||
                    emptyGrove[int((z + edge) / 16) * 1024 + int((x + edge) / 16)])
                    continue;
                const Cell &v = nearby({x, 0, z});
                float r = randAt(a, b, 3);
                if (v.zone >= 9) {
                    float density = v.zone == 17   ? .86f
                                    : v.zone == 12 ? .64f
                                    : v.zone == 10 ? .39f
                                    : v.zone == 9  ? .29f
                                    : v.zone >= 14 ? .063f
                                                   : .09f;
                    if (r > density || v.path > 18 || v.y < 42 || v.y > 10600)
                        continue;
                    auto q = ground(x, z);
                    if (normal(int((x + edge) * .25f), int((z + edge) * .25f)).y < .83f)
                        continue;
                    bool spines = v.zone == 11 || v.zone == 14 || v.zone == 15 || v.zone == 16;
                    bool coral = v.zone == 12 || v.zone == 13;
                    float s = .71f + randAt(a, b, 13) * 1.32f;
                    put(Prop{q, s, randAt(a, b, 86) * tau, .51f * s, 8 * s,
                             spines  ? "moonCactus"
                             : coral ? "moonCoral"
                                     : "moonPalm",
                             rgb(leaves[v.zone])});
                    continue;
                }
                if (v.path > 16 || v.y < 66 || v.y > 11500 ||
                    r > (.46f + .25f * sin(x * .026f + z * .018f) + .22f * sin(z * .032f) +
                         (v.zone == 2 ? .31f : 0)))
                    continue;
                V q = ground(x, z);
                bool fir = q.y > 369 || v.zone == 6 || (v.zone == 7 && r < .37f);
                float s = .64f + randAt(a, b, 4) * 1.3f;
                if (q.y > 580)
                    s *= .64f;
                if (normal(int((x + 4096) / 4), int((z + 4096) / 4)).y < .81f)
                    continue;
                put(Prop{q, s, r * 14, .39f * s, (fir ? 11 : 8) * s, fir ? "windFir" : "windTree",
                         rgb(q.y > 552 ? 0xedffff : leaves[v.zone]) * (.77f + .38f * randAt(a, b, 9))});
            }
    }
#include "GalesLand.inl"
    // Produce roadside hamlets with a tower, a mill and smaller buildings facing the path.
    void towns() {
        auto append = [&](const char *name, V p, float size, float yaw, float radius, float ht) {
            ruins.push_back({p, size, yaw, radius * size, ht * size, name, {1, 1, 1}});
        };
        for (int center = 0; center < 27; center++) {
            int i = center / 3 * 10 + center % 3;
            auto home = sites[i].p;
            int n = i == 10 ? 114 : i % 10 == 0 ? 30 : 12;
            for (int j = 0; j < n; j++) {
                float a = 2.39996f * j + center * 1.65f;
                float distance =
                    i == 10 ? 43 + randAt(i, j, 80) * 198 : 30 + randAt(i, j, 80) * (i % 10 == 0 ? 109 : 42);
                V q = home + dir(a) * distance;
                q = ground(q.x, q.z);
                int x = int((q.x + 4096) / 4), z = int((q.z + 4096) / 4);
                if (i == 10 &&
                    (dist(q, home) < 45 || (abs(q.x - home.x) < 13 && q.z < home.z && q.z > home.z - 68)))
                    continue;
                if (q.y < 6 || at(x, z).path > 29 || normal(x, z).y < .957f)
                    continue;
                float s = .96f + randAt(i, j, 92) * .61f;
                bool clear = true;
                for (auto &v : ruins)
                    if (dist(q, v.p) < max(v.radius, 4.f) + 6 * s) {
                        clear = false;
                        break;
                    }
                for (auto &v : sites)
                    if (dist(q, v.p) < (v.type == 3 ? 38 : 21)) {
                        clear = false;
                        break;
                    }
                if (!clear)
                    continue;
                if (j % 11 == 0 || j % 7 == 0)
                    append("gSpire0", q, s * .79f, a + pi, 5.21f, 28);
                else
                    append(j % 3 == 0   ? "gHouse0"
                           : j % 3 == 1 ? "gHouse1"
                                        : "gHouse2",
                           q, s, a + pi, 4.15f, 9);
            }
        }
        // The opening crest frames the capital across the lake.
        for (float side : {-1.f, 1.f}) {
            auto q = sites[0].p + V{side * 10, 0, 32};
            append("gBanner", q, 1.29f, pi, .35f, 7.3f);
            auto bloom = q + V{side * 6.5f, 0, 3.9f};
            bloom = ground(bloom.x, bloom.z);
            if (none_of(ruins.begin(), ruins.end(),
                        [&](const Prop &v) { return dist(bloom, v.p) < v.radius + 4.1f; }))
                append("gBloom", bloom, 1.18f, pi * side * .39f, .62f, 8.f);
            append("gLamp", q + V{-side * 1.63f, 0, 0}, 1.38f, 0, .43f, 4.33f);
        }
        for (int z = 5; z < 2045; z += 5)
            for (int x = 6; x < 2044; x += 5) {
                auto v = at(x, z);
                if (v.path > 0 || v.y < 80 || v.y > 10500 || randAt(x, z, 433) < .66f)
                    continue;
                bool trail = false;
                for (int i : {-3, 3})
                    if (at(x + i, z).path > 143 || at(x, z + i).path > 143)
                        trail = true;
                if (trail && normal(x, z).y > .941f) {
                    V q{float(x * 4 - edge), v.y / 16.f, float(z * 4 - edge)};
                    bool clear = true;
                    for (auto &v : sites)
                        if (dist(q, v.p) < 39) {
                            clear = false;
                            break;
                        }
                    if (clear)
                        append(randAt(x, z, 68) < .74f ? "gLamp" : "gBanner", q, 1.26f,
                               randAt(x, z, 634) * tau, .43f, 7.3f);
                }
            }
        emptyGrove.resize(1024 * 512);
        auto clearPad = [&](V p, float rad) {
            for (int z = max(0, int((p.z + edge - rad) / 16)); z <= min(511, int((p.z + edge + rad) / 16));
                 z++)
                for (int x = max(0, int((p.x + edge - rad) / 16));
                     x <= min(1023, int((p.x + edge + rad) / 16)); x++)
                    emptyGrove[z * 1024 + x] = 1;
        };
        clearPad(altar, 40);
        clearPad(sites[10].p, 47);
        for (auto base : forts)
            clearPad(base, 43);
        for (auto &v : sites)
            clearPad(v.p, v.type == 3 ? 24 : 5);
        for (auto &v : ruins)
            if (v.radius > 2)
                clearPad(v.p, v.radius + 2);
    }
    vector<unsigned char> emptyGrove;
    void buildRuins() {
        auto add = [&](const char *key, V p, float s, float yaw, float radius, float ht, V dye = V{1, 1, 1}) {
            ruins.push_back({p, s, yaw, radius * s, ht * s, key, dye});
        };
        for (int i = 0; i < plateSites; i++) {
            auto site = sites[i];
            auto p = site.p;
            int j = site.region;
            if (site.type < 2) {
                add("gWaystone", p, site.type ? .45f : 1.45f, j == 1 ? 0 : j * .2f, 4, 21);
                if (!site.type) {
                    float u = j == 1 ? 14.f : 4.f + j * .68f;
                    V q = p + dir(j * .68f + 2.3f) * 135;
                    q = ground(q.x, q.z);
                    add("windWheel", q + V{0, 21 * u + 76, 0}, u, j * .37f, 0, 0);
                    for (int k = 0; k < (j == 1 ? 42 : 10); ++k) {
                        float a = k * 2.399f;
                        V loc =
                            p + dir(a) * (j == 1 ? 52 + 184 * randAt(j, k, 7) : 69 + 119 * randAt(j, k, 7));
                        loc = ground(loc.x, loc.z);
                        if (loc.y < 2 || nearby(loc).path > 100 ||
                            normal(int((loc.x + 4096) / 4), int((loc.z + 4096) / 4)).y < .79f)
                            continue;
                        float s = .74f + 1.93f * randAt(j, k, 4);
                        if (j == 1 || j == 4 || (k % 4 == 0 && j != 0)) {
                            if (j == 1)
                                s *= 1.72f;
                            float radius = k % 3 == 2 ? 4.64f : 5.21f;
                            if (any_of(ruins.begin(), ruins.end(), [&](const Prop &v) {
                                    return dist(loc, v.p) < radius * s + v.radius + 3;
                                }))
                                continue;
                            add(k % 3 == 0   ? "gSpire0"
                                : k % 3 == 1 ? "gSpire1"
                                             : "gSpire2",
                                loc, s, a, radius,
                                k % 3 == 0   ? 28.f
                                : k % 3 == 1 ? 35.f
                                             : 37.f);
                        } else if (j == 5 || j == 6 || j == 7)
                            add("windCliff", loc, s * 6, a, 1.09f, 2, rgb(j == 5 ? 0x70dedf : 0xdbe6ff));
                        else
                            add("windRuin", loc, s, a, 1.8f, 10);
                    }
                    for (int k = 0; k < 3; k++) {
                        V a = p + dir(j * .65f + pi) * (55 + k * 53.f);
                        a = ground(a.x, a.z);
                        if (a.y > 2 && normal(int((a.x + 4096) / 4), int((a.z + 4096) / 4)).y > .92f)
                            add("windArc", a, 1.06f + .21f * k, j * .65f, 0, 0);
                    }
                }
            } else if (site.type == 3) {
                for (int k = 0; k < 3; k++)
                    add("windRuin", p + dir(k * 1.45f - .88f) * 24, 1.1f, k * 1.45f + .6f, 1.8f, 10);
            }
        }
        // Keep interaction pads and field fights clear.
        erase_if(ruins, [&](const Prop &v) {
            if (string_view(v.key) == "gWaystone" || string_view(v.key) == "windWheel")
                return false;
            for (auto s : sites)
                if (dist(v.p, s.p) <
                    (s.type == 3 ? 19 : 19 + (string_view(v.key) == "windRuin" ? v.size * 12 : 0)) + v.radius)
                    return true;
            return false;
        });
    }
    V slide(V p) const {
        auto push = [&](const Prop &q) {
            if (q.radius <= 0 || p.y > q.p.y + q.height || p.y < q.p.y - 6)
                return;
            auto v = flat(p - q.p);
            float d = v.length();
            if (d < q.radius + .48f)
                p += (d < .001f ? dir(0) : v.unit()) * (q.radius + .48f - d);
        };
        for (const auto &q : ruins) {
            if (abs(p.x - q.p.x) > 50 || abs(p.z - q.p.z) > 50)
                continue;
            if (string_view(q.key) == "gGate") {
                p = q.p + gateSlide(p - q.p);
                continue;
            }
            if (string_view(q.key) == "windArc" || string_view(q.key) == "windRuin") {
                bool arch = string_view(q.key) == "windArc";
                auto rot = Y(q.yaw);
                for (int j = 0; j < (arch ? 2 : 4); ++j) {
                    Prop stone = q;
                    stone.p += point({(arch ? 18.f * j - 9 : 4.f * j) * q.size, 0, 0}, rot);
                    stone.radius = q.size * 2.08f;
                    stone.height = (arch ? 14.f : 9.f) * q.size;
                    push(stone);
                }
            } else
                push(q);
        }
        trees(p, 1, push);
        return p;
    }
#include "RedmoonLand.inl"
    // Each tile is a 16x16 mesh. Adjacent coarse edges split at fine vertices, avoiding skirts.
    void tessellate(Meshes &m, V p) const {
        int cx = int(floor(p.x / 48)), cz = int(floor(p.z / 48));
        if (!m.land.empty() && m.landX == cx && m.landZ == cz)
            return;
        m.landX = cx;
        m.landZ = cz;
        ++m.landVersion;
        auto &out = m.land;
        out.clear();
        struct Tile {
            int x, z, s;
        };
        vector<Tile> tiles;
        array<unsigned char, 256 * 128> lod{};
        auto walk = [&](auto &&self, int x, int z, int s) -> void {
            float dx = max(0.f, abs(float(cx * 48 + 24 + edge - (x + 8 * s) * 4)) - 32 * s);
            float dz = max(0.f, abs(float(cz * 48 + 24 + edge - (z + 8 * s) * 4)) - 32 * s);
            if (s > 1 && dx * dx + dz * dz < sq(64 * s * 1.24f)) {
                for (int a : {0, 1})
                    for (int b : {0, 1})
                        self(self, x + a * 8 * s, z + b * 8 * s, s / 2);
            } else {
                tiles.push_back({x, z, s});
                for (int j = z / 16; j < z / 16 + s; j++)
                    fill_n(lod.begin() + 256 * j + x / 16, s, (unsigned char)s);
            }
        };
        walk(walk, 0, 0, 128);
        walk(walk, 2048, 0, 128);
        sort(tiles.begin(), tiles.end(), [](Tile a, Tile b) { return a.s < b.s; });
        out.reserve(tiles.size() * 1900);
        auto pointAt = [&](int x, int z) {
            // sceneVS recovers the path weight before normalizing. No new vertex stream is needed.
            V n=normal(x,z)*(1.f+at(x,z).path/255.f);
            return Vertex({float(x * 4 - edge), h(x, z), float(z * 4 - edge)}, n, colorAt(x, z),100);
        };
        auto tri = [&](Vertex a, Vertex b, Vertex c) {
            if (max({a.p.y, b.p.y, c.p.y}) > -.1f) {
                out.push_back(a);
                out.push_back(b);
                out.push_back(c);
            }
            if (min({a.p.y, b.p.y, c.p.y}) < .1f)
                for (auto v : {a, b, c})
                    out.emplace_back(V{v.p.x, 0, v.p.z}, V{0, 1, 0}, V{sat(.5f - v.p.y / 90), 0, 0}, 101);
        };
        // Continue the sea beyond the playable rectangle so the horizon stays continuous from altitude.
        for (int k = 0; k < 4; k++) {
            auto ocean = [&](float x, float z) {
                V p = k == 0 ? V{x, 0, z} : k == 1 ? V{-z, 0, x} : k == 2 ? V{-x, 0, -z} : V{z, 0, -x};
                p.x = p.x * 2 + edge;
                return Vertex(p, {0, 1, 0}, {1, 0, 0}, 101);
            };
            Vertex a = ocean(-4096, 4096), b = ocean(4096, 4096), c = ocean(15000, 15000),
                   d = ocean(-15000, 15000);
            for (auto v : {a, b, c, a, c, d})
                out.push_back(v);
        }
        for (auto [x, z, s] : tiles) {
            Vertex vs[17][17];
            for (int a = 0; a <= 16; ++a)
                for (int b = 0; b <= 16; ++b)
                    vs[a][b] = pointAt(x + a * s, z + b * s);
            auto finer = [&](int i, int j) {
                return i >= 0 && j >= 0 && i < columns - 1 && j < grid - 1 && lod[j / 16 * 256 + i / 16] < s;
            };
            for (int i = 0; i < 16; ++i)
                for (int j = 0; j < 16; ++j) {
                    int a = x + s * i, b = z + s * j;
                    Vertex A = vs[i][j], B = vs[i][j + 1], C = vs[i + 1][j + 1], D = vs[i + 1][j];
                    bool l = !i && finer(a - 1, b), u = j == 15 && finer(a, b + s),
                         r = i == 15 && finer(a + s, b), d = !j && finer(a, b - 1);
                    if (!l && !u && !r && !d) {
                        tri(A, B, C);
                        tri(A, C, D);
                        continue;
                    }
                    Vertex mid = pointAt(a + s / 2, b + s / 2);
                    auto pairEdge = [&](Vertex v, Vertex w, bool split, int px, int pz) {
                        if (split) {
                            Vertex q = pointAt(px, pz);
                            tri(v, q, mid);
                            tri(q, w, mid);
                        } else
                            tri(v, w, mid);
                    };
                    pairEdge(A, B, l, a, b + s / 2);
                    pairEdge(B, C, u, a + s / 2, b + s);
                    pairEdge(C, D, r, a + s, b + s / 2);
                    pairEdge(D, A, d, a + s / 2, b);
                }
        }
    }
};
struct Record {
    array<bool, count> found{};
    array<int, 2> bestMs{};
    array<int, 3> vanguard{};
    int fleetMs = 0, fleetCargo = 0;
    int heldForts() const { return int(vanguard[0] > 0) + int(vanguard[1] > 0) + int(vanguard[2] > 0); }
    int nextFort() const {
        for (int i = 0; i < 3; i++)
            if (!vanguard[i])
                return i;
        return 0;
    }
    int home = 0;
    V where{}, pin{};
    float yaw = 0;
    bool marked = false, fresh = true, blocked = false, failed = false;
    fs::path path;
    fs::file_time_type stamp = fs::file_time_type::min();
    int total(int type = -1, int plate = -1) const {
        int first = plate < 0 ? 0 : plate * plateSites, end = plate < 0 ? count : first + plateSites;
        int n = 0;
        for (int i = first; i < end; ++i)
            if (found[i] && (type < 0 || type == siteType(i)))
                ++n;
        return n;
    }
    void load(fs::path file, const Land &land) {
        *this = {};
        path = file;
        found[0] = true;
        where = land.sites[0].p + V{0, 0, 23};
        try {
            if (file.empty() || !fs::exists(file))
                return;
            stamp = fs::last_write_time(file);
            check(fs::file_size(file) < 8192, "Expedition file size");
            auto j = json::parse(ifstream(file));
            bool legacy = j.at("version") == 1;
            check((legacy || j.at("version") == 2) && j.at("seen").is_string(), "Expedition version");
            string mask = j.at("seen");
            int place = j.at("home").get<int>();
            check(mask.size() == (legacy ? plateSites : count) && mask[0] == '1' &&
                      mask.find_first_not_of("01") == string::npos && place >= 0 &&
                      place < int(mask.size()) && mask[place] == '1' && land.sites[place].type < 2,
                  "Expedition home");
            auto read = [&](string key) {
                const auto &a = j.at(key);
                float x = a.at(0), z = a.at(1);
                check(x >= -edge && x <= (legacy ? edge : span + edge) && abs(z) <= edge,
                      "Expedition coordinates");
                return land.ground(x, z);
            };
            auto spot = read("position"), goal = read("pin");
            bool have = j.at("marked").get<bool>();
            float turn = j.at("yaw");
            check(abs(turn) < 7, "Expedition angle");
            auto records = j.value("heart", array<int, 2>{});
            check(records[0] >= 0 && records[0] <= 100000 && records[1] >= 0 && records[1] <= 88000 &&
                      (!records[1] || records[0]),
                  "Heart records");
            auto island = j.value("vanguard", array<int, 3>{});
            for (int i = 0; i < 3; i++)
                check(island[i] >= 0 && island[i] <= int(1000 * deadlines[i]), "Vanguard time");
            auto escort = j.value("escort", array<int, 2>{});
            check(escort[0] >= 0 && escort[0] <= 1800000 && escort[1] >= 0 && escort[1] <= 100 &&
                      bool(escort[0]) == bool(escort[1]),
                  "Escort records");
            fleetMs = escort[0];
            fleetCargo = escort[1];
            vanguard = island;
            bestMs = records;
            where = spot;
            pin = goal;
            marked = have;
            home = place;
            yaw = turn;
            fresh = false;
            for (int i = 0; i < count; i++)
                found[i] = i < int(mask.size()) && mask[i] == '1';
        } catch (const exception &) {
            blocked = true;
        }
    }
    void save() {
        if (blocked || path.empty())
            return;
        failed = true;
        try {
            bool exists = fs::exists(path);
            if ((exists ? fs::last_write_time(path) : fs::file_time_type::min()) != stamp) {
                blocked = true;
                return;
            }
            string mask;
            for (bool bit : found)
                mask += bit ? '1' : '0';
            auto tmp = path;
            tmp += L"." + to_wstring(GetCurrentProcessId()) + L".tmp";
            ofstream out(tmp, ios::binary);
            out << json{
                {"version", 2},
                {"seen", mask},
                {"heart", bestMs},
                {"escort", {fleetMs, fleetCargo}},
                {"vanguard", vanguard},
                {"home", home},
                {"position", {where.x, where.z}},
                {"pin", {pin.x, pin.z}},
                {"marked", marked},
                {"yaw",
                 yaw}}.dump(2);
            out.close();
            if (out.good() &&
                MoveFileExW(tmp.c_str(), path.c_str(),
                            MOVEFILE_WRITE_THROUGH | (exists ? MOVEFILE_REPLACE_EXISTING : 0))) {
                stamp = fs::last_write_time(path);
                failed = false;
            } else {
                error_code ec;
                fs::remove(tmp, ec);
            }
        } catch (const exception &) {
        }
    }
};
struct Input {
    float turn = 0, tilt = 0, zoom = 0, up = 0, side = 0;
    bool run = false, ride = false, jump = false, wing = false, rise = false, dive = false, interact = false,
         dash = false, hit = false, skill = false, heal = false, salvage = false;
};
#include "SkyClock.inl"
struct Range {
    SkyClock sky;
    bool active = false, map = false, pause = false, help = false, hidden = false, autorun = false;
    int region = 0, nearSite = -1, enemy = -1, selected = -1;
    float boost = 0, boostCd = 0, autosave = 0, notice = 0, regionTime = 0, hitTime = 0, step = 0;
    int lane = 0, approach = 0;
    float mapZoom = 1;
    V mapCenter{}, aim{};
    string info;
    Heart heart;
    Siege siege;
    Fleet fleet;
    bool inCombat() const { return heart.active || siege.active || fleet.active; }
    void focusFort(int i) {
        mapZoom = 2.75f;
        mapCenter = altar;
        selected = fortCode(i);
    }
    void cycleFort() {
        int i = fortIndex(selected);
        focusFort(i < 0 ? log.nextFort() : (i + 1) % 3);
    }
    Record log;
    void focusHeart() {
        mapZoom = 4;
        mapCenter = altar;
        selected = focusBoss;
    }
    void showPlate(int index) {
        mapCenter = {float(index * span), 0, 0};
        mapZoom = 1;
        selected = -1;
    }
    void showWorld() {
        mapCenter = {float(edge), 0, 0};
        mapZoom = .5f;
        selected = -1;
    }
    void say(string msg, float seconds = 2.64f) {
        notice = seconds;
        info = move(msg);
    }
};
} // namespace upland
