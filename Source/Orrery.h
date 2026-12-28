#pragma once
#include "Director.h"

namespace orrery {
constexpr array<int, 3> target{10, 2, 6};
constexpr array<float, 3> radii{3.56f, 2.47f, 1.38f};
constexpr array<unsigned, 3> colors{0x4ef6ea, 0xd896ff, 0xff7657};
constexpr array<const char *, 3> names{"초승달", "수정", "태양"};
constexpr V pivot{31.7f, 6.04f, 125.6f};
constexpr float tick = tau / 12;
struct Input {
    int choice = -1, turn = 0;
    bool seal = false, autoAlign = false;
};
struct Chart {
    bool active = false;
    array<int, 3> marks{1, 10, 1};
    array<float, 3> angle{1, 10, 1};
    int focus = 0, locks = 0;
    float age = 0, win = 0, miss = 0, wait = 0, flash = 0;
    bool complete() const { return locks == 7; }
    bool locked(int k) const { return (locks & (1 << k)) != 0; }
    int distance(int k) const { return (target[k] - marks[k] + 18) % 12 - 6; }
    bool visible() const { return active || complete(); }
    void update(float dt, Input input) {
        if (!active)
            return;
        age += dt;
        flash = max(0.f, flash - dt);
        miss = max(0.f, miss - dt);
        if (complete())
            win += dt;
        else {
            if (input.choice >= 0 && input.choice < 3 && !locked(input.choice)) {
                focus = input.choice;
                miss = 0;
            }
            if (input.autoAlign) {
                wait -= dt;
                if (wait <= 0) {
                    int d = distance(focus);
                    input.turn = d > 0 ? 1 : d < 0 ? -1 : 0;
                    input.seal = d == 0;
                    wait += input.seal ? 1.17f : .75f;
                }
            } else
                wait = 0;
            if (input.turn != 0) {
                marks[focus] = (marks[focus] + (input.turn > 0 ? 1 : -1) + 12) % 12;
                miss = 0;
            }
            if (input.seal) {
                if (distance(focus) != 0)
                    miss = 1.21f;
                else {
                    locks |= 1 << focus;
                    flash = 1;
                    miss = 0;
                    if (!complete())
                        do {
                            focus = (focus + 1) % 3;
                        } while (locked(focus));
                }
            }
        }
        for (int k = 0; k < 3; k++) {
            float delta = remainderf(marks[k] - angle[k], 12);
            angle[k] = fmodf(angle[k] + delta * (1 - exp(-10.34f * dt)) + 12, 12);
            if (abs(delta) < .0003f)
                angle[k] = float(marks[k]);
        }
    }
    // Serialized state is independent of the current input device and frame rate.
    json pack() const { return json::array({active, marks, angle, focus, locks, age, win, miss, flash}); }
    static Chart unpack(const json &r) {
        check(r.is_array() && r.size() == 9 && r[0].is_boolean() && r[1].is_array() && r[1].size() == 3 &&
                  r[2].is_array() && r[2].size() == 3,
              "Orrery snapshot");
        auto index = [](const json &item, int top) {
            check(item.is_number_integer() && item >= 0 && item <= top, "Orrery dial index");
            return item.get<int>();
        };
        auto number = [](const json &item, float hi) {
            check(item.is_number(), "Orrery number");
            float n = item.get<float>();
            check(n >= 0 && n <= hi, "Orrery value");
            return n;
        };
        Chart c;
        c.active = r[0].get<bool>();
        c.focus = index(r[3], 2);
        c.locks = index(r[4], 7);
        for (int j = 0; j < 3; j++) {
            c.marks[j] = index(r[1][j], 11);
            c.angle[j] = number(r[2][j], 12);
            check(!c.locked(j) || c.marks[j] == target[j], "Unaligned constellation");
        }
        c.age = number(r[5], 1e7f);
        c.win = number(r[6], c.age + .05f);
        c.miss = number(r[7], 1.22f);
        c.flash = number(r[8], 1.01f);
        check((c.complete() || (!c.locked(c.focus) && c.win == 0)), "Invalid orrery status");
        return c;
    }
    static Chart sampled(const Chart &a, const Chart &b, float u) {
        Chart out = u < .5f ? a : b;
        if (a.active == b.active && a.locks == b.locks && a.age <= b.age) {
            out.age = lerp(a.age, b.age, u);
            out.win = lerp(a.win, b.win, u);
            for (int k = 0; k < 3; k++)
                out.angle[k] = fmodf(12 + a.angle[k] + u * remainderf(b.angle[k] - a.angle[k], 12), 12);
        }
        return out;
    }
};
template <class Emit> void effects(const Chart &a, const Chart &b, Emit emit) {
    if (!b.active)
        return;
    if (a.marks != b.marks)
        emit("ratchet", .34f, 1.f - .047f * b.focus);
    if (b.locks > a.locks)
        emit(b.complete() ? "resonance" : "align", .47f, 1);
    if (a.miss < b.miss)
        emit("ratchet", .35f, .59f);
    if (b.win >= 2.22f && a.win < 2.22f)
        emit("unfold", .59f, 1);
    if (b.win >= 6.46f && a.win < 6.46f)
        emit("windchime", .29f, .89f);
}
inline cinema::Pose camera(const Chart &c, int view) {
    float t = c.win;
    float arrival = smooth(c.age / 1.67f);
    V eye = mix({34.36f, 3.04f, 112.8f}, {31.7f, pivot.y, 114.12f}, arrival);
    V aim = pivot;
    float lens = 58;
    if (c.complete()) {
        float fall = smooth((t - 1.17f) / 4.67f);
        float rise = smooth((t - 6.3f) / 6.48f);
        float az = .52f * sin((t - 4) * .31f);
        V wander{31.7f + 5.3f * sin(az * 2), 1.63f + rise * (7.53f + 1.53f * cos(t * .54f)),
                 112.96f + rise * 2.21f};
        if (view == 1)
            wander = {27.4f, 1.64f, 113.84f};
        if (view == 2)
            wander = {35.1f, 11.36f, 115.66f};
        if (view == 0)
            wander.y = lerp(wander.y, 5.48f, smooth((t - 15.3f) / 6.8f));
        eye = mix(eye, wander, fall);
        aim = mix(aim, {31.7f, 4.87f, 125.62f}, fall);
        lens += fall * 4.7f;
    }
    V axis = (aim - eye).unit();
    return {eye, heading(axis), asinf(axis.y), lens, 2.18f};
}
inline bool safe(const cinema::Pose &q) {
    V p = q.p;
    return p.z >= 112 && p.z <= 116 && abs(p.x - 31.7f) <= 5.4f && p.y > 1.42f && p.y < 11.62f &&
           abs(q.tilt) < 1.3f && abs(q.yaw) < 1 && q.lens >= 50 && q.lens <= 70 && q.sun == 2.18f && !q.snow &&
           !q.garden && !q.fireworks && q.sky.length() == 0;
}
inline V clockPoint(int k, float index, float z = 0) {
    return {radii[k] * sin(index * tick), radii[k] * cos(index * tick), z};
}
inline int pick(float x, float y, float w, float h) {
    float r = sqrt(sq(x - w * .5f) + sq(y - h * .5f)) * 2 * tan(29 * pi / 180) * (pivot.z - 114.12f) / h;
    for (int i = 0; i < 3; i++)
        if (abs(r - radii[i]) < .54f)
            return i;
    return -1;
}
inline void line(Meshes &m, V a, V b, float w, V dye) {
    V d = b - a;
    float length = d.length();
    if (length < .008f)
        return;
    m.draw("starThread", S({w, w, length}) * X(-asinf(clamp(d.y / length, -1.f, 1.f))) * Y(heading(d)) * T(a),
           dye);
}

inline void draw(const Chart &c, float t, Meshes &m, Scene &scene) {
    float age = c.win;
    float unfold = smooth((age - 1.22f) / 3.68f);
    float bloom = smooth((age - 3.68f) / 4.7f);
    float heavens = smooth((age - 4.91f) / 3.6f);
    scene.orrery = {1, unfold, bloom, heavens};
    V core = mix(pivot, {31.7f, 4.66f + .21f * sin(t * 1.54f), 125.6f}, unfold);
    V base = core + V{0, -1.04f, 0};
    m.draw("astralBase", T({pivot.x, 0, pivot.z}));
    float shield = 1 - smooth((age - 1.31f) / 2.44f);
    if (shield > .005f)
        m.draw("nightPlate", S(shield) * Z(1.82f * (1 - shield)) * T(pivot + V{0, 0, (1 - shield) * 4.5f}));
    array<V, 3> jewels{};
    for (int k = 0; k < 3; k++) {
        float r = radii[k], q = c.angle[k], offset = k * tau / 3;
        bool active = k == c.focus && !c.complete();
        bool locked = c.locked(k);
        V hue = rgb(colors[k]);
        V light = hue * (active ? 1.09f : locked ? .95f : .68f);
        V destination = clockPoint(k, float(target[k]), -.192f) + pivot;
        V ringCenter = mix(pivot, base + V{0, -.27f - .45f * k, 0}, unfold);
        float spin = (1 - 2 * (k % 2)) * (2.56f + age * .23f);
        float radius = lerp(1.f, (5.75f - .57f * k) / r, unfold);
        Mat wheel = S(radius) * Z(-tick * q + spin * unfold) * X(unfold * (pi * .5f + .075f * cos(t * .78f + k))) *
                    T(ringCenter);
        m.draw("skyWheel" + to_string(k), wheel, light);
        V p = clockPoint(k, q, -.29f) + pivot;
        V lifted = {pivot.x + 6.44f * sin(offset + t * .22f), 7.17f + 1.21f * cos(t * .7f + offset),
                    pivot.z + 5.12f * cos(offset + t * .22f)};
        jewels[k] = p = mix(p, lifted, unfold);
        if (unfold < .999f) {
            float pulse = .9f + .084f * sin(4.3f * t);
            float scale = 1 - unfold;
            m.draw("skySocket", S(scale * (active ? 1.04f : .96f)) * Z(-target[k] * tick) * T(destination),
                   hue * (active ? 1.1f : .77f));
            if (!locked) {
                m.draw("nightPlate", S(.087f * scale) * T(destination + V{0, 0, .027f}));
                m.draw("starPoint", S(.327f * scale * pulse) * T(destination), hue);
                m.draw("fxmist", S(.59f * scale) * T(destination), hue, active ? .46f : .23f);
            }
            if (active) {
                V hint = c.miss > 0 ? rgb(0xff7036) : hue;
                m.draw("fxmist", S(1.32f) * T(p), hint, .137f + .071f * pulse);
                m.draw("fxring", S(.548f * pulse) * X(pi * .5f) * T(p + V{0, 0, -.108f}), hint, .76f);
            }
            if (locked && scale > .025f) {
                V a = pivot + V{0, 0, -.36f};
                V b = p + V{0, 0, .04f};
                line(m, a, b, 1.4f * scale, hue);
                if (k && c.locked(k - 1))
                    line(m, jewels[k - 1], p, 1.49f * scale, hue);
                if (k == 2 && c.locked(0))
                    line(m, jewels[0], p, 1.49f * scale, hue);
            }
        }
        float scale = .565f + .19f * unfold;
        m.draw("lockSigil" + to_string(k), S(scale) * Y(.29f * unfold * sin(t + k)) * T(p), hue);
        if (unfold > 0) {
            m.draw("fxmist", S(1.53f) * T(p), hue, .21f * unfold);
            for (int j = 0; j < 22; j++) {
                float s = offset + t * .22f - .0191f * j;
                V q = {pivot.x + 6.44f * sin(s), p.y - .015f * j, pivot.z + 5.12f * cos(s)};
                m.draw("starPoint", S(.079f * unfold * (1 - j / 24.f)) * T(q), hue);
            }
        }
    }
    float rad = .353f + .377f * unfold + .233f * bloom;
    m.draw("heartStar", S(rad) * Y(t * .32f * unfold) * Z(.26f * t) * T(core + V{0, 0, -.28f * (1 - unfold)}));
    m.draw("fxmist", S(1.51f + unfold) * T(core + V{0, 0, -.39f}), rgb(0xffae38), .195f + c.flash * .21f);
    if (!c.complete())
        return;
    float rise = smooth((age - 1.39f) / 2.96f);
    if (rise > .005f) {
        m.draw("calyx", S(1.24f * rise) * Y(t * .15f) * T(base));
        // Each tier hinges from the same hub. The inner petals follow the outer ones.
        for (int layer = 0; layer < 3; layer++) {
            int count = 12 - 2 * layer;
            V color = rgb(array{0x43dcfc, 0xa185ff, 0xff789d}[layer]);
            for (int i = 0; i < count; i++) {
                float az = tau * i / count + .273f * layer + .154f * t;
                float f = smooth((age - 2.54f - layer * .82f - .27f * cos(i * 2.42f)) / 3.33f);
                float lift =
                    lerp(1.38f - .067f * layer, .035f + .284f * layer + .052f * sin(t * 1.64f + 2 * az), f);
                float size = rise * (1.215f - .208f * layer);
                Mat panel =
                    S({size * (.47f + .81f * f), size, size}) * X(-lift) * Y(az) * T(base + V{0, .12f * layer, 0});
                m.draw("prismLeaf", panel, color);
                V p = point({0, .59f, 4.42f}, panel);
                m.draw("fxmist", S(.82f) * T(p), color, .138f * f);
            }
        }
    }
    for (int j = 0; j < 147; j++) {
        float a = j * 2.39996f;
        float f = sat((age - 1.21f - .48f * sin(a)) * .28f);
        if (f <= 0 || f >= 1)
            continue;
        V q = core + dir(a + f * .69f) * (f * 6.25f);
        q.y += f * (1 - f) * 10 + f * 4 * sin(a * 4.85f);
        m.draw("starPoint", S(.099f * sin(pi * f)) * Z(t + a) * T(q), rgb(colors[j % 3]));
    }
    if (heavens > .001f) {
        // Draw a moving lattice between the chart and the highest facets of the vault.
        for (int i = 0; i < 8; i++) {
            V previous{};
            float lastFade = 0;
            for (int j = 0; j <= 6; j++) {
                float a = i * tau / 8 + .031f * t + .108f * sin(2.36f * j + i);
                V q = pivot + dir(a) * (2.15f + j * 1.12f);
                q.y = 15.19f - .119f * j * j + .41f * cos(3.13f * i + j + .41f * t);
                V color = rgb(colors[i % 3]);
                float fade = heavens * smooth(((q - scene.pos()).length() - 3.35f) / 3.04f);
                if (fade > .01f)
                    m.draw("starPoint", S((.19f + .061f * cos(i + j * 3.2f + t)) * fade) * Z(.11f * t) * T(q),
                           color);
                if (j && min(fade, lastFade) > .01f)
                    line(m, previous, q, .79f * min(fade, lastFade), color * .84f);
                lastFade = fade;
                previous = q;
            }
        }
    }
}
} // namespace orrery
