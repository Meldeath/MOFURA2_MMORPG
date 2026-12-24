#pragma once
#include "Valley.h"
namespace solstice {
// World-space prints. The ring only advances with outdoor movement.
struct Tracks {
    struct Mark {
        V foot;
        float direction;
        float age;
    };
    array<Mark, Scene::trackCount> marks{};
    int head = 0, count = 0;
    float stride = 0;
    bool left = false, active = false;
    void update(float dt, V from, V to, bool walking) {
        if (!active)
            return;
        for (int i = 0; i < count; i++)
            marks[i].age += dt;
        float d = dist(from, to);
        if (!walking || d > 2.f || d < .0001f) {
            stride = 0;
            return;
        }
        V travel = flat(to - from).unit(), side = {travel.z, 0, -travel.x};
        while (stride < d) {
            V point = from + travel * stride + side * (left ? -.137f : .137f);
            point = land(point.x, point.z);
            if (point.y > .04f) {
                marks[head] = {point, heading(travel), 0};
                head = (head + 1) % Scene::trackCount;
                count = min(Scene::trackCount, count + 1);
            }
            left = !left;
            stride += .86f;
        }
        stride -= d;
    }
    void apply(Scene &scene) const {
        if (scene.winter.x <= 0 || !active)
            return;
        int j = 0;
        for (int i = 0; i < count; i++) {
            auto &m = marks[i];
            if (m.age >= 15 || dist(m.foot, scene.pos()) > 23)
                continue;
            scene.tracks[j++] = {m.foot.x, m.foot.z, m.direction, smooth((15 - m.age) / 6.7f)};
        }
        scene.winter.w = float(j);
    }
};

inline void verifyMeshes(const Meshes &m) {
    for (auto key : {"frostFir", "frostParcel", "frostInn", "frostMarket", "frostLamp", "frostShelf", "frostStar"})
        check(m.batches.contains(key), format("Missing winter model {}", key));
}
// Reuse each building's instance matrix, including the scale of sloped roofs.
inline void decorate(Scene &s, Meshes &m) {
    auto visible = [&](V p, float range) {
        return dist(p, s.pos()) < range && dot(p - s.pos(), s.forward()) > -8;
    };
    auto trim = [&](string key, string name, float range) {
        auto &b = m.batches.at(key);
        auto &dst = m.batches.at(name);
        for (unsigned i = 0; i < b.scenery; i++) {
            auto &a = b.items[i].m;
            V p{a._14, a._24, a._34};
            if (!visible(p, range))
                continue;
            dst.items.push_back(b.items[i]);
        }
    };
    for (string k : {"inn0", "inn1", "inn2"})
        trim(k, "frostInn", 44);
    trim("lamp", "frostLamp", 27);
    trim("market", "frostMarket", 35);
    trim("festoon0", "frostStar", 33);
    for (string k : {"ledge0", "ledge1"})
        trim(k, "frostShelf", 47);
    // Winter stalls occupy the existing wagon footprints. No navigation changes.
    auto &wagons = m.batches.at("wagon");
    for (unsigned i = 0; i < wagons.scenery; i++) {
        auto &mat = wagons.items[i].m;
        V p{mat._14, mat._24, mat._34};
        if (!visible(p, 64))
            continue;
        float scale = p.z < 10 ? 1.02f : p.z > 70 ? 1.19f : .797f;
        Mat model = S(scale) * Y(-.342f) * T(p);
        m.draw("frostFir", model);
        if (dist(s.pos(), p) < 43) {
            m.draw("frostParcel", Y(.36f) * T(p));
            float pulse = .8f + .12f * cos(s.eye.w * 2.6f);
            m.draw("fxmist", S(2.74f) * T(p + V{0, 9.75f * scale, 0}), rgb(0xffce64), pulse * .42f);
            for (int k = 0; k < 28; k++) {
                float a = k * 2.39996f;
                V lit = p + (dir(a) * (2.682f - .069f * k) + V{0, 2 + .23f * k, 0}) * scale;
                float w = .5f + .41f * sin(s.eye.w * 2.13f + k);
                m.draw("fxmist", S(.46f + .28f * w) * T(lit), rgb(k % 4 == 0 ? 0x68eeff : 0xffc651), w * .21f);
            }
        }
    }
    wagons.items.erase(wagons.items.begin(), wagons.items.begin() + wagons.scenery);
    wagons.scenery = 0;
    for (auto &[name, b] : m.batches) {
        if (name.starts_with("frost"))
            b.scenery = unsigned(b.items.size());
        if (name == "sycamoreLeaf" || name.starts_with("flower")) {
            b.items.erase(b.items.begin(), b.items.begin() + b.scenery);
            b.scenery = 0;
        }
    }
}
} // namespace solstice
