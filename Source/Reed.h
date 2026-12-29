#pragma once
namespace reed {
constexpr V portal{50.37f, -7.45f, 32.f};
constexpr float postX = 50.658f;
constexpr V crest{postX, 10.92f, 32};
constexpr float altar = 1.385f, facing = 2.41f;
constexpr V seal{43, altar, 48};
inline bool atWatch(float x, float z) {
    return x > 42.95f && x < 57.5f && z > 20.f && z < 39.25f;
}
// This bend and the rim widths match the path painted by Valley.hlsl.
inline float bend(float z) {
    float u = sat((z - 32) * .0625f);
    return 45 + 1.12f * sin(pi * u) - 2 * smooth((u - .13f) / .87f);
}
inline float path(float x, float z) {
    if (x < 38 || x > 58 || z < 22 || z > 53)
        return 100;
    float approach = max(abs(x - bend(z)) - 1.28f, max(32 - z, z - 48));
    float sealEdge = sqrt(sq(x - 43) + sq(z - 48)) - 2.92f;
    float courtyard = max(abs(x - 49.5f) - 6.45f, abs(z - 32) - 2.47f);
    return min({approach, sealEdge, courtyard});
}
inline float ground(float x, float z, float y) {
    if (x < 37.4f || x > 60 || z < 17 || z > 54)
        return y;
    // Grade the station yard, leaving the bridge, monster homes and flight path intact.
    float watch = smooth((x - 38.3f) / 2.15f) * smooth((59.4f - x) / 2.8f) * smooth((z - 17.8f) / 2.74f) *
                  smooth((41.3f - z) / 2.15f);
    y = lerp(y, 2.30f, watch);
    if (z > 35 && z < 47) {
        float track = smooth((z - 35) / 3) * smooth((47 - z) / 3) * smooth((3.f - abs(x - bend(z))) / 1.63f);
        y = lerp(y, lerp(2.3f, altar, smooth((z - 37.8f) / 7.8f)), track);
    }
    float r = sqrt(sq(x - 43) + sq(z - 48));
    // Rising stone shelf above the plunge pool, with a flat walkable core.
    return lerp(y, altar, smooth((4.97f - r) / 1.85f));
}
inline bool reserve(float x, float z) {
    if (x < 37 || x > 60 || z < 17 || z > 54)
        return false;
    return (x > 39.18f && x < 57.27f && z > 19.40f && z < 40.18f) ||
           (z > 39 && z < 46 && abs(x - bend(z)) < 2.48f) || sq(x - 43) + sq(z - 48) < sq(4.25f);
}
} // namespace reed
