#pragma once
#include "Common.h"

namespace lunar {
constexpr V center{-48.f, .86f, 55.f};
constexpr V arrival{-48.f, .86f, 42.75f};
constexpr array<V, 3> mirrors{{{-50.43f, .86f, 45.51f}, {-58.21f, .86f, 55.f}, {-37.79f, .86f, 55.f}}};
constexpr array<const char *, 3> names{"새벽", "노을", "별밤"};
constexpr array<unsigned, 3> colors{0x59faff, 0xffbc58, 0xeb81ff};
constexpr array<float, 3> tones{1.f, 1.259921f, 1.498307f};
constexpr float radius = 10.29f;

float reach(float x, float z) {
    return sqrt(sq(x - center.x) + sq(z - center.z));
}
float influence(V p) {
    return smooth((29.f - dist(p, center)) / 12.f);
}
bool reserve(float x, float z) {
    return reach(x, z) < 15.4f || (x < -32 && x > -53 && abs(z - 32) < 3.6f) ||
           (abs(x + 48) < 5.12f && z >= 32 && z < 47);
}
float elevation(float x, float z, float base) {
    if (x > -30 || x < -69 || z < 29 || z > 75)
        return base;
    float r = reach(x, z);
    float mask = max(smooth((19.5f - r) / 6.34f),
                     smooth((6.f - abs(x + 48)) / 3.76f) * smooth((z - 32) / 7) * smooth((56 - z) / 5));
    if (mask <= 0)
        return base;
    float water = smooth((8.47f - r) / 1.48f) * smooth((r - 2.83f) / 1.06f);
    // The causeway is part of the terrain and remains passable with a party.
    if (z < 55)
        water *= smooth((abs(x + 48) - 1.41f) / .93f);
    return lerp(base, .86f - 1.94f * water, mask);
}
float path(float x, float z) {
    float edge = abs(reach(x, z) - radius) - 1.37f;
    float entry = max(abs(z - 32) - 1.78f, max(-49.5f - x, x + 32.f));
    float spine = max(abs(x + 48) - 1.39f, max(32 - z, z - 55));
    return min({edge, entry, spine, reach(x, z) - 2.55f});
}
// Each two-bit digit is a quarter turn. Correct mirrors lock in place.
constexpr int finish = 27;
int target(int k) {
    return (finish >> (2 * k)) & 3;
}
int digit(int state, int k) {
    return (state >> (2 * k)) & 3;
}
bool valid(int state) {
    if (unsigned(state) > 63)
        return false;
    for (int k = 0; k < 3; k++)
        if (digit(state, k) > target(k))
            return false;
    return true;
}
bool aligned(int state, int k) {
    return digit(state, k) == target(k);
}
int count(int state) {
    return int(aligned(state, 0)) + int(aligned(state, 1)) + int(aligned(state, 2));
}
int next(int state) {
    for (int k = 0; k < 3; k++)
        if (!aligned(state, k))
            return k;
    return 3;
}
V goal(int state) {
    int k = next(state);
    return k == 3 ? center + V{0, 0, -2.12f} : mirrors[k] + V{0, 0, -1.91f};
}
} // namespace lunar
