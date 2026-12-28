#pragma once
#include "Common.h"

namespace aerie {
constexpr V dock{76, 5.5f, 6};
constexpr V arrival{69, 5.5f, 14};
constexpr int duration = 36;
inline float radius(float x, float z) {
    return sqrt(sq(x - dock.x) + sq(z - dock.z));
}
inline float roadEdge(float x, float z) {
    return max(abs(x - 68) - 2.24f, abs(z - 22) - 10.65f);
}
inline bool reserve(float x, float z) {
    return x > 53 && (radius(x, z) < 17.7f || roadEdge(x, z) < 2.17f || (x < 69 && z > -11 && z < 13));
}
inline float elevation(float x, float z, float base) {
    if (x < 54 || z > 33 || z < -15)
        return base;
    float pad = smooth((20.f - radius(x, z)) / 6);
    float ramp = smooth((32 - z) / 15) * smooth((6 - abs(x - 68)) / 3.35f) * smooth((z - 6) / 7);
    return lerp(base, dock.y, max(pad, ramp));
}
struct Flight {
    V p;
    float yaw, pitch, roll, speed;
    Mat matrix() const { return Z(roll) * X(pitch) * Y(yaw) * T(p); }
};
// A tangent circular track with constant acceleration and a level boarding interval.
inline Flight at(float time) {
    float t = fmodf(time, float(duration));
    float u = clamp(t - 4, 0.f, 28.f);
    float s = u < 5 ? u * u * .1f : u > 23 ? 23 - .1f * sq(28 - u) : u - 2.5f;
    float a = tau * s / 23;
    float speed = min(1.f, min(u, 28 - u) / 5);
    float rise = smooth((t - 1.65f) / 6.8f);
    float fall = smooth((t - 27.55f) / 6.8f);
    float climb = rise - fall, bob = t * tau / 3;
    float h = 9.88f + 13.6f * climb + .123f * sin(bob) + 2.5f * sq(sin(a));
    return {{39 + 37 * cos(a), h, 6 + 37 * sin(a)},
            -a,
            .014f * sin(bob) - .075f * sin(pi * rise) + .075f * sin(pi * fall),
            .121f * speed * speed + .012f * sin(bob)};
}
template <class World> void place(World &w) {
    auto loc = [](float x, float z) { return V{x, dock.y, z}; };
    auto prop = [&](const char *name, V p, float x, float z, float height, float angle = 0.f) {
        w.put(name, p, {1, 1, 1}, angle);
        w.solid(p, x, z, height);
    };
    w.put("aeroApron", dock);
    prop("aeroTower", loc(85.92f, 14.78f), 2.84f, 2.84f, 19.5f);
    prop("aeroHoist", loc(85, -2.1f), 1.16f, 1.16f, 10.22f);
    prop("aeroCargo", loc(66.58f, 1.8f), 1.47f, .79f, 2.71f);
    prop("aeroCargo", loc(83.3f, 11.4f), 1.47f, .79f, 2.71f);
    prop("aeroCargo", loc(81.43f, -4.8f), 1.47f, .79f, 2.71f);
    for (int k = 0; k < 16; k++) {
        if (k == 13 || k == 14 || k == 15 || k == 4 || k == 6 || k == 8 || k == 10 || k == 12)
            continue;
        float a = tau * k / 16;
        V p = dock + dir(a) * 10.33f;
        prop("aeroBeacon", p, .37f, .37f, 3.23f);
        w.lamps.push_back(p + V{0, 2.26f, 0});
    }
}
inline void draw(Meshes &m, const Scene &scene, float t, const Flight *control = nullptr, float rotor = 0) {
    Flight f = control ? *control : at(t);
    auto model = f.matrix();
    if (dot(f.p - scene.pos(), scene.forward()) < -19 || dist(f.p, scene.pos()) > 167)
        return;
    m.draw("aeroCell", model);
    m.draw("aeroCabin", model);
    // The cosine modulation slows the blades as the mooring approaches.
    float phase = std::remainder(t, 36.f) * tau / 36;
    float spin = control ? rotor : phase * 87 - 48 * sin(phase);
    for (float side : {-1, 1}) {
        m.draw("aeroProp", Z(spin * side) * T({side * 3.36f, .62f, -4.46f}) * model);
        V lens = point({side * 3.36f, .62f, -2.24f}, model);
        m.draw("fxmist", S(1.67f) * T(lens), rgb(0x3ceafa), .316f);
        V emblem = point({side * 4.62f, 7.38f, 0}, model);
        m.draw("fxmist", S(1.6f) * T(emblem), rgb(0x66faff), .34f);
    }
    if (dist(scene.pos(), f.p) < 72)
        for (int i = 0; i < 28; i++) {
            float v = fmodf(t * 2.f + i / 28.f, 1.f);
            V p = point({.18f * sin(13 * i + 5 * v), 3.42f + v * .65f, -3.02f - v * 1.8f}, model);
            m.draw("fxmist", S(.31f + .71f * v) * T(p), rgb(0xffce92), .087f * sq(1 - v));
        }
    V bow = point({0, 7.38f, 11.61f}, model);
    m.draw("fxmist", S(2.78f) * T(bow), rgb(0x51edff), .23f + .13f * sin(phase * 26));
}
} // namespace aerie
