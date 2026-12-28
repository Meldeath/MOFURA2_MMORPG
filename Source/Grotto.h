#pragma once
#include "Director.h"
#include "Orrery.h"

// The passage shares a water plane with the falls. Below the mountain the
// vault, not the top of the outdoor terrain, defines the camera clearance.
namespace vault {
constexpr float entry = 53.3f, endZ = 116.8f;
constexpr array<float, 3> gates{74, 90, 105};
inline float center(float z) {
    return 31.7f + 3.2f * sin((z - 64) * .145f) * smooth((z - 64) / 8) * smooth((112 - z) / 10);
}
inline float width(float z) {
    return 6.95f + .57f * sin(z * .73f) + 5.86f * smooth((z - 102) / 13);
}
inline float pinch(float z) {
    float d = 1 - smooth((z - 62) / 4);
    for (float gate : gates)
        d = max(d, smooth((8 - abs(z - gate)) / 4));
    return d;
}
inline float limit(float z) {
    return lerp(2.63f, 1.12f, pinch(z));
}
inline float cameraWidth(float z) {
    return lerp(width(z) - 2.11f, 2.51f, pinch(z));
}
inline bool cameraClear(const cinema::Pose &q) {
    auto p = q.p;
    float radius = cameraWidth(p.z);
    return p.z >= 45 && p.z <= 118 && p.y > .42f && p.y < 4.5f && abs(p.x - center(p.z)) < radius &&
           abs(q.tilt) <= 1.45f && abs(q.yaw) <= pi && q.lens >= 24 && q.lens <= 84 && abs(q.sun) <= pi &&
           !q.snow && !q.fireworks && !q.garden && q.sky.length() == 0;
}
inline float depth(float eyeZ) {
    return smooth((eyeZ - 56) / 9);
}
inline float unlock(float age) {
    return smooth((age - .46f) / 1.19f);
}
inline void advance(auto &s, float dt, float throttle, float helm, bool boost, bool assist, bool pulse) {
    if (s.frozen)
        return;
    s.guide = assist;
    if (s.chart.complete()) {
        s.chart.age += dt;
        s.chart.win += dt;
    }
    int count = max(1, int(ceil(dt * 120)));
    float h = dt / count;
    for (int j = 0; j < count; j++) {
        s.time += h;
        if (s.caught < 3 && (pulse || assist) && gates[s.caught] - s.z <= (assist ? 8.41f : 10.5f)) {
            s.hit = s.time;
            ++s.caught;
        }
        float barrier = s.caught >= 3 ? endZ : gates[s.caught] - 3.2f;
        if (s.caught > 0 && s.caught <= 3 && s.time - s.hit < 1.6f)
            barrier = min(barrier, gates[s.caught - 1] - 3.2f);
        float desired = throttle * (throttle < 0 ? 2.81f : boost ? 6.f : 3.64f);
        if (assist) {
            desired = min(boost ? 4.77f : 2.54f, 1.85f * (endZ - s.z));
            helm = clamp((.63f * sin(s.z * .29f) - s.x) * 1.21f, -1.f, 1.f);
        }
        s.speed = lerp(s.speed, desired, 1 - exp(-h * (abs(desired) < abs(s.speed) ? 3.42f : 2.42f)));
        s.turn = lerp(s.turn, helm, 1 - exp(-h * 4.53f));
        float tangent = (center(s.z + .1f) - center(s.z - .1f)) * 5;
        s.z = clamp(s.z + h * s.speed / sqrt(1 + sq(tangent)), entry, barrier);
        if ((s.z == entry && s.speed < 0) || (s.z == barrier && s.speed > 0))
            s.speed = 0;
        float last = s.x;
        s.x = clamp(last + s.turn * h * 2.22f, -limit(s.z), limit(s.z));
        float angle = atan(tangent) + clamp((s.x - last) / h * .187f, -.42f, .42f);
        s.yaw = lerp(s.yaw, angle, 1 - exp(-5.2f * h));
        s.bank = lerp(s.bank, -.103f * s.turn, 1 - exp(-4.14f * h));
        s.wheel = remainder(s.wheel + h * s.speed * 2.66f, tau);
        if (s.caught == 3 && s.z > 114.9f) {
            ++s.caught;
            s.hit = s.time;
        }
    }
    s.trace();
}
inline cinema::Pose camera(const auto &s) {
    float z = s.z;
    float tight = pinch(z), finale = s.done() ? smooth((s.time - s.hit) / 8.61f) * smooth((z - 112) / 4.8f) : 0;
    float arrival = smooth((z - 102) / 15);
    float lens = 58 + 3 * s.power();
    V eye, target;
    V shrine{31.7f, 5.1f, 125.6f};
    if (s.view == 1) {
        eye = point({0, 1.48f, -.36f}, s.frame());
        target = {center(z + 6) + .4f * s.x, 1.91f, z + 6};
        target = mix(target, shrine, arrival);
        lens = 74;
    } else {
        float back = 5.71f + s.zoom;
        float ez = z - back;
        float room = 1 - max(tight, pinch(ez));
        float dx = clamp(s.x * .72f + (s.view == 2 ? 2.51f * room : 0), -2.89f, 2.89f);
        dx = clamp(dx, -limit(ez) * .88f, limit(ez) * .88f);
        eye = {center(ez) + dx, s.view == 2 ? 1.29f : 2.24f + .19f * s.zoom, ez};
        target = {center(z + 2) + s.x * .87f, 1.02f, z + 2};
        target = mix(target, shrine, .243f * arrival);
        if (finale > 0) {
            eye = mix(eye, s.pos() + V{5.43f, 2.67f, -5.19f}, finale);
            target = mix(target, shrine, .355f * finale);
            lens += 5 * finale;
        }
    }
    float safe = cameraWidth(eye.z) - .31f;
    eye.x = clamp(eye.x, center(eye.z) - safe, center(eye.z) + safe);
    V axis = (target - eye).unit();
    return {eye, heading(axis), asinf(axis.y), lens, lerp(1.89f, 2.18f, depth(eye.z))};
}
inline void scenery(const auto &s, Meshes &m, Scene &scene) {
    float t = s.time;
    V eye = scene.pos();
    bool inside = eye.z >= 59.5f;
    float finale = s.done() ? smooth((t - s.hit) / 4.8f) : 0;
    scene.vault = {inside ? 2.f : 1.f, s.z, finale, t - s.hit};
    if (!inside)
        return;
    m.draw("vaultWater", T({32, 0, 99}));
    m.draw("vaultRock", T({32, 0, 99}));
    // Fixed positions keep color accents and reflections stable on reverse passages.
    for (int i = 0; i < 55; i++) {
        float sign = i % 2 ? -1.f : 1.f;
        float z = 61.5f + i * 1.38f + .47f * cos(i * 7.4f);
        if (z < eye.z - 5 || z > eye.z + 47)
            continue;
        float a = i * 2.39996f;
        V p{center(z) + sign * (width(z) - .98f), -.19f, z};
        int hue = int((z - 60) / 15) % 3;
        float k = (.6f + .86f * sq(sin(a))) * lerp(1, 1.58f, smooth((z - 106) / 6));
        if (i % 3) {
            m.draw("geode" + to_string(hue), S(k) * Y(a) * T(p));
            m.draw("fxmist", S(k * 2.54f) * T(p + V{0, k * 1.27f, 0}),
                   rgb(array{0x46ffec, 0x9959ff, 0xff5685}[hue]), .21f);
        }
        m.draw("glowcaps", S(.76f + .32f * sin(a)) * Y(a) * T(p + V{-sign * .67f, .06f, .41f}));
        if (i % 4 == 0 && z < 105) {
            m.draw("geode" + to_string((hue + 1) % 3),
                   S(k * .77f) * X(pi) * Y(a) * T({p.x - sign * 1.27f, 7.88f + .87f * sin(a), p.z}));
        }
    }
    for (int j = 0; j < 3; j++) {
        float z = gates[j];
        if (z < eye.z - 3)
            continue;
        V p{center(z), 0, z};
        float age = j < s.caught - 1 ? 8 : j == s.caught - 1 ? t - s.hit : -9;
        float open = unlock(age);
        V color = rgb(array{0x5bfcea, 0xc18bff, 0xff6686}[j]);
        m.draw("tideArch", T(p));
        for (float side : {-1.f, 1.f}) {
            m.draw("tideDoor", S({side, 1, 1}) * T(p + V{side * open * 3.67f, 0, 0}), color);
            V q = p + V{3.98f * side, 1.64f, -.9f};
            m.draw("fxmist", S(2.09f) * T(q), rgb(0xffa933), .38f);
        }
        V key = p + V{0, 2.32f + 4.29f * open, -.55f};
        m.draw("lockSigil" + to_string(j),
               S(1.22f - .49f * open) * Z(open * tau + .081f * sin(1.35f * t)) * T(key), color);
        m.draw("fxmist", S(1.88f) * T(key), color, .26f);
        if (age >= 0 && age < 2.3f) {
            float u = sat(age / 2.3f);
            for (int k = 0; k < 59; k++) {
                float a = k * 2.39996f;
                V q = p + V{sin(a) * 2.96f * u, 2.32f + 2.3f * cos(a) * u, -.58f - u * (2 + sin(k * .71f))};
                m.draw("fxball", S(.063f * (1 - u)) * T(q), k % 2 ? rgb(0xffca4c) : color, .93f);
            }
            m.draw("fxring", S(.34f + age * 5.1f) * T(s.pos() + V{0, .023f, 0}), color, .66f * (1 - u));
        }
    }
    if (s.chart.visible() && eye.z > 81)
        orrery::draw(s.chart, t, m, scene);
    else if (eye.z > 81) {
        V p{31.7f, 5.11f, 125.6f};
        m.draw("astralBase", T({p.x, 0, p.z}));
        m.draw("heartStar", S(1.25f + finale * .42f) * Z(.31f * t + finale * pi) * T(p));
        m.draw("fxmist", S(3.44f) * T(p), rgb(0xffbb4b), .19f + .086f * finale);
        for (int j = 0; j < 5; j++) {
            float a = j * 2.39996f + t * (.134f + j * .031f) + finale * 1.3f;
            float r = 1.97f + j * .604f + finale * (.44f + j * .126f);
            Mat orbit = Z(a) * X(.38f + sin(a * .87f) * .85f) * Y(.69f * cos(1.6f * a)) * T(p);
            m.draw("sunDial", S(r) * orbit, rgb(array{0xffcc86, 0x53ecff, 0xeb87fc, 0x46e4ef, 0xffd397}[j]));
            V q = point({r, 0, 0}, orbit);
            m.draw("heartStar", S(.228f) * Z(t) * T(q));
            m.draw("fxmist", S(1.28f) * T(q), rgb(0xffad54), .21f);
        }
        for (int j = 0; j < 117; j++) {
            float a = j * 2.39996f;
            float f = fmodf(t * .16f + j * .618f, 1);
            V q = p + dir(a + t * .17f) * (2.63f + 6.66f * sq(sin(4 * a)));
            q.y = 14 * f;
            m.draw("fxball", S((.029f + .036f * finale) * sin(pi * f)) * T(q), rgb(j % 3 ? 0xffc778 : 0x6acbff),
                   .79f);
        }
    }
    for (int j = 0; j < 347; j++) {
        float z = 61 + fmodf(j * 7.186f, 75);
        if (z < eye.z || z > eye.z + 33)
            continue;
        float a = j * 2.39996f;
        V p{center(z) + sin(a) * 5 + .4f * cos(t + a), .26f + 7 * sq(sin(j * 6.89f)) + .23f * sin(t + a), z};
        float r = .01f + .023f * sq(sin(t * 1.42f + a));
        m.draw("fxball", S(r) * T(p), rgb(j % 3 ? 0x66ebe9 : 0xffd363), .81f);
        m.draw("fxmist", S(r * 11) * T(p), rgb(0x49dfff), .21f);
    }
    for (auto &[key, b] : m.batches)
        b.scenery = unsigned(b.items.size());
}
} // namespace vault
