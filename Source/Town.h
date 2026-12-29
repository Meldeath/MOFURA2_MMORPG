#pragma once
#include "Navigation.h"

// Stable costume assignments keep the same face after a recruit joins the party.
struct Look {
    int race, body, job;
    unsigned dye;
    int outfit = -1;
    float scale = .97f;
    int model = 3;
    float portraitHeight() const {
        if (model < 3)
            return array<float, 3>{1.51f, 1.419f, 1.36f}[model] * 1.16f;
        return (model < 14 ? 1.36f : model < 23 ? 1.406f : 1.51f) * 1.115f;
    }
};
inline float stature(int race) {
    return array<float, 5>{1, 1.036f, .86f, 1.092f, .94f}[race];
}
inline Look questLook(int i) {
    switch (i) {
    case 0:
        return {0, 0, 1, 0x277a84, 2, .97f, 3};
    case 2:
        return {2, 1, 0, 0xab2837, -1, .95f, 0};
    case 3:
        return {4, 0, 1, 0xb25034, 0, .97f, 5};
    case 6:
        return {3, 0, 1, 0x186653, -1, .95f, 1};
    case 7:
        return {4, 0, 2, 0x643a8e, -1, .95f, 2};
    case 14:
        return {3, 1, 0, 0x274989, -1, .97f, 24};
    default:
        return {1, 0, 1, 0x825492, 2, .97f, 11};
    }
}
struct Contact {
    V p;
    Look look;
    const char *name, *delivery, *speech, *accept;
};
inline const array<Contact, 3> contacts{
    {{land(3.04f, 17),
      {0, 1, 0, 0xa74234, 0, .97f, 14},
      "제빵사 도담",
      "도담의 가판대 찾기",
      "오늘 밤 왕성에서 별맞이 잔치가 열려요.\n풍차의 린에게 이 밀가루 주문서를 전해 주시겠어요?",
      "주문서 받기"},
     {land(-25.5f, 14.7f),
      {4, 0, 0, 0x36795c, 1, .97f, 8},
      "방앗간지기 린",
      "린에게 주문서 전달",
      "이른 새벽에 빻아 둔 밀가루예요. 아직 따뜻하죠?\n왕성 시장의 미르에게 부탁할게요.",
      "밀가루 받기"},
     {land(-6.26f, 92),
      {1, 0, 0, 0x694699, 2, .97f, 4},
      "왕실 요리사 미르",
      "미르에게 밀가루 배달",
      "마침 오븐이 달아올랐어요. 덕분에 잔치를 열겠군요!\n배달료 90골드와 갓 구운 별빵 세 개를 받아 주세요.",
      "보상 받기"}}};
struct Town {
    struct Walker {
        V p;
        array<V, 4> stops;
        Look look;
        WalkPlan path;
        int next = 1, visits = 0;
        float yaw = 0, pace = 0, blend = 0, wait = 0, speed = 1;
    };
    vector<Walker> people;
    float carry = 0;
    void build(const Valley &world, const Navigation &nav) {
        carry = 0;
        people.clear();
        // Four-stop circuits connect the village, inns, guard posts and market.
        constexpr unsigned cloth[] = {0x436e87, 0x864a70, 0x497952, 0xbe6c34, 0x8a3935, 0x365365, 0xe3b750};
        auto loop = [&](int count, array<V, 4> stops) {
            for (auto &p : stops)
                p = nav.snap(world, p);
            for (int k = 0; k < count; k++) {
                int i = int(people.size());
                Walker a;
                a.stops = stops;
                a.next = (k + 1) % 4;
                a.p = stops[k];
                a.look = {
                    i % 5, (i / 3) % 2, i % 3, cloth[(i * 5) % 7], (i + i / 4) % 3, .88f + .028f * ((i * 7) % 5)};
                // Keep market residents distinct from the shopkeepers on the same street.
                constexpr array<int, 20> faces = {15, 6, 16, 7, 17, 10, 18, 12, 19, 13,
                                                  20, 9, 21, 5, 14, 22, 3,  23, 8,  6};
                a.look.model = faces.at(i);
                a.yaw = heading(stops[a.next] - a.p);
                a.wait = .31f * ((i * 13) % 9);
                a.speed = 1.02f + .117f * ((i * 11) % 6);
                people.push_back(a);
            }
        };
        loop(4, {land(1.15f, 8), land(1.66f, 16), land(-.48f, 24), land(-4.8f, 13)});
        loop(3, {land(-6.74f, 23), land(-6.9f, 29), land(3.6f, 31), land(.44f, 22)});
        loop(3, {land(9, 32), land(1.74f, 41), land(3.6f, 56), land(-1, 41)});
        loop(2, {land(-1.66f, 60), land(-3.6f, 71), land(-5.3f, 80), land(-5.02f, 69)});
        loop(4, {land(-2.2f, 82), land(-1.8f, 90), land(-5.76f, 95), land(-6.28f, 84)});
        loop(4, {land(-5, 88), land(-1.92f, 96), land(-2, 104), land(-6.3f, 100)});
    }
    void step(const Valley &world, const Navigation &nav, float dt, float clock, V hero) {
        carry += dt;
        if (carry < .033f)
            return;
        float elapsed = exchange(carry, 0.f);
        for (int i = 0; i < int(people.size()); i++) {
            auto &a = people[i];
            V goal = a.stops[a.next];
            V old = a.p;
            if (a.wait > 0) {
                a.wait -= elapsed;
                if (dist(hero, a.p) < 2.6f)
                    a.yaw += remainder(heading(hero - a.p) - a.yaw, tau) * min(1.f, elapsed * 4);
            } else if (dist(a.p, goal) < .27f) {
                a.visits++;
                a.wait = 1.2f + .66f * ((a.visits + 3 * i) % 6);
                a.next = (a.next + 1) % 4;
                a.path = {};
            } else {
                V waypoint = a.path.steer(world, nav, a.p, goal, clock);
                V ahead = flat(waypoint - a.p).unit(), avoid{};
                auto yield = [&](V p, float r) {
                    V delta = flat(a.p - p);
                    float d = delta.length();
                    if (d >= r || d < .001f)
                        return;
                    V outward = delta.unit();
                    // Pass on the right when two travelers meet head-on.
                    avoid += (outward + cross({0, 1, 0}, ahead) * max(0.f, -dot(outward, ahead))) * sq(1 - d / r) *
                             2.35f;
                };
                yield(hero, 1.85f);
                for (int k = 0; k < int(people.size()); k++)
                    if (i != k)
                        yield(people[k].p, 1.4f);
                for (auto &c : contacts)
                    yield(c.p, 1.15f);
                V walk = (ahead + avoid).unit();
                auto advance = [&](V d) {
                    V q = a.p + d * min(elapsed * a.speed, dist(waypoint, a.p));
                    if (!world.clearWalk(a.p, q, .275f))
                        return false;
                    a.p = land(q.x, q.z);
                    return true;
                };
                if (!advance(walk) && !advance(ahead))
                    a.path.nextUpdate = 0;
                if (dist(old, a.p) > .001f)
                    a.yaw += remainder(heading(a.p - old) - a.yaw, tau) * min(1.f, elapsed * 7);
            }
            float d = dist(a.p, old);
            a.pace += d * 4.67f;
            a.blend = lerp(a.blend, d > .001f ? .54f : 0.f, 1 - exp(-elapsed * 11));
        }
    }
};
