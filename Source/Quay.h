#pragma once
// The walkable deck is separate from the riverbed. The boat and shoreline still sample field().
namespace quay {
constexpr float x = 16.5f, z = 46, half = 3.75f, rim = 3.59f;
constexpr float west = x - half, east = x + half, foot = west - 2.105f;
constexpr float base = 1.60f, deck = base + .96f, floor = deck + .111f;
constexpr V center{x, floor, z};
constexpr float stairWidth = 1.62f;

inline float bank(float px, float pz, float ground) {
    if (px < 7 || px > 21 || abs(pz - z) > 7)
        return ground;
    // Flat apron in the alley, sloping into a small cove beneath the raised deck.
    float dz = abs(pz - z);
    float fill = smooth((px - 7) / 3) * smooth((15.5f - px) / 2.6f) * smooth((3.68f - dz) / 1.83f);
    ground = lerp(ground, base, fill);
    float cut = smooth((px - 13.1f) / 3.43f) * smooth((21 - px) / 1.8f) * smooth((6.96f - dz) / 3.16f);
    return lerp(ground, -1.18f, cut);
}
inline float path(float px, float pz) {
    return max(max(-px, px - west), abs(pz - z) - 1.23f);
}
inline bool reserve(float px, float pz) {
    return (abs(px - x) < half + .17f && abs(pz - z) < half + .17f) ||
           (px > 1.4f && px < west && abs(pz - z) < 1.68f);
}
inline float surface(float px, float pz) {
    float dx = abs(px - x), dz = abs(pz - z);
    if (max(dx, dz) <= half) {
        // The pavilion has a chamfered sill, inset from the rail on every side.
        float edge = max(max(dx, dz) - 2.47f, (dx + dz - 3.651f) * .7071f);
        return lerp(floor, deck, smooth((edge + .085f) / .17f));
    }
    if (px >= foot && px < west && dz <= stairWidth) {
        // The five 19.2 cm risers are smoothed over 8 cm at each nosing.
        float s = (px - foot) * 5 / (west - foot);
        return base + .192f * (min(4.f, floorf(s)) + smooth((s - floorf(s)) * 5));
    }
    return -100.f;
}
// A single-valued terrain height cannot represent the space both above and below
// an open pavilion. Rasterize only its roof at load time, at four cm intervals.
struct Roof {
    struct Cell {
        float top = 0, underside = 100;
    };
    int radius = 80, stride = 161;
    V origin{};
    static constexpr float scale = 25;
    vector<Cell> grid;
    void build(const Meshes &m, const char *key = "qHall", V basePoint = {x, deck - .027f, z},
               int extent = 80, float cut = 2.48f, float turn = 0) {
        origin = basePoint;
        radius = extent;
        stride = radius * 2 + 1;
        grid.assign(stride * stride, Cell{});
        stamp(m, key, {}, cut, turn);
        check(at(origin).top > origin.y + cut, "Missing roof");
    }
    void stamp(const Meshes &m, const char *key, V offset, float cut, float turn = 0) {
        auto &batch = m.batches.at(key);
        auto rotation = Y(turn);
        for (unsigned i = batch.start; i < batch.start + batch.count; i += 3) {
            V a = m.data[i].p, b = m.data[i + 1].p, c = m.data[i + 2].p;
            if (min({a.y, b.y, c.y}) < cut)
                continue;
            if (turn != 0) {
                a = point(a, rotation);
                b = point(b, rotation);
                c = point(c, rotation);
            }
            a = a + offset;
            b = b + offset;
            c = c + offset;
            V u = b - a, v = c - a;
            float det = u.x * v.z - u.z * v.x;
            if (abs(det) < 1e-7f)
                continue;
            int x0 = max(-radius, int(floorf(scale * min({a.x, b.x, c.x}))));
            int x1 = min(radius, int(ceilf(scale * max({a.x, b.x, c.x}))));
            int z0 = max(-radius, int(floorf(scale * min({a.z, b.z, c.z}))));
            int z1 = min(radius, int(ceilf(scale * max({a.z, b.z, c.z}))));
            for (int j = z0; j <= z1; j++)
                for (int k = x0; k <= x1; k++) {
                    float dx = k / scale - a.x, dz = j / scale - a.z;
                    float s = (dx * v.z - dz * v.x) / det, t = (dz * u.x - dx * u.z) / det;
                    if (s < -.0001f || t < -.0001f || s + t > 1.0001f)
                        continue;
                    auto &at = grid[(j + radius) * stride + k + radius];
                    float y = origin.y + a.y + s * u.y + t * v.y;
                    at.top = max(at.top, y);
                    at.underside = min(at.underside, y);
                }
        }
    }
    Cell at(V p) const {
        if (abs(p.x - origin.x) > radius / scale || abs(p.z - origin.z) > radius / scale || grid.empty())
            return {};
        int i = radius + int(roundf((p.x - origin.x) * scale)),
            j = radius + int(roundf((p.z - origin.z) * scale));
        return grid[i + j * stride];
    }
    // Select the upper surface only for approaches from above. The lantern storey
    // has vertical sides, so stepping directly up that tier must also be blocked.
    Cell contact(V from, V &to, bool riding, bool &grounded, float &vertical, float fall) const {
        Cell prev = at(from), next = at(to);
        bool above = prev.top > 0 && from.y >= prev.top - .025f;
        // A glider can cross the whole tip of the roof between ticks. Sweep along
        // its descending segment at half-cell intervals before choosing a layer.
        if (!grounded && fall < 0 && (above || (next.top > 0 && from.y > next.top))) {
            int steps = max(1, int(ceilf(dist(from, to) * scale * 2)));
            for (int i = 1; i <= steps; i++) {
                float t = float(i) / steps;
                V p = mix(from, to, t);
                auto section = at(p);
                if (section.top > 0 && section.top >= from.y + t * fall && section.top <= from.y + .13f) {
                    to = p;
                    return {section.top, 100};
                }
            }
        }
        float head = riding ? 2.46f : 1.74f;
        if (next.top > 0 && from.y < next.top - (above ? .44f : .02f) && from.y + head > next.underside) {
            to = from;
            next = prev;
        }
        if (next.top > 0 && from.y >= next.top - (above ? .44f : .02f))
            next.underside = 100;
        else
            next.top = 0;
        if (above && grounded && from.y - next.top > .46f) {
            vertical = 0;
            grounded = false;
        }
        return next;
    }
};
inline Roof roof, crossing;
inline const Roof &coverAt(V p) {
    return p.x > 32 ? crossing : roof;
}
inline bool overhead(V p, float pad) {
    const auto &surface = coverAt(p);
    float reach = surface.radius / Roof::scale + pad;
    if (abs(p.x - surface.origin.x) > reach || abs(p.z - surface.origin.z) > reach)
        return false;
    for (V d : {V{}, V{pad, 0, 0}, V{-pad, 0, 0}, V{0, 0, pad}, V{0, 0, -pad}}) {
        auto cell = surface.at(p + d);
        if (p.y + pad >= cell.underside && p.y - pad <= cell.top)
            return true;
    }
    return false;
}
} // namespace quay
