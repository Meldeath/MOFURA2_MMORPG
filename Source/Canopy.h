#pragma once
#include "Palace.h"

namespace canopy {
constexpr float span = 13.5f;
constexpr array<float, 3> gates{.297f, .50f, .694f};
constexpr array<float, 3> lanes{-3.3f, 3.3f, -3.3f};
constexpr array<V, 3> flowers{{{-6.1f, 0, 90}, {5.4f, 0, 93.4f}, {-4.5f, 0, 97}}};
constexpr V root{0, 0, 106}, altar{0, 0, 98.5f}, landing{0, 0, 86};
inline V path(float u) {
    float z = smooth(u);
    return {6.4f * sin(tau * z), 10.9f * sq(sin(pi * u)) + 1.78f * sin(tau * z), landing.z * z};
}
inline float gust(float z) {
    return smooth(z / 18) * smooth((86 - z) / 17);
}
inline bool onIsland(V v) {
    return v.z <= 101 && dist(v, {0, 0, 95}) <= 10.53f;
}
struct Trail {
    bool active = false;
    float launch = -1, blossom = -1;
    array<float, 3> found{-1, -1, -1};
    float lane = 0, drift = 0, yaw = 0, tilt = .19f, step = 0, panorama = 0;
    V foot = landing;
    bool done() const { return blossom >= 0; }
    int count() const { return int(found[0] >= 0) + int(found[1] >= 0) + int(found[2] >= 0); }
    bool landed(float t) const { return launch >= 0 && t >= launch + span; }
    bool ready() const { return !done() && count() == 3 && dist(foot, altar) <= 2.15f; }
    float phase(float t) const { return launch < 0 ? 0 : sat((t - launch) / span); }
    float age(float t) const { return done() ? t - blossom : -1; }
    int upcoming(float t) const {
        for (int j = 0; j < 3; j++)
            if (phase(t) < gates[j])
                return j;
        return 3;
    }
    int goal() const {
        int k = 3;
        for (int j = 0; j < 3; j++)
            if (found[j] < 0 && (k == 3 || dist(foot, flowers[j]) < dist(foot, flowers[k])))
                k = j;
        return k;
    }
    V destination() const {
        int k = goal();
        return k == 3 ? altar : flowers[k];
    }
    void update(float t, float dt, palace::Input in) {
        if (launch < 0 && (in.use || in.guide))
            launch = t;
        if (launch < 0)
            return;
        int n = max(1, int(ceil(dt * 120)));
        float h = dt / n;
        for (int i = 0; i < n; i++) {
            float start = t + i * h, end = t + (i + 1) * h;
            if (!landed(start)) {
                int k = upcoming(start);
                float steering = in.side;
                if (in.guide) {
                    float aim = k < 3 ? lanes[k] : 0;
                    if (k > 0 && phase(start) < gates[k - 1] + .015f)
                        aim = lanes[k - 1];
                    steering = clamp((aim - lane) * .56f, -1.f, 1.f);
                }
                drift = lerp(drift, steering * 5.57f, 1 - exp(-h * 7.1f));
                lane = clamp(lane + drift * h, -4.8f, 4.8f);
                // Sweep the gate plane even when the render frame straddles the pickup.
                if (k < 3 && phase(end) >= gates[k] && abs(lane - lanes[k]) < 1.63f)
                    found[k] = launch + span * gates[k];
                continue;
            }
            V move{};
            if (in.guide) {
                V delta = destination() - foot;
                if (!done())
                    move = delta.unit() * min(3.52f, delta.length() * 4.3f);
                if (ready() && delta.length() < .31f)
                    blossom = end;
                V aim = count() == 3 ? root + V{0, 5.04f, 0} : destination() + V{0, 1.5f, 0};
                V v = aim - foot - V{0, 1.68f, 0};
                yaw = remainderf(
                    yaw + clamp(remainderf(heading(v) - yaw, tau) * (1 - exp(-4 * h)), -2 * h, 2 * h), tau);
                tilt = lerp(tilt, asinf(clamp(v.unit().y, -.8f, .85f)), 1 - exp(-3.8f * h));
            } else {
                yaw = remainderf(yaw + in.yaw / n, tau);
                tilt = clamp(tilt + in.tilt / n, -1.22f, 1.33f);
                move = (dir(yaw) * in.forward + dir(yaw + pi / 2) * in.side).unit() * (in.run ? 6.1f : 3.51f);
                if (i == 0 && in.use && ready())
                    blossom = end;
            }
            V old = foot;
            V next = foot + move * h;
            if (onIsland({next.x, 0, foot.z}))
                foot.x = next.x;
            if (onIsland({foot.x, 0, next.z}))
                foot.z = next.z;
            step += dist(old, foot) / 1.3f;
            for (int j = 0; j < 3; j++)
                if (found[j] < 0 && dist(foot, flowers[j]) <= 1.47f)
                    found[j] = end;
            panorama = sat(panorama + (done() && in.guide ? h * .183f : -h * .64f));
        }
    }
    cinema::Pose camera(float t) const {
        if (!landed(t)) {
            float u = phase(t);
            V p = path(u);
            float speed = gust(p.z);
            p.x += lane * speed;
            float a = 6.4f * tau * cos(tau * smooth(u)) / landing.z;
            float rise = (path(sat(u + .036f)).y - path(sat(u - .012f)).y) / 5.2f;
            float angle = lerp(.19f, atan(rise) * .74f, speed);
            return {p + V{0, 1.68f, 0}, atan(a) * speed * .87f, angle, 68 + 10 * speed, .43f};
        }
        float ageNow = max(0.f, age(t));
        float f = smooth(panorama), sweep = .654f * sin((ageNow - 6) * .206f);
        V eye = foot + V{0, 1.68f + .011f * sin(step * tau), 0};
        V rail = root - dir(sweep) * (30.52f + 1.87f * cos(ageNow * .503f));
        rail.y = 5.1f + 7.33f * smooth((ageNow - 4) / 9);
        V p = mix(eye, rail, f);
        V look = root + V{0, lerp(5.04f, 9.42f, f), 0} - p;
        float lockOn = smooth(panorama * 2.4f);
        float a = remainderf(yaw + remainderf(heading(look) - yaw, tau) * lockOn, tau);
        return {p, a, lerp(tilt, asinf(look.unit().y), lockOn), 68 - 14 * f, .43f};
    }
    bool safe(const cinema::Pose &c, float t) const {
        auto q = camera(t);
        return (q.p - c.p).length() < .004f && abs(q.yaw - c.yaw) < .001f && abs(q.tilt - c.tilt) < .001f &&
               abs(q.lens - c.lens) < .001f && q.sun == c.sun && c.p.y > 1.6f && c.p.y < 15 &&
               c.sky.length() == 0 && !c.snow && !c.garden && !c.fireworks;
    }
    json pack() const {
        return json::array({launch, blossom, found, lane, drift, foot.x, foot.z, yaw, tilt, step, panorama});
    }
    static Trail unpack(const json &r, float t) {
        check(r.is_array() && r.size() == 11 && r[2].is_array() && r[2].size() == 3, "Canopy record");
        auto val = [](const json &v, float lo, float hi) {
            check(v.is_number(), "Canopy value");
            float f = v.get<float>();
            check(f >= lo && f <= hi, "Canopy bounds");
            return f;
        };
        auto event = [&](const json &v) {
            float f = val(v, -1, t + .001f);
            check(f == -1 || f >= 0, "Canopy time");
            return f;
        };
        Trail a;
        a.active = true;
        a.launch = event(r[0]);
        a.blossom = event(r[1]);
        for (int i = 0; i < 3; i++) {
            float hit = a.found[i] = event(r[2][i]);
            check(hit < 0 || (a.launch >= 0 &&
                              (abs(hit - a.launch - gates[i] * span) < .005f || hit >= a.launch + span)),
                  "Feather time");
        }
        a.lane = val(r[3], -4.8f, 4.8f);
        a.drift = val(r[4], -5.58f, 5.58f);
        a.foot = {val(r[5], -11, 11), 0, val(r[6], 84, 101)};
        a.yaw = val(r[7], -pi, pi);
        a.tilt = val(r[8], -1.23f, 1.34f);
        a.step = val(r[9], 0, t * 5 + .2f);
        a.panorama = val(r[10], 0, 1);
        check(onIsland(a.foot) && (a.landed(t) || dist(a.foot, landing) < .01f) &&
                  (a.done() ? a.count() == 3 && a.blossom >= a.launch + span &&
                                  a.blossom >= *max_element(a.found.begin(), a.found.end())
                            : a.panorama == 0),
              "Canopy sequence");
        return a;
    }
    bool follows(const Trail &a, float prior, float t) const {
        auto valid = [&](float before, float after) {
            return before < 0 ? after == -1 || after >= prior - .003f : before == after;
        };
        for (int j = 0; j < 3; j++)
            if (!valid(a.found[j], found[j]))
                return false;
        return valid(a.launch, launch) && valid(a.blossom, blossom) &&
               dist(foot, a.foot) < 6.21f * (t - prior) + .02f &&
               abs(lane - a.lane) < 5.61f * (t - prior) + .02f;
    }
    static Trail sampled(const Trail &a, const Trail &b, float u, float t) {
        Trail r = b;
        if (r.launch > t)
            return a;
        for (auto &f : r.found)
            if (f > t)
                f = -1;
        if (r.blossom > t)
            r.blossom = -1;
        r.lane = lerp(a.lane, b.lane, u);
        r.drift = lerp(a.drift, b.drift, u);
        r.foot = r.landed(t) ? mix(a.foot, b.foot, u) : landing;
        if (!onIsland(r.foot))
            r.foot = a.foot;
        r.yaw = remainderf(a.yaw + remainderf(b.yaw - a.yaw, tau) * u, tau);
        r.tilt = lerp(a.tilt, b.tilt, u);
        r.step = lerp(a.step, b.step, u);
        r.panorama = r.done() ? lerp(a.panorama, b.panorama, u) : 0;
        return r;
    }
};
template <class Emit> void cues(const Trail &a, const Trail &b, float prior, float t, Emit emit) {
    if (a.launch < 0 && b.launch >= 0)
        emit("glide", .69f, .81f);
    if (a.count() != b.count())
        emit("align", .47f, 1.08f);
    if (!a.landed(prior) && b.landed(t))
        emit("swallows", .47f, 1.01f);
    if (floor(a.step) != floor(b.step))
        emit("step", .135f, .89f + .04f * cos(b.step * 3));
    if (!a.done() && b.done())
        emit("unfold", .73f, .76f);
    if (b.done() && prior < b.blossom + 2.81f && t >= b.blossom + 2.81f)
        emit("windchime", .51f, .91f);
    if (b.done() && prior < b.blossom + 5.31f && t >= b.blossom + 5.31f)
        emit("resonance", .54f, .87f);
}

inline void draw(const Trail &a, float t, Meshes &m, Scene &scene) {
    float age = a.age(t), flourish = smooth(age / 6), night = smooth((age - .65f) / 6.7f);
    V eye = scene.pos();
    scene.dawn = {2, .96f - .88f * night, flourish, age};
    for (auto &l : scene.lights)
        l = {0, -45, 0, 0};
    auto visible = [&](V p, float r) { return dot(p - eye, scene.forward()) > -r; };
    auto mote = [&](V p, float size, V hue, float glow) {
        if (size < .001f || !visible(p, 0))
            return;
        m.draw("fxball", S(size) * T(p), hue, .94f);
        m.draw("fxmist", S(size * 6) * T(p), hue, glow);
    };
    if (visible({}, 19)) {
        m.draw("dawnIsle", S({1.17f, 1, .82f}) * T({0, -.91f, -4}));
        m.draw("skySeal", XMMatrixIdentity());
        for (float sign : {-1.f, 1.f}) {
            m.draw("dawnSpire", S(1.17f) * T({sign * 8, -.72f, -5.5f}));
            m.draw("dawnTree", S(1.1f) * T({sign * 6.7f, -.67f, -1.38f}));
            m.draw("dawnCypress", S(.91f) * T({sign * 4.7f, -.67f, -4.38f}));
            m.draw("solRail", Y(-sign * .47f) * T({sign * 3.06f, 0, -.1f}));
        }
        m.draw("dawnDome", S(1.72f) * T({0, -1, -10}));
    }
    // The centre of the wind follows the same curve used by steering and pickup tests.
    for (int j = 0; j < 3; j++) {
        V p = path(gates[j]) + V{0, 1.68f, 0};
        if (!visible(p, 12))
            continue;
        m.draw("skyArch", T(p));
        float elapsed = a.found[j] < 0 ? -1 : t - a.found[j];
        V q = p + V{lanes[j], 0, 0};
        if (elapsed < 0 && eye.z < q.z - .42f) {
            float fade = smooth((q.z - eye.z - .42f) * .71f);
            m.draw("skyFeather", S(fade) * Y(.68f * sin(t * 2)) * T(q));
            m.draw("fxring", S(1.58f * fade) * X(pi / 2) * T(q), rgb(0x3ce1ff), .67f);
            m.draw("fxmist", S(1.64f * fade) * T(q), rgb(0x22a4fb), .19f);
        }
        for (int i = 0; i < 32; i++) {
            float k = tau * i / 32 + .32f * t;
            V d{cos(k), sin(k), 0};
            mote(p + d * 6.22f, .099f, rgb(0xffd577), .31f);
            if (elapsed < 0 && eye.z < q.z - 1.4f)
                mote(q + d * 1.58f, .048f, rgb(0x38b4fb), .21f);
        }
    }
    // Pass a short halo of trailing sparks around the camera on a successful catch.
    for (int j = 0; j < 3; j++) {
        float dt = t - a.found[j];
        if (a.found[j] < 0 || a.landed(t) || dt < 0 || dt > .74f)
            continue;
        V forward = scene.forward(), right = cross({0, 1, 0}, forward).unit(), up = cross(forward, right);
        float u = dt / .74f;
        for (int i = 0; i < 32; i++) {
            float k = tau * i / 32 + u * .68f;
            V side = right * cos(k) + up * sin(k);
            V p = eye + forward * (3.89f - 2.61f * u) + side * (.78f + 2.24f * u + .17f * sin(k * 9));
            mote(p, .027f * sin(pi * u), rgb(i % 2 ? 0x94fff2 : 0xffda72), .31f);
        }
    }
    for (int j = 0; j < 432; j++) {
        float u = fmodf(j * .618034f + t * .021f, 1.f);
        V p = path(u) + V{(j % 2 ? 1.f : -1.f) * (5.36f + .51f * sin(u * 35)), .07f + .56f * cos(u * 23), 0};
        float fade = smooth((p - eye).length() * .33f) * sin(u * pi);
        mote(p, .074f * fade, rgb(j % 3 ? 0xffe47a : 0x62faff), .22f);
    }
    for (int j = 0; j < 23; j++) {
        float k = j * 2.39996f;
        V p = dir(k) * (71 + 17 * cos(7.13f * j)) +
              V{0, 1.52f + 11 * sin(4.173f * j) + .36f * sin(t * .57f + j), 58};
        if (abs(p.x) < 25 || !visible(p, 21))
            continue;
        float size = .74f + .41f * cos(k * 3.61f);
        dawn::garden(m, p, size, j);
        m.draw("dawnFalls", S({2.49f * size, 41 + p.y, 17}) * Y(p.x > 0 ? 1.57f : -1.57f) *
                                T(p + V{(p.x > 0 ? -1.f : 1.f) * 10.23f * size, 0, 0}));
    }
    for (float sign : {-1.f, 1.f}) {
        for (int j = 0; j < 4; j++) {
            V p{sign * (22.6f + (j == 3 ? 17 : 0) + 4.32f * sin(3.7f * j + sign * 2)),
                3.05f + 6.17f * cos(j * 2.78f + sign), 17 + 22.f * j};
            if (!visible(p, 16))
                continue;
            m.draw("dawnIsle", S(.83f) * T(p));
            m.draw(j % 2 ? "dawnSpire" : "dawnDome", S(.88f + .21f * sign) * T(p));
            m.draw("dawnCypress", T(p + V{-5 * sign, 0, -1}));
            m.draw("dawnTree", S(1.11f) * T(p + V{-3 * sign, 0, -4.71f}));
            m.draw("dawnFalls", S({3.37f, 42 + p.y, 19}) * Y(sign * .7f) * T(p + V{-6 * sign, 0, -6}));
        }
        for (int j = 0; j < 3; j++) {
            V p{sign * (28 + 10.f * j), -5.f, 124 + 5.2f * j};
            if (visible(p, 17)) {
                m.draw("dawnIsle", S(1.38f) * T(p));
                m.draw(j == 1 ? "dawnDome" : "dawnSpire", S(1.97f - .27f * j) * T(p));
            }
        }
    }
    V island{0, 0, 98};
    m.draw("dawnIsle", S({1.67f, 1.58f, 1.69f}) * T(island + V{0, -.72f, 0}));
    m.draw("skyLawn", T(island));
    m.draw("skySeal", S(.54f) * T(altar + V{0, .036f, 0}));
    for (float s : {-1.f, 1.f}) {
        m.draw("dawnFalls", S({3.2f, 43, 16}) * Y(.62f * s) * T({s * 9.82f, -.62f, 83.7f}));
        for (int j = 0; j < 4; j++) {
            V p{s * (13.55f - .26f * j - .19f * j * (j - 1)), -.14f, 93 + 4.57f * j};
            float size = .71f + .19f * cos(j * 2.f);
            if (dist(eye, p) > 2.8f)
                m.draw("dawnCypress", S(size) * T(p));
        }
    }
    for (int j = 0; j < 98; j++) {
        float k = 2.39996f * j, radius = 14.1f * sqrt((j + .5f) / 98);
        V p = island + dir(k) * radius;
        if (!visible(p, 3) || dist(p, eye) > 39 || (abs(p.x) < 2.44f && p.z < 101))
            continue;
        m.draw("skyHerbs", S(.76f + .32f * cos(k * 3.15f)) * Y(k) * T(p));
    }
    if (a.phase(t) > .89f) {
        for (int j = 0; j < 3; j++) {
            V p = flowers[j] + V{0, 1.33f + .14f * sin(2 * t + j), 0};
            if (a.found[j] < 0) {
                m.draw("skyFeather", S(.86f * smooth((a.phase(t) - .89f) * 11)) * Y(t * 1.69f) * T(p));
                m.draw("fxmist", S(2.02f) * T(p), rgb(0x68fafa), .49f);
                m.draw("fxring", S(1.41f) * T(flat(p) + V{0, .075f, 0}), rgb(0x8bffff), .9f);
            } else {
                V q = altar + V{0, 1.34f + sin(t * 1.61f + j) * .14f, 0} + dir(j * tau / 3 + .46f * t) * 1.32f;
                float f = smooth((t - a.found[j]) / .78f);
                q = mix(p, q, f);
                q.y += sin(pi * f) * 3;
                float wing = smooth(age / 1.79f);
                V end = root + V{0, 6.1f, 0} + dir(j * tau / 3 + t * 2.2f) * 3.44f;
                q = mix(q, end, wing);
                float r = smooth((2.14f - age) / .94f) * smooth(((q - eye).length() - 1.48f) * .78f);
                if (r > .01f)
                    m.draw("skyFeather", S(.53f * r) * Z(.46f) * Y(j * tau / 3 + .46f * t) * T(q));
            }
        }
    }
    // Swirls of pollen rise from the medallion to the lowest branches.
    if (age >= 0 && age < 4.68f) {
        for (int j = 0; j < 3; j++)
            for (int i = 0; i < 98; i++) {
                float u = (age - i * .012f) / 3.42f;
                if (u <= 0 || u >= 1)
                    continue;
                float angle = tau * j / 3 + u * 6.83f;
                V p = mix(altar, root, smooth(u)) + dir(angle) * (1.52f + 2.6f * u + .17f * sin(i * 2.41f));
                p.y = .23f + 10.71f * u;
                float r = .081f * sin(u * pi) * smooth((p - eye).length() - .93f);
                mote(p, r, rgb(j == 0 ? 0x51fffa : 0xffcd56), .21f);
            }
    }
    m.draw("skyElder", T(root));
    // Keep the anchor formula in sync with the elder in Tools/Canopy.py.
    for (int j = 0; j < 37; j++) {
        float k = 2.39996f * j, f = j / 36.f;
        float d = (12.36f - 10.43f * f) * (.95f + .09f * cos(j * 2.14f));
        V p = root + dir(k) * d + V{0, 8.77f + 8.62f * f + 1.31f * sin(4.13f * j), 0};
        float leaf = smooth((age - .19f - 2.83f * f - .36f * sin(k)) / 2.7f);
        float r = (.48f + .64f * leaf) * (.98f + .21f * sin(k * 2.38f));
        m.draw("skyFloret", S(r) * Y(k) * T(p), {1, .84f + .16f * leaf, .94f});
        if (j % 3 == 1 && d > 4) {
            V q = p + V{0, -2.71f - 1.14f * cos(k), 0};
            orrery::line(m, q, p, 1.11f, rgb(0xffcc75));
            m.draw("skyLamp", S(1.34f) * Z(.12f * cos(t * 1.3f + j)) * T(q));
            m.draw("fxmist", S(2.12f) * T(q), rgb(0xff9d44), .34f);
        }
    }
    for (int j = 0; j < 98; j++) {
        float k = 2.4f * j;
        float f = fmodf(.083f * t + .5f + .49f * sin(k * 5.66f), 1.f);
        V p = root + dir(k + t * .019f) * (5.7f + 8.52f * f);
        p.y = .39f + 6.14f * f;
        mote(p, sin(pi * f) * .054f, rgb(0xffed83), .26f);
    }
    if (flourish > .001f) {
        for (int j = 0; j < 1110; j++) {
            float k = 2.39996f * j;
            float f = fmodf(.106f * t + .5f + .499f * cos(k * 7.31f), 1.f);
            V p = root + dir(k + 1.32f * f) * (4 + 15 * sq(sin(j * 1.416f)));
            p += V{1.8f * sin(f * 8 + k), 16.72f * (1 - f), -4 + 1.63f * cos(f * 13 + k)};
            float r = flourish * (.12f + .111f * sq(cos(j * 1.657f))) * sin(pi * f) *
                      smooth(((p - eye).length() - .56f) * .61f);
            if (r > .008f && visible(p, .2f))
                m.draw("skyPetal", S(r) * X(t * 3.9f + k) * Z(t * 1.12f + k) * Y(t * 1.84f + k) * T(p));
        }
        for (int j = 0; j < 83; j++) {
            float k = 2.39996f * j,
                  f = fmodf(age * .045f + .50f + .49f * sin(j * 13.784f + sin(j * 6.71f)), 1.f);
            V p = root + dir(k + .22f * f) * (13.82f + 9 * sq(sin(k * 1.93f)));
            p.y = f * 30;
            float r = (.73f + .62f * sq(cos(k * 2.41f))) * smooth((age - 2) / 4) * sin(f * pi) *
                      smooth(((p - eye).length() - 2.72f) * .42f);
            if (r < .02f || !visible(p, .52f))
                continue;
            m.draw("skyLamp", S(r) * Z(.21f * cos(t + j)) * Y(t * .59f + k) * T(p));
            m.draw("fxmist", S(r * 2.15f) * T(p), rgb(0xff813e), .31f);
        }
    }
    for (auto &[key, b] : m.batches)
        b.scenery = unsigned(b.items.size());
}
} // namespace canopy
