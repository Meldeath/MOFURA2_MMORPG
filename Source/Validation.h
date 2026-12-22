#pragma once
#include "Adventure.h"
#include <queue>
// Offline walk-through uses the same motion, combat and objective code as the player.
// Find a walkable route on a metre grid. No progress is granted by the test itself.
inline vector<V> route(const Adventure &g, V goal) {
    constexpr int width = 157, height = 174;
    auto idx = [](V p) { return (int(round(p.z)) + 43) * width + int(round(p.x)) + 63; };
    auto pos = [](int i) { return land(i % width - 63.f, i / width - 43.f); };
    vector<int> parent(width * height, -1);
    queue<int> open;
    int first = idx(g.hero.p);
    parent.at(first) = first;
    open.push(first);
    while (!open.empty()) {
        int n = open.front();
        open.pop();
        V p = pos(n);
        if (dist(p, goal) < 2.19f) {
            vector<V> path;
            while (n != first) {
                path.push_back(pos(n));
                n = parent[n];
            }
            reverse(path.begin(), path.end());
            return path;
        }
        for (int step : {1, -1, width, -width}) {
            int m = n + step;
            if (m < 0 || m >= int(parent.size()) || parent[m] != -1)
                continue;
            V q = pos(m);
            if (dist(p, q) > 1.1f || !g.world.walkable(q,.52f))
                continue;
            parent[m] = n;
            open.push(m);
        }
    }
    throw runtime_error(format("Cannot reach quest {} near {}, {}", g.hero.quest, goal.x, goal.z));
}
inline void verify(Adventure &original, ostream &log) {
    constexpr float dt = 1.f / 60;
    {
        V start=land(6,17),goal=land(53,51);
        auto route=original.nav.find(original.world,start,goal);
        bool bridge=false;
        V p=start;
        for(auto next:route){
            check(original.world.clearWalk(p,next,.26f),"Path intersects scenery or water");
            if(p.x<28&&next.x>=28){
                V crossing=mix(p,next,(28-p.x)/(next.x-p.x));
                bridge=abs(crossing.z-32)<2.6f;
            }
            p=next;
        }
        check(bridge&&dist(p,goal)<2,"River crossing via stone bridge");
        check(!original.world.sight(land(-18,14)+V{0,1,0},land(-4,14)+V{0,1,0}),"Inn must block targeting");
        log<<"PASS · bridge navigation and target occlusion"<<endl;
        for(V loc:{land(-6.2f,14),land(28,32),land(-4,74),land(41,45),land(72,60)}){
            V focus=loc+V{0,1.52f,0};
            for(int j=0;j<36;j++) for(float pitch:{-.12f,.24f,.58f}){
                V ray=dir(j*tau/36)*cos(pitch)+V{0,sin(pitch),0};
                float range=original.world.cameraLimit(focus,ray,17);
                V eye=focus+ray*range;
                check(range>0&&range<=17 && !original.world.blocked(eye,.11f)&&
                        eye.y>floorY(eye.x,eye.z)+.18f,"Camera obstruction");
            }
        }
        log<<"PASS · 540 camera sweeps at inn, bridge, gate, falls and arena"<<endl;
        WalkPlan plan;
        V agent=start;
        for(int j=0;j<1200&&dist(agent,goal)>.3f;j++){
            V waypoint=plan.steer(original.world,original.nav,agent,goal,j*dt);
            V next=agent+flat(waypoint-agent).unit()*min(.12f,dist(agent,waypoint));
            check(original.world.clearWalk(agent,next,.25f),"Party member crossed obstacle");
            agent=land(next.x,next.z);
        }
        check(dist(agent,goal)<.31f,"Party member failed to cross bridge");
        log<<"PASS · continuous companion travel to falls without teleportation"<<endl;
    }
    for (int job = 0; job < 3; job++) {
        Adventure g;
        g.world.solids = original.world.solids;
        g.testing = true;
        g.init();
        g.hero.job = job;
        g.health = float(g.maxHP());
        g.file = fs::path("Saved/Validation") / format("route{}.json", job);
        int steps = 0;
        bool flew = false;
        for (int q = 0; q < 16; q++) {
            if (g.hero.quest > q)
                continue;
            check(g.hero.quest == q, "Quest order");
            auto &objective = g.quest();
            auto path = route(g, g.objective());
            if (q == 4 && !g.riding) {
                Controls r;
                r.ride = true;
                g.tick(dt, r);
                check(g.riding, "Mount unlock");
            }
            for (V p : path) {
                for (int i = 0; dist(g.hero.p, p) > .17f && i < 25 && g.hero.quest == q; i++) {
                    Controls c;
                    c.turn = heading(p - g.hero.p) - g.yaw;
                    c.forward = 1;
                    g.tick(dt, c);
                    steps++;
                }
            }
            for (int k = 0; k < 3500 && g.hero.quest == q; k++) {
                Controls c;
                V target = g.objective();
                float d = dist(g.hero.p, target);
                if (objective.kind == Hunt || objective.kind == Boss) {
                    c.turn = heading(target - g.hero.p) - g.yaw;
                    c.forward = d > 2.72f ? 1.f : 0.f;
                    c.skills[0] = true;
                    c.skills[1] = true;
                    c.skills[2] = true;
                    c.skills[3] = g.health < g.maxHP() * .65f;
                    c.potion = g.health < 80;
                } else {
                    c.use = true;
                    if (!g.nearQuest()) {
                        c.turn = heading(target - g.hero.p) - g.yaw;
                        c.forward = 1;
                    }
                }
                g.tick(dt, c);
                steps++;
            }
            log << format(" {:02} {} [{:.1f}, {:.1f}] hp {:.0f}", q + 1, objective.title, g.hero.p.x, g.hero.p.z,
                          g.health)
                << endl;
            check(g.hero.quest > q, format("Quest {} stalled ({:.2f}, {:.2f})", q + 1, g.hero.p.x, g.hero.p.z));
            if (q == 10) {
                flew = g.glide;
                for (int i = 0; i < 320 && !g.grounded; i++) {
                    g.tick(dt, {});
                    steps++;
                }
                check(flew && g.grounded, "Updraft and landing");
            }
        }
        g.save();
        check(g.saved && g.done() && g.alliesCount() == 3, "Campaign completion");
        Adventure restored;
        restored.file = g.file;
        check(restored.load() && restored.hero.job == job && restored.done() &&
                  restored.hero.coins == g.hero.coins && restored.hero.xp == g.hero.xp,
              "Save/load");
        log << format("PASS · {} · all 16 quests and save/reload, {} simulation frames", jobs[job], steps) << endl;
    }
    Adventure a;
    a.testing = true;
    a.init();
    a.hero.quest = 12;
    a.hero.p = land(72, 66);
    a.enemies.back().wind = .1f;
    a.enemies.back().strike = a.enemies.back().p;
    a.health = 150;
    for (int j = 0; j < 12; j++) {
        Controls c;
        c.dash = j == 0;
        a.tick(dt, c);
    }
    check(a.health >= 150, "Dodge invulnerability");
    a.health = 0;
    a.tick(dt, {});
    check(a.health > 0 && dist(a.hero.p, {0, 0, 0}) < 1, "Respawn");
    Controls c;
    c.jump = true;
    a.tick(dt, c);
    a.tick(dt, c);
    check(a.glide, "Glider deployment");
    log << "PASS · dodge, respawn, jump + glide" << endl;
    Adventure arena;
    arena.testing=true;
    arena.world.solids=original.world.solids;
    arena.init();
    arena.hero.quest=12;
    arena.hero.p=land(72,65);
    arena.resetParty();
    for(auto& ally:arena.party) ally.cd=15;
    auto& boss=arena.enemies.back();
    arena.fight(dt);
    check(boss.wind>1.25f&&!boss.comet,"Missing ground slam warning");
    for(int i=0;i<75;i++) arena.fight(dt);
    check(arena.health==210&&boss.wind>0,"Hit before warning expired");
    arena.fight(dt);
    check(arena.health==149&&boss.wind<=0,"Ground slam damage");
    boss.cd=0;
    arena.fight(dt);
    V lock=arena.hero.p;
    check(boss.wind>0&&boss.comet&&dist(boss.strike,lock)<.01f,"Comet did not lock");
    arena.hero.p=land(65,65);
    for(int i=0;i<76;i++)arena.fight(dt);
    check(dist(boss.strike,lock)<.01f && arena.health==149,"Comet followed player after warning");
    boss.cd=0;
    boss.hp=boss.maxhp*.4f;
    arena.fight(dt);
    for(int i=0;i<76;i++)arena.fight(dt);
    check(boss.comet&&arena.health==66,"Enraged comet damage");
    log<<"PASS · slam timing, comet lock and evasion, second-phase damage"<<endl;
    arena.hero.p=land(-11,14)+V{0,12,0};
    arena.grounded=false;
    for(int j=0;j<165&&!arena.grounded;j++) arena.tick(dt,{});
    check(arena.grounded&&arena.world.walkable(arena.hero.p),"Landing inside wall");
    log<<"PASS · safe landing above inn"<<endl;
}
