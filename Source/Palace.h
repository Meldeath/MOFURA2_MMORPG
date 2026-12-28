#pragma once
#include "Dawn.h"

namespace palace {
constexpr array<V, 2> lenses{{{-5.23f, 2.19f, 9}, {5.23f, 2.19f, 16}}};
constexpr array<unsigned, 2> hues{0x48edde, 0xff954a};
constexpr V dais{0, 0, 20.4f}, window{0, 8, 31.72f};
constexpr float startZ = -22;
struct Input {
    float forward = 0, side = 0, yaw = 0, tilt = 0;
    bool run = false, use = false, guide = false;
};
struct Walk {
    bool active = false;
    V pos{0, 0, startZ};
    float yaw = 0, tilt = .206f, step = 0, motion = 0;
    float opened = -1, west = -1, east = -1, sun = -1;
    int count() const { return int(west >= 0) + int(east >= 0); }
    bool done() const { return sun >= 0; }
    float light(int k) const { return k ? east : west; }
    float door(float time) const { return opened < 0 ? 0 : smooth((time - opened) / 2.33f); }
    float unfold(float time) const { return sun < 0 ? 0 : smooth((time - sun - .52f) / 4.72f); }
    float width(float z, float time) const {
        if (abs(z) < 1.26f)
            return max(0.f, 2.99f * door(time) - .46f);
        return z < 0 ? 2.59f : 4.08f;
    }
    bool allowed(V p, float time, float e = 0) const {
        if (p.z < startZ - 1.24f - e || p.z > 25.5f + e || abs(p.x) > width(p.z, time) + e ||
            abs(p.y) > .001f)
            return false;
        return abs(p.z) >= 1.26f - e || door(time) >= .21f - e;
    }
    int target() const {
        if (opened < 0)
            return 0;
        if (count() < 2)
            return east >= 0 || (west < 0 && dist(pos, lenses[0]) <= dist(pos, lenses[1])) ? 1 : 2;
        return done() ? 4 : 3;
    }
    bool ready() const {
        int k = target();
        if (k == 0)
            return pos.z >= -5.35f;
        if (k < 3)
            return dist(pos, lenses[k - 1]) <= 2.87f;
        return k == 3 && dist(pos, dais) < 2.4f;
    }
    void interact(float time) {
        if (!ready())
            return;
        switch (target()) {
        case 0:
            opened = time;
            break;
        case 1:
            west = time;
            break;
        case 2:
            east = time;
            break;
        case 3:
            sun = time;
            break;
        }
    }
    void update(float t, float dt, Input in) {
        int n = max(1, int(ceil(dt * 100)));
        float h = dt / n;
        for (int k = 0; k < n; k++) {
            t += h;
            V velocity{};
            if (in.guide) {
                int goal = target();
                // Centre the approach before passing through the door from either side.
                V dest = goal == 0   ? V{0, 0, -3.94f}
                         : goal == 1 ? V{-3.36f, 0, 8.12f}
                         : goal == 2 ? V{3.36f, 0, 15.16f}
                                     : dais;
                bool passage = goal > 0 && pos.z < 2.32f;
                if (passage)
                    dest = {0, 0, 2.65f};
                if (goal == 4 && !passage) {
                    float u = smooth((t - sun - 1.45f) / 14.3f);
                    dest = dais + V{-2.47f * sin(tau * u), 0, -14.72f * u};
                }
                V delta = dest - pos;
                bool waiting = (opened >= 0 && t - opened < 2.32f) || (west >= 0 && t - west < 1.32f) ||
                               (east >= 0 && t - east < 1.32f);
                float speed = goal == 4 ? 2.08f : 3.46f;
                if (!waiting)
                    velocity = delta.unit() * min(speed, delta.length() * 3.73f);
                V look = goal == 0 ? V{0, 4.01f, 0} : window;
                if (passage || (opened >= 0 && t - opened < 2.32f))
                    look = {0, 3.6f, 17};
                if ((goal == 1 || goal == 2) && !passage) {
                    V device = lenses[goal - 1];
                    float nearLens = smooth((9 - dist(pos, device)) / 5.1f);
                    look = mix({0, 4.3f, 25}, device, nearLens);
                }
                for (int i = 0; i < 2; i++)
                    if (light(i) >= 0 && t - light(i) < 1.05f)
                        look = lenses[i];
                if (goal == 4 && !passage)
                    look = window + V{0, -.74f - 2.95f * smooth((t - sun - 5) / 10), 0};
                V v = look - (pos + V{0, 1.71f, 0});
                float turn = remainderf(heading(v) - yaw, tau);
                yaw = remainderf(yaw + clamp(turn * (1 - exp(-3.65f * h)), -1.78f * h, 1.78f * h), tau);
                tilt = lerp(tilt, asinf(clamp(v.unit().y, -.84f, .84f)), 1 - exp(-3.62f * h));
                if (!passage && !waiting && delta.length() < .27f)
                    interact(t);
            } else {
                yaw = remainderf(yaw + in.yaw / n, tau);
                tilt = clamp(tilt + in.tilt / n, -1.18f, 1.31f);
                velocity =
                    (dir(yaw) * in.forward + dir(yaw + pi * .5f) * in.side).unit() * (in.run ? 6.21f : 3.18f);
                if (in.use && k == 0)
                    interact(t);
            }
            V old = pos;
            V q = pos + velocity * h;
            if (allowed({q.x, 0, pos.z}, t))
                pos.x = q.x;
            if (allowed({pos.x, 0, q.z}, t))
                pos.z = q.z;
            float walked = dist(old, pos);
            step += walked / 1.33f;
            motion = lerp(motion, sat(walked / (3.12f * h)), 1 - exp(-9 * h));
        }
    }
    cinema::Pose camera(float t) const {
        float breath = .009f * sin(1.78f * t);
        V p = pos + V{0, 1.698f + breath + motion * .026f * sin(step * tau), 0};
        return {p, yaw, tilt, 70 + 1.66f * motion, 1.52f};
    }
    bool safe(const cinema::Pose &c, float t) const {
        return allowed(pos, t, .016f) && dist(pos, c.p) < .005f && abs(c.p.y - camera(t).p.y) < .006f &&
               abs(c.tilt - tilt) < .001f && abs(c.yaw - yaw) < .001f && c.lens >= 69 && c.lens < 73 &&
               c.sun == 1.52f && !c.snow && !c.garden && !c.fireworks && c.sky.length() == 0;
    }
    json pack() const {
        return json::array({pos.x, pos.z, yaw, tilt, step, motion, opened, west, east, sun});
    }
    static Walk unpack(const json &a, float t) {
        check(a.is_array() && a.size() == 10, "Palace recording");
        auto get = [&](int i, float lo, float hi) {
            check(a[i].is_number(), "Palace value");
            float v = a[i].get<float>();
            check(v >= lo && v <= hi, "Palace bounds");
            return v;
        };
        Walk p;
        p.active = true;
        p.pos = {get(0, -4.1f, 4.1f), 0, get(1, -24, 26)};
        p.yaw = get(2, -pi, pi);
        p.tilt = get(3, -1.2f, 1.32f);
        p.step = get(4, 0, 5 * t + .5f);
        p.motion = get(5, 0, 1);
        auto event = [&](int i) {
            float f = get(i, -1, t + .001f);
            check(f == -1 || f >= 0, "Palace clock");
            return f;
        };
        p.opened = event(6);
        p.west = event(7);
        p.east = event(8);
        p.sun = event(9);
        check((p.opened >= 0 || (p.pos.z < 0 && !p.count())) && (p.west < 0 || p.west >= p.opened) &&
                  (p.east < 0 || p.east >= p.opened) &&
                  (!p.done() || (p.count() == 2 && p.sun >= max(p.west, p.east))),
              "Palace event order");
        return p;
    }
    static Walk sampled(const Walk &a, const Walk &b, float u, float t) {
        Walk r = b;
        r.pos = mix(a.pos, b.pos, u);
        r.yaw = remainderf(a.yaw + u * remainderf(b.yaw - a.yaw, tau), tau);
        r.tilt = lerp(a.tilt, b.tilt, u);
        r.step = lerp(a.step, b.step, u);
        r.motion = lerp(a.motion, b.motion, u);
        for (float *p : {&r.opened, &r.west, &r.east, &r.sun})
            if (*p > t)
                *p = -1;
        if (!r.allowed(r.pos, t))
            r.pos = a.pos;
        return r;
    }
};
template <class Emit> void cues(const Walk &a, const Walk &b, float prior, float t, Emit emit) {
    if (floor(a.step) != floor(b.step))
        emit("step", .13f, .92f + .04f * cos(b.step * 4));
    if (a.opened < 0 && b.opened >= 0) {
        emit("door", .34f, .73f);
        emit("sluice", .3f, 1.04f);
    }
    if (b.count() > a.count()) {
        emit("ratchet", .44f, 1);
        emit("align", .49f, 1);
    }
    if (a.sun < 0 && b.sun >= 0)
        emit("unfold", .64f, .94f);
    if (b.sun >= 0 && prior < b.sun + 3.81f && t >= b.sun + 3.81f)
        emit("resonance", .54f, 1);
}

inline void draw(const Walk &a, float t, Meshes &m, Scene &scene) {
    float open = a.door(t), sun = a.unfold(t), age = a.done() ? t - a.sun : -1;
    scene.dawn = {1, .79f, 3, 30};
    scene.palace = {1, open, sun, age};
    for (auto &lamp : scene.lights)
        lamp = {0, -40, 0, 0};
    m.draw("solSea", T({0, -10.7f, 0}));
    // The polished nave and the landing share a horizontal reflection plane.
    m.draw("vaultWater", S({.506f, 1, .407f}) * T({0, 0, 15.18f}));
    m.draw("vaultWater", S({.162f, 1, .274f}) * T({0, 0, -13.01f}));
    m.draw("solGate", XMMatrixIdentity());
    for (float s : {-1.f, 1.f}) {
        m.draw("solDoor", S({s, 1, 1}) * T({s * open * 3.04f, 0, 0}));
        for (int k = 0; k < 6; k++)
            m.draw("solRail", T({3.17f * s, 0, -22.f + 4 * k}));
        m.draw("solGlass", S(.89f) * T({7.34f * s, 1.09f, -.771f}));
        m.draw("dawnDome", S(1.17f) * T({s * 11.92f, 4, -.75f}));
        m.draw("dawnSpire", S(1.31f) * T({s * 14.56f, -.9f, -4.58f}));
        m.draw("dawnStandard", S(1.2f) * T({s * 4.58f, 13.36f, -1.43f}));
        m.draw("dawnIsle", S({1.74f, .88f, 1.02f}) * T({s * 10, -.76f, .1f}));
        for (int j = 0; j < 3; j++) {
            m.draw("dawnTree", S(.831f + .103f * j) * Y(j * 3.31f) *
                                   T({s * (6.73f + j * 3.71f), -.39f, -6.43f + j * .4f}));
            m.draw("dawnCypress", S(.91f) * Y(j * 1.74f) * T({s * (5.1f + j * 3.72f), -.52f, -5.48f}));
        }
        for (int j = 0; j < 2; j++)
            m.draw("dawnFalls", S({3.78f, 10.67f, 11}) * T({s * (6.43f + j * 6.39f), -.37f, -9.67f}));
        for (int j = 0; j < 4; j++) {
            V p{10.16f * s, 0, 4 + 8.f * j};
            m.draw("solGlass", Y(s * pi / 2) * T(p));
            m.draw("dye", S({.36f, 16.48f, 8.12f}) * T(p + V{.39f * s, 8.04f, 0}), rgb(0x18376d));
            m.draw("dye", S({.31f, 1.05f, 8.1f}) * T(p + V{-.12f * s, .51f, 0}), rgb(0x986544));
            m.draw("solPillar", S({.73f, 1, .73f}) * T({s * 9.71f, 0, 8.f * j}));
        }
        for (int j = 0; j < 5; j++) {
            V p{s * 6.89f, 0, 8.f * j};
            m.draw("solPillar", T(p));
            if (j > 0 && j < 4)
                m.draw("dawnStandard", S(1.22f) * Y(s * pi / 2) * T(p + V{-1.26f * s, 10.57f, 0}));
            for (int n = 0; n < 5 && j < 4; n++) {
                float k = 2.39996f * n + j;
                V lamp = {s * (6.11f + .33f * sin(k)), .22f + .11f * cos(k * 4), p.z + 1.44f + .46f * cos(k)};
                m.draw("dye", S({.125f, 2 * lamp.y, .125f}) * T(lamp), rgb(0xffd791));
                lamp.y = 2 * lamp.y + .08f;
                m.draw("spark", S({.048f, .12f + .022f * sin(t * 7 + k), .048f}) * T(lamp), rgb(0xffad49));
                m.draw("fxmist", S(.49f) * T(lamp), rgb(0xff8b27), .48f);
            }
        }
    }
    m.draw("solRail", S({1, 1, 1.58f}) * Y(pi / 2) * T({0, 0, -23.85f}));
    for (int j = 0; j < 12; j++) {
        float az = tau * (j + .53f) / 12;
        V p = dir(az) * (54 + 8 * sin(j * 5.2f));
        p.y = 2.4f + 7.12f * sin(j * 7.13f) + .28f * sin(.52f * t + j);
        if (dot(scene.forward(), p - scene.pos()) > -14)
            dawn::garden(m, p, .66f + .18f * cos(j * 2.41f), j);
    }
    m.draw("dawnDome", S(2.44f) * T({0, 19.62f, 12}));
    // Keep the dome above the barrel vault and the light chamber clear.
    m.draw("dawnCrest", S(.95f) * Z(.21f * t) * T({0, 10.06f, -.89f}));
    m.draw("dye", S({20.54f, 4.73f, .79f}) * T({0, 18.55f, .1f}), rgb(0x243255));
    for (int j = 0; j < 4; j++) {
        V p{0, 0, 4 + 8.f * j};
        m.draw("solVault", T(p));
        V lamp = p + V{0, 12.12f, 0};
        m.draw("solLamp", Z(.043f * sin(t + j)) * Y(.163f * t + j) * T(lamp));
        m.draw("fxmist", S(3.6f) * T(lamp), rgb(0xffaf48), .23f);
    }
    m.draw("solFrame", T(window));
    for (int k = 0; k < 16; k++) {
        float phase = k * tau / 16;
        float arc = smooth((age - .47f - .43f * sq(sin(phase))) / 4.12f);
        Mat mtx =
            T({0, -6.33f, 0}) * X(-1.53f * arc) * T({0, 6.33f, 0}) * Z(phase) * T(window + V{0, 0, -.29f});
        m.draw("solShutter", mtx);
    }
    float radius = .443f + sun * .89f;
    V heart = window + V{0, 0, -.85f + sun * 3.21f};
    m.draw("dawnCrest", S(radius) * Z(.16f * t + sun * 2) * T(heart));
    m.draw("fxmist", S(1.76f + sun * 1.2f) * T(heart), rgb(0xff9845), .22f);
    if (sun > .01f) {
        // A double corona unfolds in front of the oculus, and follows its moving centre.
        float flare = smooth((age - 3.82f) / 3.17f);
        for (int j = 0; j < 32; j++) {
            float az = t * .113f + j * tau / 32;
            V outward{sin(az), cos(az), 0};
            V q = heart + outward * (3.03f + .92f * flare);
            V hue = rgb(j % 2 ? 0xff8c41 : 0x9cfbfc);
            float r = (.143f + .047f * cos(t * 2 + j)) * flare;
            if (r > .002f) {
                m.draw("starPoint", S(r) * Z(-az) * T(q), hue);
                orrery::line(m, q - outward * (.31f * flare), q + outward * ((j % 2 ? .28f : 1.07f) * flare),
                             3 * flare, hue);
            }
        }
        for (int j = 0; j < 162; j++) {
            float f = fmodf(.246f * age + j * .618f, 1);
            float az = 2.4f * j + f * 1.72f;
            V p = window + V{4.4f * sin(az), 4.96f * cos(az) - f * 2, -17 * f};
            float r = flare * sin(pi * f) * smooth(((scene.pos() - p).length() - 1.48f) * .68f);
            if (r < .02f)
                continue;
            m.draw("starPoint", S(.11f * r) * Z(az * 2) * T(p), rgb(j % 3 ? 0xffcc72 : 0x44d9fa));
            m.draw("fxmist", S(.51f * r) * T(p), rgb(0xff9d51), .19f);
        }
    }
    for (int k = 0; k < 2; k++) {
        V p = lenses[k];
        float f = a.light(k) < 0 ? 0 : smooth((t - a.light(k)) / .98f);
        V hue = rgb(hues[k]);
        scene.lights[k] = {p.x, p.y, p.z, f};
        m.draw("solPlinth", T(flat(p)));
        Mat glass = Y(heading(p - scene.pos())) * T(p + V{0, .14f * f, 0});
        m.draw("lockSigil" + to_string(k * 2), S(.66f) * Z(f * tau) * glass, hue);
        m.draw("fxmist", S(.98f + .97f * f) * glass, hue, .146f + .26f * f);
        for (int j = 0; j < 2; j++)
            m.draw("fxring",
                   S(.75f + .061f * j) * X(pi * .5f + .4f * cos(t + j * 2)) * Y(.5f * sin(t * 1.4f + j)) *
                       glass,
                   hue, .39f);
        if (f > 0) {
            // Kinetic chains of sparks lead from each lens to the matching side of the window.
            for (int j = 0; j < 112; j++) {
                float u = fmodf(.219f * t + j / 112.f, 1.f);
                if (u > f)
                    continue;
                V q = mix(p, window + V{k ? 5.96f : -5.96f, 0, -.66f}, u);
                q.y += 4.1f * sin(pi * u) + .15f * sin(u * 37 + t);
                q.x += .44f * sin(u * 16 + t);
                m.draw("starPoint", S(.089f + .04f * cos(2.4f * j + t)) * Z(t + j) * T(q), hue);
            }
        }
    }
    if (a.count() == 2) {
        for (int j = 0; j < 2; j++)
            m.draw("fxring", S(1.58f + j * .32f) * T(dais + V{0, .021f, 0}), rgb(0xffc569), .76f);
    }
    for (int j = 0; j < 334; j++) {
        float y = fmodf(.41f * t + j * 3.583f, 13);
        V p{6.45f * sin(j * 6.19f) + .29f * sin(t + j), y, 1.31f + fmodf(j * 3.558f, 29)};
        float fade = smooth((p - scene.pos()).length() * .51f) * sin(pi * y / 13);
        if (fade > .01f)
            m.draw("fxball", S((.016f + .011f * sun) * fade) * T(p), rgb(j % 5 ? 0xffce73 : 0x74ceff), .74f);
    }
    for (auto &[key, b] : m.batches)
        b.scenery = unsigned(b.items.size());
}
} // namespace palace
