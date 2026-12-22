#pragma once
#include "Valley.h"

// Indoor coordinates never replace the exterior save position.
enum class Hall { Outside, Inn, Observatory };
inline V entrance(Hall h) {
    return h == Hall::Inn ? land(-7.57f, 12.36f) : land(-4, 107.74f);
}
inline const char *hallName(Hall h) {
    return h == Hall::Inn ? "노을사슴 여관" : "왕립 천문대";
}
inline constexpr array<unsigned, 4> tones = {0x63daff, 0xffb74c, 0xce90ff, 0x64f1c1};
inline constexpr array<int, 5> melody = {1, 3, 4, 2, 3};
inline constexpr float pulse = .53f;
struct Halls {
    Hall id = Hall::Outside;
    V at{0, .033f, -5.26f};
    float turn = 0, stride = 0, phase = 0, step = 0;
    float returnYaw = 0, returnPitch = 0, returnZoom = 0;
    float music = -1, flash = 0, wrong = 0, wake = 0;
    int played = 0, key = 0, next = 0;
    bool playing = false, earned = false;
    bool inside() const { return id != Hall::Outside; }
    bool inn() const { return id == Hall::Inn; }
    bool listening() const { return music >= 0; }
    bool inReach() const {
        return inn() ? dist(at, {0, 0, 7.4f}) < 3.35f : dist(at, {0, 0, 1.04f}) < 2.97f && at.z < 1.5f;
    }
    static V chimePos(int i) { return {(i - 1.5f) * 1.56f, .026f, .79f + .34f * abs(i - 1.5f)}; }
    static V patron(int i) { return {(i % 2 ? 1.f : -1.f) * (i < 2 ? 2.36f : 4.7f), .02f, i < 2 ? 2.85f : .02f}; }
    bool clear(V p, float pad = .30f) const {
        if (p.y < .011f)
            return false;
        float x = abs(p.x);
        if (inn()) {
            if (x > 6.99f - pad || abs(p.z) > 9.01f - pad || p.y > 5.54f)
                return false;
            if (p.z > 7.24f - pad && x < 2.45f + pad)
                return false;
            if (x > 2.94f - pad && x < 6.32f + pad && abs(abs(p.z) - 3.48f) < 1.94f + pad && p.y < 1.74f)
                return false;
            if (x > 6.2f - pad && abs(p.z) < 1.55f + pad && p.y < 3.62f)
                return false;
            if (x > 2.92f - pad && x < 6.22f + pad && abs(p.z) > 8.43f - pad && p.y < 3.69f)
                return false;
            for (int j = 0; j < 4; j++)
                if (dist(p, patron(j)) < .31f + pad && p.y < 2.03f)
                    return false;
        } else {
            if (dist(p, {}) > 9.28f - pad || p.z < -8.83f + pad || p.y > 10.2f)
                return false;
            if (dist(p, {0, 0, 4.19f}) < 2.24f + pad && p.y < 6.68f)
                return false;
            for (int i = 0; i < 4; i++)
                if (dist(p, chimePos(i)) < .48f + pad && p.y < 2.21f)
                    return false;
        }
        return true;
    }
    void move(V d) {
        int parts = 1 + int(d.length() / .12f);
        for (int j = 0; j < parts; j++) {
            auto q = at;
            q.x += d.x / parts;
            if (clear(q))
                at = q;
            q = at;
            q.z += d.z / parts;
            if (clear(q))
                at = q;
        }
    }
    float limit(V from, V ray, float length) const {
        float d = 0;
        while (d < length) {
            float k = min(length, d + .073f);
            if (!clear(from + ray * k, .179f))
                break;
            d = k;
        }
        return d;
    }
    void camera(Scene &scene, float &boom, float clock, float yaw, float pitch, float zoom, float fov, float w,
                float h, bool photo) const {
        V focus = at + V{0, 1.31f, 0};
        float angle = clamp(pitch, -.77f, 1.31f);
        auto back = [&](float a) { return V{0, sin(a), 0} - dir(yaw) * cos(a); };
        if (playing && !photo) {
            focus = V{0, 2.27f, 2.68f};
            angle = .085f;
            scene.camera({0, 2.94f, -5.61f}, focus, focus, clock, 0, pi, 56, w, h);
            boom = 0;
        } else {
            float zoomLimit = min(zoom, photo ? 14.f : 6.7f);
            float d = limit(focus, back(angle), zoomLimit);
            if (d < 1.74f && !photo) {
                for (int j = 1; j <= 12; j++) {
                    float a = lerp(pitch, 1.47f, j / 12.f);
                    float k = limit(focus, back(a), zoomLimit);
                    if (k > d + .05f) {
                        d = k;
                        angle = a;
                    }
                    if (d > 2.65f)
                        break;
                }
            }
            boom = d;
            V eye = focus + back(angle) * max(.07f, d);
            scene.camera(eye, focus, focus, clock, inn() ? .33f : 0, pi, photo ? fov : 61, w, h);
        }
        scene.frame.w = inn() ? 1 : 2;
        scene.feet = {at.x, at.z, playing ? 0.f : 1.f, 0};
        auto lamp = [&](int j, V p, float power) { scene.lights[j] = {p.x, p.y, p.z, power}; };
        if (inn()) {
            lamp(0, {0, 1.37f, 6.83f}, 9.4f + 1.26f * sin(clock * 12) + .65f * sin(clock * 23));
            lamp(1, {0, 4.12f, 0}, 6.7f);
            for (int i = 0; i < 4; i++)
                lamp(2 + i, {i % 2 ? 4.61f : -4.61f, 1.94f, i < 2 ? -3.48f : 3.48f}, 2.92f);
            lamp(6, {0, 3.4f, -7.25f}, 5.3f);
            lamp(7, {0, 4.87f, 5.8f}, 4.57f);
        } else {
            lamp(0, {0, 3.43f, 3.5f}, 10.6f);
            for (int i = 0; i < 4; i++)
                lamp(1 + i, chimePos(i) + V{0, 1.82f, 0}, 1.5f + (key == i + 1 ? 4 * flash : 0));
            lamp(5, {0, 5, -4.7f}, 6.35f);
            lamp(6, {-6, 3.74f, .1f}, 6.5f);
            lamp(7, {6, 3.74f, .1f}, 6.5f);
        }
    }
    void shell(Meshes &m, float t, bool solved) const {
        if (inn()) {
            m.draw("tavern", T({}));
            m.draw("door0", Y(pi) * T({0, 0, -9.22f}));
            m.draw("hearth", T({0, 0, 8.74f}));
            for (int s : {-1, 1}) {
                for (int j : {-1, 1}) {
                    m.draw("supper", T({s * 4.61f, 0, j * 3.48f}));
                    m.draw("library", Y(j > 0 ? 0 : pi) * T({s * 4.61f, 0, j * 8.98f}));
                }
                m.draw("library", Y(s * pi * .5f) * T({s * 6.84f, 0, 0}));
            }
            m.draw("chandelier", Y(.09f * sin(t * .65f)) * T({0, 4.31f, 0}));
            for (int i = 0; i < 17; i++) {
                float a = i * 17.34f + t * 6.47f;
                float u = .66f + .43f * sin(a) + .173f * sin(t * 12 + i * 7.51f);
                V p = {1.21f * sin(i * 5.34f) + .049f * cos(a), .73f + .33f * u, 7.766f + .175f * cos(1.62f * i)};
                m.draw("crystal", S({.37f, .79f * u + .31f, .28f}) * Z(.29f * cos(a)) * T(p),
                       mix(rgb(0xff5c12), rgb(0xffdb59), .39f + .37f * sin(a)));
                m.draw("fxmist", S(.79f) * T(p), rgb(0xff711f), .195f);
            }
            for (int i = 0; i < 59; i++) {
                float u = fmodf(.142f * i + t * (.49f + .117f * (i % 4)), 1.f);
                V p = {1.1f * sin(i * 7.18f + .62f * u), .74f + u * 1.78f, 7.55f + .14f * cos(i + u * 3)};
                m.draw("fxball", S(.029f * (1 - u)) * T(p), rgb(0xffad34), 1 - u);
            }
        } else {
            m.draw("rotunda", T({}));
            m.draw("door1", Y(pi) * T({0, 0, -9.31f}));
            V o = {0, 3.77f, 4.19f};
            m.draw("meridian", T({0, 0, 4.19f}));
            m.draw("spark", S(.695f + .035f * sin(t * 2)) * T(o), rgb(0xffba51));
            m.draw("fxmist", S(1.63f) * T(o), rgb(0xff9338), .566f);
            for (int i = 0; i < 4; i++) {
                float r = .99f + i * .432f;
                Mat ring = Z((i % 2 ? 1 : -1) * (.37f + .26f * i)) * X(.37f * i + .2f * sin(t * .37f)) *
                           Y(.27f * t + i * .43f) * T(o);
                m.draw("orbit", S(r) * ring);
                float a = t * (.92f - .13f * i) + 1.76f * i;
                V p = point(dir(a) * r, ring);
                m.draw("sphere", S(.16f + i * .055f) * T(p), rgb(tones[i]));
                m.draw("orbit", S(.267f + i * .073f) * X(.31f) * T(p));
                V anchor = chimePos(i);
                m.draw("chime" + to_string(i), T(anchor));
                float power = (key == i + 1 ? flash : 0);
                V jewel = anchor + V{0, 1.634f + .073f * sin(t * 2 + i) + power * .258f, 0};
                m.draw("crystal", S({.425f, .668f, .425f}) * Y(t * 1.5f) * T(jewel), rgb(tones[i]));
                m.draw("fxmist", S(.68f + power) * T(jewel), rgb(tones[i]), .276f + .6f * power);
                if (power > 0)
                    m.draw("fxring", S(.42f + (1 - power) * 1.36f) * T(anchor + V{0, .134f, 0}), rgb(tones[i]),
                           power);
            }
            for (int i = 0; i < 48; i++) {
                float a = i * 2.4f;
                V at = dir(a) * (14.f + i % 6 * 2.37f) + V{0, -.327f + 3.45f * sin(11.2f * i), 0};
                m.draw("rock", S({2.59f, 3.68f + i % 4, 2.71f}) * Y(a) * T(at), rgb(0x242b55));
            }
        }
        for (int i = 0; i < 140; i++) {
            float a = sin(i * 17.5f + t * .17f), b = cos(i * 9.53f + t * .11f);
            V p = {a * 6.6f, .36f + fmodf(i * 1.785f + t * .28f, 5.34f), b * 8.1f};
            m.draw("fxball", S(.014f + .01f * sin(i + t * 2)) * T(p), rgb(inn() ? 0xffd884 : 0x95ccff), .72f);
        }
        if (!inn() && solved)
            for (int i = 0; i < 124; i++) {
                float u = fmodf(i * .1067f + t * .13f, 1.f), a = i * 5.637f + u * 6;
                V p = V{0, 1.06f + u * 7.17f, 4.19f} + dir(a) * (2.2f + u * 2.61f);
                m.draw("fxball", S(.041f) * T(p), rgb(tones[i % 4]), sin(pi * u));
            }
    }
};
