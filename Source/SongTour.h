#pragma once
#include "Adventure.h"

// Continuous run from the regular village spawn. This controller only submits controls.
struct SongTour {
    static constexpr int frames = 1350;
    WalkPlan walker;
    vector<V> route;
    size_t next = 0;
    void frame(Adventure &g, int i, ostream &log) {
        Controls c{};
        auto &r = g.room;
        float t = i / 30.f;
        g.sound.recordAt = t;
        auto aim = [&](float angle, float pitch, float rate = 3.6f) {
            c.turn = clamp(remainder(angle - g.yaw, tau) * .148f, -rate / 30, rate / 30);
            c.pitch = (pitch - g.pitch) * .124f;
        };
        auto walk = [&](V dest, bool sprint) {
            V delta = flat(dest - g.hero.p);
            if (delta.length() > .26f) {
                V p = walker.steer(g.world, g.nav, g.hero.p, dest, t);
                V v = flat(p - g.hero.p).unit();
                c.run = sprint;
                float look = heading(delta);
                if (sprint && delta.length() > 1.1f)
                    look = .67f * look;
                aim(look, .145f);
                c.forward = dot(dir(g.yaw + c.turn), v);
                c.side = dot(dir(g.yaw + c.turn + pi * .5f), v);
            } else
                aim(dest.z > 50 ? 0 : -1.21f, .078f);
        };
        if (i == 0)
            c.hall = true;
        if (i >= 9 && i < 105)
            walk(entrance(Hall::Inn), false);
        if (i == 105) {
            check(g.nearby() == Hall::Inn && g.hero.seeking, "Tour missed inn");
            c.hall = true;
            log << "PASS · village spawn to inn on foot" << endl;
        }
        if (i >= 106 && i < 336) {
            if (i >= 126 && i < 217)
                c.forward = 1;
            if (i >= 217)
                aim(.18f, -.115f);
            if (i == 226)
                c.use = true;
            if (i == 319)
                check(g.hero.song == 1 && !r.listening(), "Hear tune");
        }
        if (i == 336) {
            c.hall = true;
            walker = {};
        }
        if (i == 337) {
            g.guide();
            route = g.trail;
            next = 0;
            check(!route.empty(), "No northern route");
        }
        if (i > 336 && i < 710) {
            while (next + 1 < route.size() && dist(g.hero.p, route[next]) < .57f)
                next++;
            walk(route[next], true);
        }
        if (i == 710) {
            log << format("Walk ended at {:.2f}, {:.2f}", g.hero.p.x, g.hero.p.z) << endl;
            check(g.nearby() == Hall::Observatory && g.hero.quest == 0, "Tour missed observatory");
            c.hall = true;
            log << "PASS · inn to tower on foot, no travel or quest prerequisites" << endl;
        }
        if (i > 710 && i < 795) {
            aim(i < 743 ? -.165f : 0, -.087f);
            if (i >= 744 && i < 782)
                c.forward = 1;
        }
        if (i == 795)
            c.use = true;
        if (i >= 894 && i <= 978 && (i - 894) % 21 == 0)
            c.tone = melody[(i - 894) / 21];
        if (i == 988)
            check(g.hero.song == 2 && g.hero.coins == 75 && g.hero.whale, "Tour reward");
        if (i > 978 && i < 1197) {
            float u = smooth((i - 978) / 217.f);
            aim(.155f + .57f * u, -.123f - .133f * u);
            if (i >= 1113 && i < 1137)
                c.side = -1;
        }
        if (i == 1197)
            c.hall = true;
        if (i > 1197) {
            aim(pi - .04f, .14f, 2.62f);
            if (i > 1231)
                c.forward = 1;
        }
        g.tick(1.f / 30, c);
        if (i == frames - 1) {
            check(!r.inside() && g.hero.whale && g.hero.quest == 0, "Return from observatory");
            log << "PASS · 1350 continuous frames from spawn, five notes and return with whale" << endl;
        }
    }
};
