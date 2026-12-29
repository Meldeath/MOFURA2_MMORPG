// The offshore seam is shared. Both files keep local 4 m coordinates and a full border.
void loadPlate(bool east) {
    ifstream in(east ? "Content/Redmoon.land" : "Content/Highlands.land", ios::binary);
    char magic[8];
    check(bool(in.read(magic, 8)) && string_view(magic, 8) == (east ? "MOON3401" : "WIND3301"),
          "Continent version");
    for (int i = 0; i < plateSites; ++i) {
        struct {
            int16_t x, z;
            uint8_t type, region;
        } record;
        static_assert(sizeof(record) == 6 && sizeof(Cell) == 4);
        check(bool(in.read((char *)&record, 6)) && record.type == siteType(i) && record.region == i / 10 &&
                  abs(record.x) < edge && abs(record.z) < edge,
              "Continent site");
        sites[i + (east ? plateSites : 0)] = {{float(record.x + (east ? span : 0)), 0, float(record.z)},
                                              record.type,
                                              record.region + (east ? 9 : 0)};
    }
    for (int j = 0; j < grid; ++j) {
        auto dst = cells.data() + j * columns + (east ? grid - 1 : 0);
        check(bool(in.read((char *)dst, grid * sizeof(Cell))), "Continent grid");
        for (int i = 0; i < grid; ++i) {
            if (dst[i].zone >= 9)
                throw runtime_error("Invalid region");
            if (east)
                dst[i].zone += 9;
        }
        if (east)
            check(dst->y < 0, "Land across passage");
    }
    check(in.peek() == EOF, "Unexpected terrain data");
}
#include "VistaRidges.inl"
void load() {
    if (!cells.empty())
        return;
    cells.resize(grid * columns);
    loadPlate(false);
    loadPlate(true);
    raiseRidges();
    for (auto &s : sites) {
        s.p = ground(s.p.x, s.p.z);
        check(s.p.y > 0 && nearby(s.p).zone == s.region, "Invalid exploration site");
    }
    // Flatten the island once. The renderer, minimap, player and landing checks read this same grid.
    for (int j = -24; j <= 24; ++j)
        for (int i = -24; i <= 24; ++i) {
            float blend = smooth((94 - 4 * hypotf(float(i), float(j))) / 54);
            int x = int((altar.x + edge) / 4) + i, z = int((altar.z + edge) / 4) + j;
            auto &v = cells[z * columns + x];
            v.y = int16_t(roundf(lerp(v.y / 16.f, altar.y, blend) * 16));
            if (blend > .9f)
                v.path = 0;
        }
    // Raise three offshore shelves from the sea bed. Preserve the open water between them.
    for (int n = 0; n < 3; n++) {
        V base = forts[n];
        for (int j = -31; j <= 31; j++)
            for (int i = -31; i <= 31; i++) {
                float a = atan2f(float(j), float(i));
                float r = 4 * hypotf(float(i), float(j));
                float coast = 90 + 12 * sin(a * 3 + n) + 8 * cos(a * 5 - n * 2) + 4 * sin(a * 11);
                if (r >= coast)
                    continue;
                int x = int((base.x + edge) / 4) + i, z = int((base.z + edge) / 4) + j;
                auto &v = cells[z * columns + x];
                float blend = smooth((coast - r) / (coast - 38));
                v.y = int16_t(roundf(lerp(v.y / 16.f, base.y, blend) * 16));
                v.path = 0;
                v.zone = uint8_t(n == 0 ? 11 : n == 1 ? 12 : 14);
            }
    }
    paveCapital();
    buildRuins();
    capitalQuarter();
    lunarSettlements();
    for (int k = 0; k < 8; ++k) {
        V foot = altar + dir((k + .5f) * tau / 8) * 31.5f;
        float size = k % 2 ? 1.07f : 1.53f;
        ruins.push_back({foot, size, k * .6f, 2.28f * size, 20 * size, "emberPillar", {1, 1, 1}});
    }
    for (int n = 0; n < 3; ++n) {
        for (int j = 0; j < 8; ++j) {
            V q = forts[n] + dir(tau * (j + .5f) / 8) * 32;
            float s = (j == 1 || j == 6) ? 1.31f : .89f;
            ruins.push_back({q, s, pi + tau * (j + .5f) / 8, 2.45f * s, 16 * s, "fortPier", {1, 1, 1}});
        }
    }
    towns();
}
void lunarSettlements() {
    auto place = [&](const char *key, V p, float s, float yaw, float radius, float height) {
        ruins.push_back({p, s, yaw, s * radius, s * height, key, {1, 1, 1}});
    };
    place("moonCrown", ground(7264, 280), 1.15f, 1.32f, 42, 124);
    for (int i = plateSites; i < count; ++i) {
        const auto &site = sites[i];
        V p = site.p;
        if (site.type < 2)
            place("moonWatch", p, site.type ? .53f : 1.47f, pi * .54f, 4.21f, 26);
        if (site.type == 3) {
            for (int j = 0; j < 5; ++j)
                place("moonBasalt", p + dir(j * 1.256f) * 24, 2.62f, j, 1.11f, 2.4f);
        }
    }
    for (int i = plateSites; i < count; ++i) {
        auto &s = sites[i];
        if (s.type > 1)
            continue;
        bool capital = s.region == 10 && s.type == 0;
        int n = capital ? 198 : s.type == 0 ? 55 : 16;
        for (int k = 0; k < n; ++k) {
            float a = k * 2.39996f + i * .51f;
            V loc = s.p + dir(a) * (37 + (capital  ? 250.f
                                          : s.type ? 72.f
                                                   : 132.f) *
                                             sqrtf(randAt(i, k, 442)));
            loc = ground(loc.x, loc.z);
            if (i == plateSites && loc.x < s.p.x + 145 && loc.x > s.p.x - 90 && abs(loc.z - s.p.z) < 56)
                continue;
            if (loc.y < 6 || nearby(loc).path > 45 ||
                normal(int((loc.x + edge) * .25f), int((loc.z + edge) * .25f)).y < .914f)
                continue;
            bool capitalDome = capital && k % 6 == 0;
            bool mesa = (s.region == 14 || s.region == 15 || s.region == 16 || s.region == 11) && k % 3;
            float scale = mesa          ? 3.1f + randAt(i, k, 13) * 8
                          : capitalDome ? 4.34f
                                        : 1.f + randAt(i, k, 31) * (capital ? 1.7f : 1.14f);
            float radius = mesa ? 1.21f : 5.38f;
            bool clear = true;
            for (auto &other : sites)
                if (dist(other.p, loc) < (other.type == 3 ? 34 : 19) + scale * radius) {
                    clear = false;
                    break;
                }
            if (!clear)
                continue;
            for (auto &v : ruins)
                if (dist(v.p, loc) < v.radius + scale * radius + 2) {
                    clear = false;
                    break;
                }
            if (!clear)
                continue;
            const char *mesh = mesa ? (s.region >= 14 ? "moonBasalt" : "moonMesa")
                                    : (capitalDome || k % 4 == 0 ? "moonPalace" : "moonHall");
            place(mesh, loc, scale, a, radius, mesa ? 2.5f : 20);
        }
    }
    for (float sign : {-1.f, 1.f}) {
        V post = sites[plateSites].p + V{33, 0, sign * 15.2f};
        place("moonWatch", post, .44f, pi * .5f, 4.21f, 26);
    }
}