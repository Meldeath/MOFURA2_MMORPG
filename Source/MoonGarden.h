#pragma once
#include "Valley.h"
namespace lunar {
struct Animation {
    int turning = -1;
    float age = 10, awakening = 99;
    void spin(int k, bool last) {
        turning = k;
        age = 0;
        if (last)
            awakening = 0;
    }
    void advance(float dt) {
        age += dt;
        awakening += dt;
    }
};
struct Garden {
    vector<Prop> beds;
    array<V, 12> posts{};
    void build(Meshes &m, Valley &world) {
        for (auto name : {"moonWood", "moonBloom", "moonArch", "moonMirror", "moonBase", "moonAltar", "moonPearl",
                          "moonOrbit", "moonCaps", "moonFlowers", "moonPost", "moonCrag"})
            check(m.batches.contains(name), format("Missing garden model {}", name));
        // Square beam cross-section is visible from any azimuth.
        vector<Vertex> v;
        for (int j = 0; j < 4; j++) {
            V a{cos(j * pi * .5f), sin(j * pi * .5f), 0}, b{cos((j + 1) * pi * .5f), sin((j + 1) * pi * .5f), 0},
                f{0, 0, 1};
            for (V p : {a, b, b + f, b + f, a + f, a})
                v.emplace_back(p, a, V{1, 1, 1}, 0);
        }
        m.add("fxPrism", v);
        mt19937 rng{14427};
        auto random = [&]() { return uniform_real_distribution<float>(0, 1)(rng); };
        for (int j = 0; j < 286; j++) {
            float a = j * 2.399963f, r = j < 110 ? 8.42f + random() * .55f : 12.14f + random() * 3.52f;
            auto p = center + dir(a) * r;
            p = land(p.x, p.z);
            if (p.y < .26f || pathWidth(p.x, p.z) < .3f)
                continue;
            float k = .37f + .69f * random();
            beds.push_back({j % 4 ? "moonFlowers" : "moonCaps", p, {k, k, k}, {1, 1, 1}, a});
        }
        for (int j = 0; j < 37; j++) {
            float a = j * 2.39996f;
            V p = center + dir(a) * (15.53f + 2.26f * random());
            if (abs(p.x + 48) < 5 && p.z < 55)
                continue;
            float k = .74f + .69f * random();
            beds.push_back({"moonCrag", land(p.x, p.z), {k, k, k}, {1, 1, 1}, a});
            world.solid(beds.back().pos, 1.48f * k, 1.48f * k, 5.26f * k);
        }
        for (int j = 0; j < 12; j++) {
            V pos = center + dir((j + .5f) * tau / 12) * 12.52f;
            if (j == 5 || j == 6)
                pos = center + V{j == 5 ? 5.56f : -5.56f, 0, -16.8f};
            posts[j] = land(pos.x, pos.z);
            world.solid(posts[j], .43f, .43f, 2.45f);
        }
    }
    void submit(Scene &s, Meshes &m, int state, const Animation &motion, bool guided = false) const {
        float t = s.eye.w;
        if (s.frame.w > 0 || s.frame.z > 0 || dist(s.pos(), center) > 68)
            return;
        float shade = influence(s.pos());
        float open = state == finish ? smooth((motion.awakening - .32f) / 2.6f) : 0;
        s.cloud.y = shade;
        s.cloud.z = open;
        s.sun.w *= 1 - .74f * shade;
        auto halo = [&](V p, float size, V c, float strength) { m.draw("fxmist", S(size) * T(p), c, strength); };
        auto lamp = [&](int j, V p, float amount) {
            if (shade > .001f)
                s.lights[j] = {p.x, p.y, p.z, amount * shade};
        };
        V root = land(-48, 64);
        m.draw("moonWood", T(root));
        m.draw("moonBloom", T(root));
        for (V p : {land(-48, 40), land(-59.93f, 60.9f), land(-36.07f, 60.9f)})
            m.draw("moonArch", Y(heading(center - p)) * T(p));
        if (dist(s.pos(), center) < 43)
            for (auto &bed : beds) {
                if (dot(s.forward(), bed.pos - s.pos()) < -4 && bed.key != "moonCrag")
                    continue;
                m.draw(bed.key, S(bed.size) * Y(bed.yaw) * T(bed.pos));
            }
        for (V p : posts) {
            m.draw("moonPost", S(.879f) * T(p));
            halo(p + V{0, 2.02f, 0}, 1.04f, rgb(0x6cefff), .182f);
        }
        m.draw("moonAltar", T(center));
        float rise = open * (2.72f + .14f * sin(t * 1.4f));
        V core = center + V{0, 2.047f + rise, 0};
        for (int k = 0; k < 3; k++) {
            V p = mirrors[k], color = rgb(colors[k]);
            bool locked = aligned(state, k);
            float settled = motion.turning == k ? smooth(motion.age / .39f) : 1.f;
            float angle = heading(center - p) + (digit(state, k) - target(k) + settled - 1) * pi * .5f;
            m.draw("moonBase", T(p));
            V pivot = p + V{0, 2.047f, 0};
            m.draw("moonMirror", Y(angle) * T(pivot), color);
            lamp(k, pivot, locked ? 2.5f : 1.47f);
            halo(pivot, locked ? 1.82f : 1.15f, color, locked ? .327f : .202f);
            float l = locked ? lerp(3.39f, dist(core, pivot), settled) : 3.39f;
            V end = pivot + dir(angle) * l;
            if (locked)
                end.y += rise * settled;
            V delta = end - pivot;
            auto rot = X(-atan2f(delta.y, l)) * Y(angle) * T(pivot);
            for (float r : {.017f, .046f})
                m.draw("fxPrism", S({r, r, delta.length()}) * rot, color, r < .04f ? .56f : .059f);
            for (int i = 0; i < 7; i++) {
                float progress = fmodf(i / 7.f + t * .421f, 1.f);
                V ball = mix(pivot, end, progress);
                halo(ball, .243f, color, .219f);
                m.draw("fxball", S(.033f) * T(ball), color, .763f);
            }
            if (!locked)
                halo(end, .473f, color, .42f);
            if (guided && next(state) == k) {
                V tip = p + V{0, 3.81f + .12f * sin(t * 3), 0};
                m.draw("fxball", S({.147f, .283f, .147f}) * Y(t) * T(tip), color, .99f);
                halo(tip, .61f, color, .51f);
            }
        }
        V starColor = mix(rgb(0x75d4fb), rgb(0xffdb98), open);
        m.draw("moonPearl", S(.7f + .32f * open) * Y(t * .72f) * T(core), starColor);
        for (int j = 0; j < 3; j++) {
            float spin = .22f * t + j * 1.047f + open * (.46f * min(6.f, motion.awakening));
            m.draw("moonOrbit", S(.836f + .156f * j + open * .48f) * Z(spin) * X(.281f + j * 1.073f) *
                                    Y(spin * .63f) * T(core));
        }
        lamp(3, core, 4 + 6 * open);
        halo(core, 1.55f + 1.26f * open, starColor, .302f + .09f * open);
        lamp(4, root + V{0, 4, -2}, 6 + 3 * open);
        lamp(5, land(-48, 40) + V{0, 4, 0}, 3);
        if (shade > 0) {
            for (int i = 0; i < 372; i++) {
                float phase = i * 2.39996f;
                float u = fmodf(t * (.064f + .028f * sin(i * 44.f)) + i * .1379f, 1.f);
                float a = phase + t * .091f + .243f * sin(phase + t * .61f);
                float r = 3.1f + 10.7f * abs(sin(i * 6.732f));
                float h = .842f + 4.22f * u + .43f * sin(t + phase);
                if (i > 204) {
                    r = (.62f + u * 5.3f + sin(phase) * .6f) * (.59f + .41f * open);
                    a += u * 8;
                    h = .96f + u * (4 + open * 12.37f);
                }
                V p = center + dir(a) * r + V{0, h, 0};
                float pulse = sin(u * pi) * shade * (.43f + .56f * sq(sin(phase + t * 1.55f)));
                if (i > 204)
                    pulse *= open;
                pulse *= smooth(((s.pos() - p).length() - 1.36f) / 2.34f);
                if (pulse < .05f)
                    continue;
                V c = rgb(i % 3 == 0 ? 0xffbb62 : i % 2 ? 0x63f9ff : 0xdb95ff);
                m.draw("fxball", S(.021f + .026f * pulse) * T(p), c, pulse);
                halo(p, .131f + .146f * pulse, c, .214f * pulse);
            }
            float age = motion.awakening - .41f;
            if (age >= 0 && age < 6.41f)
                for (int j = 0; j < 3; j++) {
                    float u = sat((age - j * .53f) / 4.76f);
                    float r = 1 + u * 12.6f;
                    if (u > 0 && u < 1)
                        m.draw("fxring", S({r, 1, r}) * T({-48, .92f, 55}), rgb(colors[j]), .175f * sin(pi * u));
                }
        }
        // Only these dedicated batches can enter the mirror pass. Never
        // promote actors which are already submitted in the gameplay view.
        for (auto &[name, b] : m.batches)
            if (name.starts_with("moon"))
                b.scenery = unsigned(b.items.size());
    }
};
} // namespace lunar
