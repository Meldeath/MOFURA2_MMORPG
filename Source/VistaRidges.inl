// A single terrain grid drives visible ground, navigation, glider landings and map height.
// Do not move roads, coastlines, the protected centre of a site, or the strait.
array<unsigned, 2> ridgeCount{};
array<unsigned, 2> ridgeCells{};
array<float, 2> ridgeRise{};
void raiseRidges() {
    ifstream in("Content/Vista.ridge", ios::binary);
    array<uint32_t, 3> header{};
    constexpr int width = 65;
    constexpr int count = 5;
    check(in.read((char *)header.data(), sizeof(header)) &&
              header == array<uint32_t, 3>{0x31305256, count, width},
          "Invalid Content/Vista.ridge");
    vector<uint8_t> tile(count * width * width);
    check(bool(in.read((char *)tile.data(), tile.size())), "Incomplete cliff heights");
    ridgeCount = {};
    ridgeCells = {};
    ridgeRise = {};
    for (int east = 0; east <= 1; east++) {
        for (int j = 48; j < grid - 48; j += 88) {
            for (int i = 48; i < grid - 48; i += 88) {
                int x = i + east * (grid - 1) + int(22 * randAt(i, j, 402)) - 11;
                int z = j + int(22 * randAt(i, j, 403)) - 11;
                V origin{float(4 * x - edge), 0, float(4 * z - edge)};
                float base = h(x, z);
                if (base < 29 || base > 796 || at(x, z).path > 0 || dist(origin, flat(altar)) < 340)
                    continue;
                bool avoid = false;
                for (auto &site : sites)
                    if (dist(origin, flat(site.p)) < (site.type == 0 ? 478.f : 225.f))
                        avoid = true;
                for (auto fort : forts)
                    if (dist(origin, flat(fort)) < 355)
                        avoid = true;
                if (avoid)
                    continue;
                int index = min(4, int(5 * randAt(x, z, 404)));
                float rise = 13 + (east ? 27 : 23) * randAt(x, z, 405);
                unsigned prior = ridgeCells[east];
                for (int b = -32; b <= 32; b++)
                    for (int a = -32; a <= 32; a++) {
                        auto &cell = cells[(z + b) * columns + x + a];
                        if (cell.path || cell.y < 160)
                            continue;
                        int u = (x & 1) ? a : -a;
                        int v = (z & 1) ? b : -b;
                        if (index & 1)
                            swap(u, v);
                        auto value = tile[(index * width + v + 32) * width + u + 32];
                        if (!value)
                            continue;
                        int distance = 6;
                        for (int dz = -5; dz <= 5; ++dz)
                            for (int dx = -5; dx <= 5; ++dx)
                                if (at(x + a + dx, z + b + dz).path)
                                    distance = min(distance, max(abs(dx), abs(dz)));
                        float fade = smooth((cell.y / 16.f - 10) / 34) * smooth((distance - 1) * .2f);
                        int delta = int(roundf(value * (rise * 16 / 255) * fade));
                        if (delta > 0) {
                            cell.y = int16_t(cell.y + delta);
                            ridgeCells[east]++;
                            ridgeRise[east] = max(ridgeRise[east], delta / 16.f);
                        }
                    }
                ridgeCount[east] += prior != ridgeCells[east];
            }
        }
    }
}
