#pragma once
#include "Orrery.h"

namespace dawn {
constexpr V origin{0, 0, -43};
constexpr array<V, 3> towers{{{-21, 0, -22}, {21, 0, -5}, {-18, 0, 23}}};
constexpr V palace{0, 0, 82};
constexpr float radius = 49, shoal = 6.15f, signal = 11.75f;
constexpr array<unsigned, 3> colors{0x57fff5, 0xdb94ff, 0xffb044};
struct Sea {
    bool active = false;
    array<float, 3> lit{-1, -1, -1};
    int next(V p) const {
        int closest = -1;
        float range = 1e3f;
        for (int k = 0; k < 3; k++) {
            float d = dist(towers[k], p);
            if (lit[k] < 0 && d < range) {
                range = d;
                closest = k;
            }
        }
        return closest;
    }
    int count() const {
        return int(count_if(lit.begin(), lit.end(), [](float f) { return f >= 0; }));
    }
};
inline bool clear(V p, float margin) {
    for (V centre : towers)
        if (dist(centre, p) < margin)
            return false;
    return true;
}
inline bool safe(const cinema::Pose &q) {
    return q.p.y >= 1.25f && q.p.y <= 15 && flat(q.p).length() < 58 && clear(q.p, 4.1f) &&
           abs(q.yaw) <= pi + .001f && abs(q.tilt) < 1.1f && q.lens >= 45 && q.lens <= 76 && q.sun == 1.52f &&
           !q.snow && !q.garden && !q.fireworks && q.sky.length() == 0;
}
template <class Boat> float finale(const Boat &s) {
    return s.caught == 3 ? s.time - s.hit : -1;
}
constexpr float revealStart = 1.7f, revealEnd = 16.7f;
inline bool panorama(int view, float age) {
    return view == 0 && age >= revealStart && age < revealEnd;
}
template <class Boat> bool vista(const Boat &s) {
    float age = finale(s);
    return panorama(s.view, age);
}
// Follow the tangent of any already lit shoal between the bow and the next signal.
inline V bearing(V p, V target) {
    V delta = target - p;
    V toward = delta.unit();
    for (V centre : towers) {
        if (dist(target, centre) < .1f)
            continue;
        V rel = centre - p;
        float along = dot(rel, toward);
        if (along <= 0 || along > delta.length())
            continue;
        V side = rel - toward * along;
        constexpr float buffer = shoal + 2.6f;
        if (side.length() >= buffer)
            continue;
        float tangent = asinf(min(1.f, buffer / rel.length()));
        float sign = cross(rel, toward).y >= 0 ? 1.f : -1.f;
        return dir(heading(rel) + sign * tangent);
    }
    return toward;
}
template <class Boat>
void advance(Boat &s, float dt, float drive, float helm, bool boost, bool assist, bool fire) {
    if (s.frozen)
        return;
    s.guide = assist;
    int n = max(1, int(ceil(dt * 120)));
    float h = dt / n;
    for (int step = 0; step < n; step++) {
        s.time += h;
        V p = s.pos();
        int target = s.sea.next(p);
        float thrust = drive * (drive < 0 ? 3.6f : boost ? 8.5f : 5.31f);
        float steer = helm;
        if (assist) {
            V b = target < 0 ? palace : towers[target];
            float dy = remainderf(heading(bearing(p, b)) - s.yaw, tau);
            steer = clamp(dy * 2.26f, -1.f, 1.f);
            thrust = target < 0 ? 0 : (boost ? 7.63f : 5.25f) * smooth((1.42f - abs(dy)) / 1.11f);
            if (s.caught && s.time - s.hit < 1.14f)
                thrust = steer = 0;
        }
        if (vista(s))
            thrust = steer = 0;
        s.turn = lerp(s.turn, steer, 1 - exp(-6.82f * h));
        s.speed = lerp(s.speed, thrust, 1 - exp(-(abs(thrust) < abs(s.speed) ? 3.53f : 2.13f) * h));
        s.yaw = remainderf(s.yaw + s.turn * h * 1.53f, tau);
        s.bank = lerp(s.bank, -s.turn * .087f * sat(abs(s.speed) / 4), 1 - exp(-4.57f * h));
        V q = p + dir(s.yaw) * (s.speed * h);
        if (q.length() > radius)
            q = q.unit() * radius;
        for (V b : towers)
            if (dist(q, b) < shoal)
                q = b + (q - b).unit() * shoal;
        if (dist(q, p) < .12f * abs(s.speed) * h)
            s.speed *= exp(-h * 19);
        s.x = q.x;
        s.z = q.z;
        s.wheel = remainderf(s.wheel + h * s.speed * 1.51f, tau);
        if (target >= 0 && (fire || assist) && dist(q, towers[target]) <= signal) {
            s.sea.lit[target] = s.hit = s.time;
            s.caught++;
            fire = false;
        }
    }
    s.trace();
}
template <class Boat> cinema::Pose camera(const Boat &s) {
    V p = s.pos(), bow = dir(s.yaw);
    V eye, aim;
    float lens = 62;
    if (vista(s)) {
        float t = finale(s) - revealStart;
        float u = smooth(t / (revealEnd - revealStart));
        eye = {16 - 31 * u, 1.91f + 10.46f * u, 21.15f + 7.46f * u};
        aim = palace + V{0, 6 + 15 * smooth(t / 7), 0};
        lens = 55 + 6 * u;
    } else if (s.view == 1) {
        eye = p + bow * (-.32f) + V{0, 1.39f, .0f};
        aim = p + bow * 10 + V{0, 3.4f, 0};
        lens = 72;
    } else {
        float height = s.view == 2 ? 10.55f : 2.19f;
        V offset = bow * (-6.63f - s.zoom);
        // Sweep the entire boom, shortening it before it can enter a light tower.
        float length = offset.length();
        for (V b : towers) {
            V d = b - p;
            float along = dot(d, offset.unit());
            float inside = sq(4.57f) - dot(d, d) + sq(along);
            if (along > 0 && inside > 0)
                length = min(length, along - sqrt(inside));
        }
        eye = p + offset.unit() * length + V{0, height, 0};
        aim = p + bow * 4.3f + V{0, s.view == 2 ? 1.14f : 2.77f, 0};
        lens = (s.view == 2 ? 62.f : 68.f) + s.power() * 2;
    }
    V axis = (aim - eye).unit();
    return {eye, heading(axis), asinf(axis.y), lens, 1.52f};
}
template <class Boat, class Emit> void cues(const Boat &a, const Boat &b, Emit emit) {
    if (b.caught > a.caught) {
        emit("sluice", .47f, 1.21f);
        emit("align", .56f, .97f);
    }
    auto crossing = [&](float t) { return finale(a) < t && finale(b) >= t; };
    if (crossing(revealStart))
        emit("unfold", .52f, .84f);
    if (crossing(6.8f))
        emit("resonance", .62f, 1);
    if (crossing(9.1f))
        emit("windchime", .43f, .92f);
}

inline void garden(Meshes &m, V p, float size, int type) {
    auto place = [&](string_view key, V pos, float scale, float a = 0.f) {
        m.draw(key, S(scale * size) * Y(a) * T(p + pos * size));
    };
    place("dawnIsle", {}, 1, type * 1.21f);
    place(type % 2 ? "dawnSpire" : "dawnDome", {}, type % 2 ? .91f : .86f);
    for (int j = 0; j < 6; j++) {
        float a = tau * j / 6 + .56f * type;
        place(j % 3 == 0 ? "dawnTree" : "dawnCypress", dir(a) * 6.f, .78f + .19f * sin(j * 3.96f + type), a);
    }
    if (p.y > 4) {
        for (float sign : {1.f, -1.f}) {
            float a = pi + .36f * sign;
            V top = p + dir(a) * (size * 10.09f);
            m.draw("dawnFalls", S({1.89f * size, p.y + .35f, 8 * size}) * Y(a + pi) * T(top));
            V foot = top + dir(a) * size;
            foot.y = .33f;
            m.draw("fxmist", S(2.7f * size) * T(foot), rgb(0x86eeff), .31f);
        }
    }
}
inline void citadel(Meshes &m, float t, float rise) {
    V p = palace + V{0, lerp(-50.f, 10.28f, rise) + .32f * sin(t * .67f), 0};
    if (p.y < -44)
        return;
    m.draw("dawnIsle", S({1.96f, 1.44f, 1.65f}) * T(p));
    m.draw("dawnDome", S(1.82f) * T(p + V{0, 4, 1}));
    m.draw("dawnDome", S({2.53f, 1.21f, 2.53f}) * T(p + V{0, -6, 1}));
    m.draw("dawnCrest", S(1.12f) * Z(.087f * t) * T(p + V{0, 15.02f, -5.31f}));
    for (float sign : {-1.f, 1.f}) {
        for (int k = 0; k < 3; k++) {
            V q = p + V{sign * (7.f + 3.02f * k), 0, 5.9f - 5.21f * k};
            float h = 1.93f - .46f * k;
            m.draw("dawnSpire", S({1.62f, h, 1.62f}) * T(q));
        }
        m.draw("dawnDome", S(1.14f) * T(p + V{8.1f * sign, 0, -4.29f}));
        for (int j = 0; j < 3; j++) {
            V q = p + V{sign * (4.61f + 8.72f * j), -.18f, -9.25f + 2.04f * j};
            Mat span = S(1.12f) * Y(-.228f * sign) * T(q);
            m.draw("dawnArcade", span);
            m.draw("dawnStandard", S(.88f) * T({3.55f * sign, 9.1f, -1.29f}) * span);
            if (j == 0)
                m.draw("dawnStandard", S({.87f, 1.42f, 1}) * T({0, 9.48f, -1.23f}) * span);
        }
        for (int j = 0; j < 3; j++) {
            m.draw("dawnCypress",
                   S(1.4f) * Y(float(j)) * T(p + V{sign * (6.3f + j * 4.41f), .17f, 9.6f - j * 5.9f}));
            m.draw("dawnTree", S(.82f + .33f * j) * Y(1.2f * j) *
                                   T(p + V{sign * (5.3f + j * 5.f), .1f, -13.66f + j * 2.51f}));
        }
        for (int j = 0; j < 2; j++) {
            V top = p + V{sign * (3.62f + 7 * j), .16f, -16.96f + j * 2.32f};
            if (top.y <= 0)
                continue;
            m.draw("dawnFalls", S({3.39f, top.y + .31f, 14}) * T(top));
            V foot{top.x, .12f, top.z - 1.65f};
            for (int l = 0; l < 31; l++) {
                float k = fmodf(t * .72f + l * .618f, 1);
                V q = foot + dir(l * 2.4f) * (.39f + 2.3f * k);
                q.y += k * (1 - k) * 4.56f;
                m.draw("fxmist", S(.69f + 1.32f * k) * T(q), rgb(0x86deff), .15f * (1 - k));
            }
        }
        garden(m, p + V{sign * 26, .8f + sin(.61f * t), -3.72f}, .68f, 3);
    }
    if (rise > .88f) {
        float fade = smooth((rise - .88f) / .12f);
        for (int j = 0; j < 96; j++) {
            float a = j * 2.4f;
            float f = fmodf(t * .19f + j * .1717f, 1);
            V q = p + dir(a) * 23 + V{0, 26 * f, 0};
            m.draw("starPoint", S(fade * .29f * sin(pi * f)) * Z(t + a) * T(q), rgb(0xffdb7b));
        }
    }
}
template <class Boat> void scenery(const Boat &s, Meshes &m, Scene &scene) {
    float t = s.time, elapsed = finale(s);
    float rise = smooth((elapsed - 1.38f) / 7.5f);
    scene.dawn = {1, rise, float(s.caught), elapsed};
    m.draw("vaultWater", S({14, 1, 7}));
    for (int j = 0; j < 48; j++) {
        float a = j * 2.39996f;
        V p = dir(a) * (141 + 36 * sq(sin(a * 4)));
        float r = 21 + 15 * sin(j * 17.391f);
        m.draw("dawnReef", S({r, 25 + 18 * sin(j * 4.411f), r}) * Y(a) * T(p));
    }
    for (int i = 0; i < 17; i++) {
        float a = (i + 1) * tau / 18;
        if (i == 0 || i == 16)
            continue;
        float size = .67f + .39f * sq(cos(3.4f * i));
        V p = dir(a) * (77 + 13 * sq(cos(a * 4.12f)));
        p.y = i % 3 == 1 ? 1.31f : 13 + 8.7f * sin(4.2f * i) + .58f * sin(.49f * t + i);
        if (dot(scene.forward(), p - scene.pos()) > -29)
            garden(m, p, size, i);
    }
    for (int side : {-1, 1}) {
        V p{side * 45.f, 6.13f + .53f * sin(.55f * t + side), 66};
        garden(m, p, 1.17f, 2);
        for (int j = 0; j < 4; j++) {
            V q{side * (51.f + j * 6.5f), -1.f, 59.f - j * 6.5f};
            m.draw("dawnArcade", S({1.16f, 1.f, 1.f}) * Y(side * .7854f) * T(q));
        }
    }
    citadel(m, t, rise);
    for (int k = 0; k < 3; k++) {
        V b = towers[k], hue = rgb(colors[k]);
        float age = s.sea.lit[k] < 0 ? -1 : t - s.sea.lit[k];
        float light = smooth(age / .98f);
        scene.lights[k] = {b.x, b.y, b.z, light};
        m.draw("dawnBeacon", T(b));
        for (int j = 0; j < 4; ++j)
            m.draw("dawnStandard", S(.43f) * T({0, 6.53f, -2.21f}) * Y(j * pi / 2 + .7854f) * T(b));
        V orb = b + V{0, 8.72f, 0};
        m.draw("lockSigil" + to_string(k), S(.96f) * Y(heading(b - scene.pos())) * T(orb), hue);
        m.draw("fxmist", S(2.41f + light) * T(orb), hue, .17f + .54f * light);
        V marker = b + V{0, 15.31f + .28f * sin(t * 1.41f), 0};
        if (light > 0) {
            V high = marker + V{0, 34.f * light, 0};
            orrery::line(m, marker, high, 7 * light, hue);
            for (int i = 0; i < 53; i++) {
                float f = fmodf(.29f * t + i * .217f, 1);
                V p = marker + dir(i * 2.4f + t * 1.73f) * (.47f + f);
                p.y += f * 19 * light;
                m.draw("starPoint", S(light * .178f * sin(pi * f)) * Z(t) * T(p), hue);
            }
        } else {
            for (int j = 0; j < 2; j++) {
                float f = fmodf(t * .33f + j * .5f, 1);
                m.draw("fxring", S(signal - 2.2f * f) * T(b + V{0, .052f, 0}), hue, .63f * (1 - f));
            }
        }
        for (int j = 0; j < 32; j++) {
            float a = tau * (j / 32.f) + t * .18f;
            V p = b + dir(a) * (3.86f + 1.11f * light) + V{0, .33f + .17f * sin(3 * a + t), 0};
            m.draw("starPoint", S(.13f + light * .02f) * Y(a) * T(p), hue);
        }
        if (age >= 0 && age < 2.3f) {
            float f = age / 2.3f;
            m.draw("fxring", S(4 + 13 * f) * T(b + V{0, .041f, 0}), hue, .79f * (1 - f));
            for (int j = 0; j < 106; j++) {
                float a = 2.39996f * j;
                V p = orb + dir(a) * (f * (4 + 3 * sq(cos(11 * a))));
                p.y += f * (6 + 7 * sin(4.7f * a)) - 9 * f * f;
                m.draw("fxball", S(.121f * (1 - f)) * T(p), hue, 1 - f);
            }
        }
    }
    s.draw(m, scene);
    for (auto &[key, b] : m.batches)
        b.scenery = unsigned(b.items.size());
}
} // namespace dawn
