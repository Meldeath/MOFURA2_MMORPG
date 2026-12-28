#pragma once
#include "SongTour.h"
#include "Adventure.h"
#include "Scenery.h"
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
            if (dist(p, q) > 1.1f || !g.world.walkable(q, .52f))
                continue;
            parent[m] = n;
            open.push(m);
        }
    }
    throw runtime_error(format("Cannot reach quest {} near {}, {}", g.hero.quest, goal.x, goal.z));
}
// The combat preview and automated run share the same controller. No damage or cooldown overrides.
inline Controls drillInput(const Adventure &duel, int n) {
    const auto &boss = duel.enemies.back();
    Controls c;
    c.turn = heading(boss.p - duel.hero.p) - duel.yaw;
    c.forward = duel.hero.job == 0 && dist(boss.p, duel.hero.p) > 2.7f ? 1 : 0;
    c.skills[0] = true;
    c.skills[1] = n % 180 == 0;
    c.skills[2] = n % 390 == 0;
    c.potion = duel.health < 125;
    c.dash = boss.wind > 0 && boss.wind < .19f && dist(duel.hero.p, boss.strike) < boss.blast();
    if (c.dash)
        c.forward = 0;
    return c;
}
inline void verify(Adventure &original, ostream &log) {
    constexpr float dt = 1.f / 60;
    {
        V start = land(6, 17), goal = land(53, 51);
        auto route = original.nav.find(original.world, start, goal);
        bool bridge = false;
        V p = start;
        for (auto next : route) {
            check(original.world.clearWalk(p, next, .26f), "Path intersects scenery or water");
            if (p.x < 28 && next.x >= 28) {
                V crossing = mix(p, next, (28 - p.x) / (next.x - p.x));
                bridge = abs(crossing.z - 32) < 2.6f;
            }
            p = next;
        }
        check(bridge && dist(p, goal) < 2, "River crossing via stone bridge");
        check(!original.world.sight(land(-18, 14) + V{0, 1, 0}, land(-4, 14) + V{0, 1, 0}),
              "Inn must block targeting");
        log << "PASS · bridge navigation and target occlusion" << endl;
        for (V loc : {land(-6.2f, 14), land(28, 32), land(-4, 74), land(41, 45), land(72, 60)}) {
            V focus = loc + V{0, 1.52f, 0};
            for (int j = 0; j < 36; j++)
                for (float pitch : {-.12f, .24f, .58f}) {
                    V ray = dir(j * tau / 36) * cos(pitch) + V{0, sin(pitch), 0};
                    float range = original.world.cameraLimit(focus, ray, 17);
                    V eye = focus + ray * range;
                    check(range > 0 && range <= 17 && !original.world.blocked(eye, .11f) &&
                              eye.y > floorY(eye.x, eye.z) + .18f,
                          "Camera obstruction");
                }
        }
        log << "PASS · 540 camera sweeps at inn, bridge, gate, falls and arena" << endl;
        WalkPlan plan;
        V agent = start;
        for (int j = 0; j < 1200 && dist(agent, goal) > .3f; j++) {
            V waypoint = plan.steer(original.world, original.nav, agent, goal, j * dt);
            V next = agent + flat(waypoint - agent).unit() * min(.12f, dist(agent, waypoint));
            check(original.world.clearWalk(agent, next, .25f), "Party member crossed obstacle");
            agent = land(next.x, next.z);
        }
        check(dist(agent, goal) < .31f, "Party member failed to cross bridge");
        log << "PASS · continuous companion travel to falls without teleportation" << endl;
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
    arena.testing = true;
    arena.world.solids = original.world.solids;
    arena.init();
    arena.hero.quest = 12;
    arena.hero.p = land(72, 65);
    arena.resetParty();
    for (auto &ally : arena.party)
        ally.cd = 15;
    auto &boss = arena.enemies.back();
    arena.fight(dt);
    check(boss.wind > 1.25f && !boss.comet, "Missing ground slam warning");
    for (int i = 0; i < 75; i++)
        arena.fight(dt);
    check(arena.health == 210 && boss.wind > 0, "Hit before warning expired");
    arena.fight(dt);
    check(arena.health == 149 && boss.wind <= 0, "Ground slam damage");
    boss.cd = 0;
    arena.fight(dt);
    V lock = arena.hero.p;
    check(boss.wind > 0 && boss.comet && dist(boss.strike, lock) < .01f, "Comet did not lock");
    arena.hero.p = land(65, 65);
    for (int i = 0; i < 76; i++)
        arena.fight(dt);
    check(dist(boss.strike, lock) < .01f && arena.health == 149, "Comet followed player after warning");
    boss.cd = 0;
    boss.hp = boss.maxhp * .4f;
    arena.fight(dt);
    for (int i = 0; i < 76; i++)
        arena.fight(dt);
    check(boss.comet && arena.health == 66, "Enraged comet damage");
    log << "PASS · slam timing, comet lock and evasion, second-phase damage" << endl;
    arena.hero.p = land(-11, 14) + V{0, 12, 0};
    arena.grounded = false;
    for (int j = 0; j < 165 && !arena.grounded; j++)
        arena.tick(dt, {});
    check(arena.grounded && arena.world.walkable(arena.hero.p), "Landing inside wall");
    log << "PASS · safe landing above inn" << endl;
    for (int job = 0; job < 3; job++) {
        Adventure skills;
        skills.testing = true;
        skills.world.solids = original.world.solids;
        skills.init();
        skills.hero.job = job;
        skills.hero.p = land(-25, 17);
        skills.health = float(skills.maxHP());
        auto &foe = skills.enemies[0];
        float range = dist(foe.p, skills.hero.p);
        skills.cast(1);
        check(skills.target == 0 && skills.mana == 83, "Special lock or mana");
        for (int i = 0; i < 10; i++)
            skills.tick(dt, {});
        check(foe.hp == foe.maxhp, "Damage ahead of animation");
        skills.tick(dt, {});
        check(foe.hp < foe.maxhp && skills.cd[1] > 3.f, "Missed impact");
        if (job == 0)
            check(dist(foe.p, skills.hero.p) < range - 3, "Dash strike");
        if (job == 1)
            check(foe.chill > 2, "Frost not applied");
        skills.cast(1);
        check(skills.mana > 83, "Skill used twice during cooldown");
    }
    log << "PASS · 3 jobs, hit timing, charge, frost, mana and cooldown" << endl;
    {
        auto people = original.town;
        check(people.people.size() == 20, "Village population");
        unsigned visits = 0;
        for (int j = 0; j < 1800; j++) {
            people.step(original.world, original.nav, 1.f / 30, j / 30.f, land(0, 0));
            for (auto &p : people.people)
                check(original.world.walkable(p.p, .25f), "Walker collided with building");
        }
        for (auto &p : people.people) {
            check(p.visits > 0, format("Walker stalled at {:.1f} {:.1f}", p.p.x, p.p.z));
            visits += p.visits;
        }
        log << format("PASS · 20 walkers · {} stops in 60 simulated seconds", visits) << endl;
    }
    {
        Adventure delivery;
        delivery.testing = true;
        delivery.world.solids = original.world.solids;
        delivery.file = "Saved/Validation/delivery.json";
        delivery.init();
        Controls track;
        track.guide = true;
        delivery.tick(dt, track);
        check(delivery.tracking(), "Guide not set");
        Controls trade;
        trade.trade = true;
        for (int i = 0; i < 3; i++) {
            delivery.guide();
            auto pos = delivery.contact().p;
            check(!delivery.trail.empty() && dist(delivery.trail.back(), pos) < 1.2f, "Unreachable shop");
            check(delivery.world.walkable(pos), "Seller inside solid");
            delivery.hero.p = delivery.nav.snap(delivery.world, pos + V{i == 0 ? -1.6f : 1.6f, 0, 0});
            delivery.tick(dt, trade);
            check(delivery.portrait() && delivery.merchant, "Delivery dialog");
            delivery.dismiss();
            check(delivery.hero.delivery == i, "Unconfirmed reward");
            delivery.tick(dt, trade);
            delivery.tick(dt, trade);
            check(delivery.hero.delivery == i + 1 && delivery.hero.quest == 0, "Delivery interfered with story");
            delivery.hero = Profile{};
            check(delivery.load() && delivery.hero.delivery == i + 1, "Delivery progress lost on reload");
        }
        delivery.tick(dt, trade);
        check(delivery.hero.coins == 90 && delivery.hero.bread == 3 && !delivery.tracking() && !delivery.dialog,
              "Duplicated reward");
        check(delivery.festival.active() && delivery.celebrates(), "Festival locked after delivery");
        struct CueCount {
            int rockets = 0, bursts = 0;
            void play(string name, float, float) {
                rockets += name == "rocket";
                bursts += name == "bloom";
            }
        } cues;
        for (int i = 0; i < 1500; i++)
            delivery.festival.advance(.027f, cues, delivery.hero.p);
        check(!delivery.festival.active() && cues.rockets == 18 && cues.bursts == 18,
              "Missing or repeated festival cue");
        delivery.celebrate();
        check(delivery.festival.active() && delivery.hero.bread == 3 && delivery.hero.coins == 90,
              "Replay awarded coins");
        log << "PASS · festival unlock, 18 timed launches and bursts, clean end, replay" << endl;
        delivery.mana = 0;
        delivery.health = 5;
        delivery.eat();
        delivery.eat();
        check(delivery.hero.bread == 2 && delivery.mana == 100 && delivery.health == delivery.maxHP(),
              "Food effect");
        auto old = json::parse(ifstream(delivery.file));
        for (auto key : {"bread", "delivery", "formation", "tracking"})
            old.erase(key);
        ofstream(delivery.file) << old.dump();
        check(delivery.load() && delivery.hero.delivery == 0 && delivery.hero.formation == 0 &&
                  !delivery.tracking(),
              "Legacy save");
        log << "PASS · 3 deliveries, cancel, reward, food, save/resume and legacy defaults" << endl;
    }
    {
        Adventure team;
        team.testing = true;
        team.world.solids = original.world.solids;
        team.init();
        team.hero.quest = 12;
        team.hero.p = land(13, 32);
        team.face = team.yaw = pi * .5f;
        team.resetParty();
        Controls ride;
        ride.ride = true;
        team.tick(dt, ride);
        for (int i = 0; i < 168; i++) {
            Controls c;
            c.forward = 1;
            team.tick(dt, c);
            for (auto &f : team.party)
                check(f.mounted && team.world.walkable(f.p, .24f), "Mounted party collision");
        }
        for (auto &f : team.party)
            check(f.p.x > 34, "Party failed to cross together");
        team.hero.p = land(72, 65);
        team.riding = false;
        team.face = team.yaw = 0;
        team.resetParty();
        for (int i = 0; i < 3; i++)
            team.party[i].p = land(71.f + i, 68);
        team.target = int(team.enemies.size()) - 1;
        Controls mode;
        mode.order = true;
        team.tick(dt, mode);
        check(team.hero.formation == 1 && team.enemies.back().wind > 0, "Focus order");
        for (int i = 0; i < 76; i++)
            team.tick(dt, {});
        for (auto &f : team.party)
            check(f.hp == 100, "Ally did not leave the slam");
        team.tick(dt, mode);
        float hp = team.enemies.back().hp;
        for (int i = 0; i < 90; i++)
            team.tick(dt, {});
        check(team.hero.formation == 2 && team.enemies.back().hp == hp, "Attacking during regroup");
        team.tick(dt, mode);
        check(team.hero.formation == 0, "Orders not cycling");
        log << "PASS · mounted bridge crossing, 3 party orders, AI slam evasion and regroup" << endl;
    }
    {
        Adventure a;
        a.testing = true;
        a.world.solids = original.world.solids;
        a.init();
        auto setup = [&](float distance, int job) {
            a.resetCombat();
            a.hero.job = job;
            a.hero.quest = 12;
            a.hero.formation = 2;
            a.hero.p = land(72, 69 - distance);
            a.face = a.yaw = 0;
            a.health = float(a.maxHP());
            a.mana = 40;
            a.resetParty();
            a.target = int(a.enemies.size()) - 1;
            auto &boss = a.enemies.back();
            boss = Enemy(land(72, 69), 2);
            boss.cd = 20;
            a.dodge = a.attack = a.evade = 0;
            for (auto &c : a.cd)
                c = 0;
        };
        auto &boss = a.enemies.back();
        for (int job = 0; job < 3; job++) {
            setup(3.f, job);
            float prior = 0;
            for (int hit = 1; hit <= 3; hit++) {
                float hp = boss.hp;
                a.cast(0);
                for (int i = 0; i < 34; i++)
                    a.tick(dt, {});
                check(a.chain == hit && hp - boss.hp > prior, "Incorrect chain damage");
                prior = hp - boss.hp;
            }
            for (int i = 0; i < 81; i++)
                a.tick(dt, {});
            check(a.chain == 0, "Chain failed to expire");
        }
        for (int fps : {30, 60, 120}) {
            setup(14.f, 2);
            a.cast(0);
            float expected = a.strike.duration;
            int frames = 0;
            for (; frames < fps && boss.hp == boss.maxhp; frames++)
                a.tick(1.f / fps, {});
            check(expected > .25f && float(frames) / fps >= expected - .001f &&
                      float(frames) / fps < expected + 1.01f / fps,
                  "Flight time");
        }
        log << "PASS · increasing 3-hit damage for each class, chain reset, ranged timing at 30/60/120 Hz" << endl;
        for (float warning : {.12f, .27f}) {
            setup(3.f, 1);
            boss.wind = warning;
            boss.strike = boss.p;
            Controls c;
            c.dash = true;
            a.tick(dt, c);
            for (int j = 0; j < 24; j++)
                a.tick(dt, {});
            bool timed = warning < .22f;
            check(a.health == a.maxHP() && (a.counter > 0) == timed, "Perfect evasion window");
            check((a.mana > 60) == timed, "Perfect evasion mana");
            a.cast(0);
            for (int j = 0; j < 34; j++)
                a.tick(dt, {});
            check(a.counter == 0 && boss.maxhp - boss.hp == (timed ? 44 : 27),
                  "Counter multiplier or consumption");
        }
        setup(3.f, 0);
        a.hero.formation = 0;
        a.tick(dt, {});
        check(a.support[1].foe >= 0 && boss.hp == boss.maxhp, "Companion fired without flight");
        for (int i = 0; i < 9; i++)
            a.tick(dt, {});
        check(boss.hp == boss.maxhp, "Early companion damage");
        for (int i = 0; i < 6; i++)
            a.tick(dt, {});
        check(boss.hp < boss.maxhp, "Missing companion impact");
        a.travel(land(0, 0));
        check(a.chain == 0 && a.counter == 0 && a.strike.foe < 0 && a.support[1].foe < 0, "Travel reset");
        log << "PASS · perfect and early dodge, mana, one-use counter, companion timing and travel reset" << endl;
    }
    {
        Adventure duel;
        duel.testing = true;
        duel.world.solids = original.world.solids;
        duel.init();
        duel.file = "Saved/Validation/trial-control.json";
        duel.hero.coins = 94;
        duel.hero.quest = 6;
        duel.save();
        auto saved = json::parse(ifstream(duel.file));
        for (int job = 0; job < 3; job++) {
            duel.hero = Profile{};
            duel.hero.job = job;
            duel.setTrial(true);
            for (int n = 0; n < 2400 && !duel.trial.result; n++) {
                auto &boss = duel.enemies.back();
                duel.tick(dt, drillInput(duel, n));
                check(dist(duel.hero.p, boss.home) < 12.62f, "Training boundary");
            }
            check(duel.trial.result == 1 && duel.trial.damage > 0 && duel.trial.finishers > 0, "Trial clear");
            log << format("PASS · {} training clear · {:.2f}s, {} finishers, {} perfect", jobs[job],
                          duel.trial.time, duel.trial.finishers, duel.trial.perfect)
                << endl;
            duel.save();
            duel.setTrial(true);
            check(duel.trial.result == 0 && duel.trial.damage == 0 && duel.trial.time == 0, "Trial retry");
            duel.health = 0;
            duel.tick(dt, {});
            check(duel.trial.result == -1, "Trial loss");
            duel.setTrial(false);
            check(duel.hero.quest == 0 && duel.hero.job == job && duel.hero.coins == 0 && !duel.trial.active,
                  "Trial selection");
            check(json::parse(ifstream(duel.file)) == saved, "Trial modified save");
        }
        log << "PASS · training victory, defeat, retry, selection restore and save isolation" << endl;
    }
}

inline void verifyHalls(Adventure &base, ostream &log) {
    Adventure g;
    g.world.solids = base.world.solids;
    g.testing = true;
    g.file = "Saved/Validation/SongRoute.json";
    g.init();
    constexpr float dt = 1.f / 30;
    for (auto id : {Hall::Inn, Hall::Observatory}) {
        check(g.world.walkable(entrance(id)), "Blocked door");
        Halls hall;
        hall.id = id;
        for (int i = 0; i < 36; i++) {
            Halls h = hall;
            h.move(dir(i * tau / 36) * 35.f);
            check(h.clear(h.at), "Crossed a wall");
            for (float tilt : {-.53f, .1f, .83f, 1.12f}) {
                Scene s{};
                float d = -1;
                h.camera(s, d, 1, i * tau / 36 + pi, tilt, 6.3f, 54, 1600, 900, false);
                check(d > .086f && h.clear(s.pos(), .12f), "Indoor camera through geometry");
            }
        }
    }
    log << "PASS · 72 indoor collision rays, 288 camera sweeps" << endl;
    Controls door{}, action{}, again{}, wrong{};
    door.hall = action.use = again.jump = true;
    wrong.tone = 4;
    g.hero.p = entrance(Hall::Observatory);
    g.tick(dt, door);
    g.room.at.z = -1;
    g.tick(dt, action);
    check(!g.room.playing, "Observatory bypass");
    g.tick(dt, door);
    g.hero = {};
    g.clock = 0;
    g.yaw = 0;
    g.health = 17;
    g.mana = 14;
    g.party[0].hp = 0;
    SongTour demo;
    Profile resume;
    for (int i = 0; i < SongTour::frames; i++) {
        demo.frame(g, i, log);
        if (i == 55 || i == 375) {
            g.guide();
            check(!g.trail.empty() && dist(g.trail.back(), entrance(g.destination())) < 1.2f, "Hall directions");
        }
        if (i == 311) {
            check(g.health == g.maxHP() && g.mana == 100 && g.party[0].hp == 100, "Rest");
            check(g.readProfile(g.file, resume) && resume.song == 1 && resume.seeking &&
                      dist(resume.p, entrance(Hall::Inn)) < 2.54f,
                  "Hearth save");
        }
        if (i == 994) {
            check(g.readProfile(g.file, resume) && resume.song == 2 && resume.whale &&
                      dist(resume.p, entrance(Hall::Observatory)) < 2.54f,
                  "Song save");
        }
    }
    g.hero.p = entrance(Hall::Observatory);
    g.tick(dt, door);
    g.room.at.z = -1.2f;
    g.tick(dt, action);
    g.tick(dt, wrong);
    check(g.room.wrong == 0 && g.room.listening(), "Early note accepted");
    for (int n = 0; n < 84; n++)
        g.tick(dt, {});
    g.tick(dt, wrong);
    check(g.room.wrong > 0 && g.room.played == 0, "Wrong note handling");
    g.tick(dt, again);
    check(g.room.listening(), "Music replay");
    for (int n = 0; n < 87; n++)
        g.tick(dt, {});
    for (int key : melody) {
        Controls press;
        press.tone = key;
        g.tick(dt, press);
    }
    check(!g.room.playing && g.hero.coins == 75 && !g.room.earned, "Repeated song reward");
    g.tick(dt, door);
    g.hero.whale = false;
    g.save();
    check(g.readProfile(g.file, resume) && resume.song == 2 && !resume.whale, "Whale toggle save");
    auto old = json::parse(ifstream(g.file));
    for (auto k : {"song", "seeking", "whale"})
        old.erase(k);
    ofstream(g.file) << old.dump();
    check(g.readProfile(g.file, resume) && resume.song == 0 && !resume.whale && !resume.seeking,
          "Pre-song profile");
    old["song"] = 3;
    ofstream(g.file) << old.dump();
    check(!g.readProfile(g.file, resume), "Invalid song state");
    log << "PASS · locked instrument, rest, legacy and indoor saves, invalid notes, replay and one-time reward"
        << endl;
}

inline void verifyPortraits(ostream &report) {
    auto wide = syllablePose("아", .188f), narrow = syllablePose("이", .188f), round = syllablePose("우", .188f);
    check(wide.open > .68f && wide.open > narrow.open && round.roundness > .72f && wide.roundness == 0,
          "Hangul vowel shape");
    check(syllableSample("마", .132f).open == 0 && syllablePose("아,아", .345f).open == 0,
          "Labial and punctuation");
    int count = 0;
    auto verify = [&](string_view line) {
        int active = 0;
        float peak = 0;
        for (int f = 0; f < 720; f++) {
            auto p = syllablePose(line, f / 60.f);
            check(p.open >= 0 && p.open <= 1 && p.width > 0 && p.width < 1 && p.roundness <= 1.001f,
                  "Facial range");
            peak = max(peak, p.open);
            active += p.open > .1f;
        }
        check(active > 38 && peak > .65f && syllablePose(line, 12).open == 0, "Dialogue rest pose");
        count++;
    };
    for (auto &q : quests)
        if (q.kind == Talk)
            verify(q.line);
    for (auto &a : contacts)
        verify(a.speech);
    Profile profile;
    json legacy = profile;
    legacy.erase("style");
    check(legacy.get<Profile>().style == Appearance{}, "Old style fallback");
    int variants = 0;
    for (int c = 0; c < 4; c++)
        for (int h = 0; h < 8; h++)
            for (int eye = 0; eye < 6; eye++)
                for (bool circlet : {false, true}) {
                    profile.style = {c, h, eye, circlet};
                    auto p = json(profile).get<Profile>();
                    check(p.style == profile.style && p.style.valid(), "Cosmetic roundtrip");
                    variants++;
                }
    check(!Appearance{-1, 2, 1, false}.valid() && !Appearance{1, 8, 1, true}.valid() &&
              !Appearance{0, 0, 6, true}.valid(),
          "Out of range appearance");
    report << format("PASS · {} lines, syllable cues, pauses, rest, {} appearance combinations and old profiles",
                     count, variants)
           << endl;
}

inline void verifyGarden(Adventure &base, ostream &log) {
    Adventure g;
    g.world.solids = base.world.solids;
    g.testing = true;
    g.file = "Saved/Validation/Garden.json";
    g.init();
    constexpr float dt = 1.f / 30;
    Controls guide{}, use{};
    guide.garden = use.use = true;
    auto walk = [&](V end, bool follow) {
        vector<V> route;
        if (follow) {
            g.guide();
            route = g.trail;
        } else
            route = g.nav.find(g.world, g.hero.p, end);
        check(!route.empty() && dist(route.back(), end) < .7f, "No garden route");
        int frames = 0;
        for (V p : route) {
            while (dist(g.hero.p, p) > .19f && frames < 1800) {
                Controls c{};
                c.turn = heading(p - g.hero.p) - g.yaw;
                c.forward = 1;
                g.tick(dt, c);
                ++frames;
            }
            check(frames < 1800, format("Walk blocked from {:.2f}, {:.2f} toward {:.2f}, {:.2f}", g.hero.p.x,
                                        g.hero.p.z, p.x, p.z));
        }
        check(dist(g.hero.p, end) < .84f && g.hero.quest == 0, "Garden destination");
        log << format("Garden walk · {} frames to {:.2f}, {:.2f}", frames, g.hero.p.x, g.hero.p.z) << endl;
    };
    Profile resume;
    g.tick(dt, guide);
    check(g.hero.gardenGuide, "Missing guide");
    for (int k = 0; k < 3; k++) {
        walk(lunar::goal(g.hero.mirrors), true);
        check(g.shrine() == k, "Mirror interaction range");
        for (int t = 1; t <= lunar::target(k); t++) {
            g.tick(dt, use);
            g.tick(dt, use);
            check(lunar::digit(g.hero.mirrors, k) == t, "Mirror did not debounce");
            check(g.readProfile(g.file, resume) && resume.mirrors == g.hero.mirrors &&
                      resume.gardenGuide == g.hero.gardenGuide,
                  "Mirror save");
            for (int f = 0; f < 14; f++)
                g.tick(dt, {});
        }
        g.tick(dt, use);
        check(lunar::count(g.hero.mirrors) == k + 1 && g.hero.coins == (k == 2 ? 90 : 0),
              "Mirror lock or duplicate reward");
    }
    check(!g.hero.gardenGuide && g.load() && g.hero.mirrors == lunar::finish, "Garden reload");
    g.tick(dt, guide);
    walk(lunar::goal(g.hero.mirrors), true);
    check(g.shrine() == 3, "Island access");
    g.tick(dt, use);
    check(g.lunarMotion.awakening < .08f && g.hero.coins == 90, "Garden replay");
    walk(land(0, 0), false);
    check(g.world.walkable(lunar::arrival), "Garden waypoint blocked");
    g.travel(lunar::arrival);
    check(g.load() && dist(g.hero.p, lunar::arrival) < .1f && g.hero.coins == 90, "Travel and restored reward");
    auto data = json::parse(ifstream(g.file));
    data.erase("mirrors");
    data.erase("gardenGuide");
    ofstream(g.file) << data.dump();
    check(g.readProfile(g.file, resume) && resume.mirrors == 0 && !resume.gardenGuide, "Legacy mirror profile");
    for (int invalid : {-1, 12, 32, 64}) {
        data["mirrors"] = invalid;
        ofstream(g.file) << data.dump();
        check(!g.readProfile(g.file, resume), "Invalid mirror profile accepted");
    }
    g.save();
    log << "PASS · village, three mirrors and island on foot, return, fast travel, six saved turns, old saves, "
           "replay and one reward"
        << endl;
}

inline void verifyWinter(Adventure &g, ostream &log) {
    Weather frost;
    frost.kind = Weather::Rain;
    frost.toggleWinter();
    check(frost.winter && frost.kind == Weather::Auto, "Season switch");
    for (int j = 0; j < 1260; j++) {
        auto level = Weather::snow(j / 30.f);
        check(level.x >= 0 && level.x <= 1 && level.y >= 0 && level.y <= 1 && level.z == 0,
              "Invalid snow strength");
    }
    frost.cycle();
    frost.cycle();
    frost.tick(2, g.sound);
    check(frost.level.y == 1 && frost.distant == 0, "Thunder in snow");
    Scene indoors{};
    indoors.frame.w = 1;
    Meshes empty;
    frost.submit(indoors, empty);
    check(!indoors.winter.x && empty.batches.empty(), "Snow entered a hall");
    frost.cycle();
    frost.tick(2, g.sound);
    check(frost.level.length() == 0, "Winter clearing");
    frost.toggleWinter();
    check(frost.kind == Weather::Rain && !frost.winter, "Restored rain selection");
    solstice::Tracks prints;
    prints.active = true;
    for (int j = 0; j < 40; j++)
        prints.update(.055f, land(0, .4f * j), land(0, .4f * (j + 1)), true);
    check(prints.count >= 17 && prints.marks[0].foot.x * prints.marks[1].foot.x < 0, "Footprint spacing");
    Scene scene{};
    scene.winter.x = 1;
    prints.apply(scene);
    check(scene.winter.w == prints.count, "Missing boot prints");
    prints.update(11, {}, land(0, 0), false);
    prints.apply(scene);
    check(scene.tracks[0].w > 0 && scene.tracks[0].w < 1, "Tracks fade in snow");
    prints.update(4, {}, land(0, 0), false);
    prints.apply(scene);
    check(scene.winter.w == 0, "Tracks not filled");
    log << "PASS · winter weather isolation, no indoor snowfall, clear sky, alternating footprints and 15 s fade"
        << endl;
}

inline void verifyFlight(Adventure &g, ostream &log) {
    LandscapeTour::Flight flight;
    flight.ready = true;
    flight.eye = land(0, 0) + V{0, 3, 0};
    for (int j = 0; j < 360; j++)
        flight.move(g.world, {0, -1, 0}, 0, true, 1.f / 60);
    check(abs(flight.eye.y - floorY(0, 0) - .35f) < .01f, "Flight floor");
    flight.velocity = {};
    flight.eye = land(-6, 14) + V{0, 1, 0};
    for (int j = 0; j < 90; j++)
        flight.move(g.world, {-1, 0, 0}, 0, true, .05f);
    check(flight.eye.x > -10 && !g.world.blocked(flight.eye, .205f), "Camera through inn");
    flight.velocity = {};
    for (int j = 0; j < 240; j++)
        flight.move(g.world, {0, 1, 0}, 0, true, .05f);
    check(flight.eye.y == 43, "Flight ceiling");
    for (V input : {V{0, 0, 1}, V{1, 0, 0}, V{0, 0, -1}, V{-1, 0, 0}})
        for (int j = 0; j < 450; j++) {
            flight.move(g.world, input, 0, true, .05f);
            V e = flight.eye;
            check(e.x >= -63 && e.x <= 93 && e.z >= -36 && e.z <= 129, "Scenery bounds");
        }
    log << "PASS · free camera bounds, ceiling, terrain and inn collision" << endl;
}

inline void verifyDirector(Adventure &g, ostream &log) {
    using namespace cinema;
    auto demo = example(g.world);
    Sequence restored;
    fs::path path = "Saved/Validation/DirectorRound.json";
    check(demo.length() == 30 && demo.save(path) && restored.load(path, g.world) &&
              json(restored.marks) == json(demo.marks),
          "Camera path persistence");
    int index = 0;
    for (int frame = 0; frame < 900; frame++) {
        Pose p = restored.sample(frame / 30.f, index);
        check(index / 2 == frame / 180 && !g.world.blocked(p.p, .18f) && p.p.y > field(p.p.x, p.p.z) + .25f,
              "Showcase path collision");
    }
    Sequence clip;
    clip.marks = {demo.marks[0], demo.marks[1]};
    clip.marks[0].yaw = pi - .1f;
    clip.marks[1].yaw = -pi + .1f;
    check(clip.prepare(g.world) && !clip.hard[0] && abs(abs(clip.sample(2.5f, index).yaw) - pi) < .001f,
          "Shortest yaw");
    clip.marks[0].cut = true;
    check(clip.prepare(g.world) && clip.hard[0] && (clip.sample(4.9f, index).p - clip.marks[0].p).length() < .001f,
          "Manual cut");
    clip.marks[0].cut = false;
    clip.marks[1].snow = true;
    check(clip.prepare(g.world) && clip.hard[0], "Season transition");
    clip.marks[1].snow = false;
    clip.marks[0].p = land(-6, 14) + V{0, 1, 0};
    clip.marks[1].p = land(-19, 14) + V{0, 1, 0};
    check(clip.prepare(g.world) && clip.hard[0], "Inn transition");
    for (int k = 0; k < 5; k++) {
        json bad = {{"version", 1}, {"marks", demo.marks}};
        if (k == 0)
            bad["marks"][0]["seconds"] = 0;
        if (k == 1)
            bad["marks"][0]["position"][1] = -100;
        if (k == 2)
            bad["marks"][0]["seconds"] = 4.5;
        if (k == 3)
            bad["marks"] = vector<Pose>(17, demo.marks[0]);
        ofstream(path) << (k == 4 ? "{" : bad.dump());
        check(!restored.load(path, g.world) && json(restored.marks) == json(demo.marks), "Malformed camera path");
    }
    Director d;
    d.path = path;
    d.protectedFile = true;
    d.current = demo.marks[0];
    d.edit(g.world, 0);
    check(!d.seq.count() && fs::file_size(path) == 1, "Corrupt file protection");
    d.protectedFile = false;
    d.edit(g.world, 0);
    d.edit(g.world, 5);
    d.current = demo.marks[2];
    d.edit(g.world, 4);
    check(d.seq.count() == 1 && d.seq.marks[0].duration == 6 && d.seq.marks[0].p.x == d.current.p.x,
          "Replace mark");
    log << "PASS · 900 samples, reload, malformed path protection, yaw, cuts, collisions and replace" << endl;
}

inline void verifyHarbor(Adventure &base, ostream &log) {
    Adventure g;
    g.testing = true;
    g.file = "Saved/Validation/StarwindWalk.json";
    g.world.solids = base.world.solids;
    g.init();
    int frames = 0;
    for (V end : {land(46, 32), land(68, 32), aerie::arrival, aerie::dock}) {
        auto route = g.nav.find(g.world, g.hero.p, end);
        check(!route.empty(), "No route to the airship");
        for (V p : route) {
            while (dist(g.hero.p, p) > .19f && frames < 2100) {
                Controls c{};
                c.forward = 1;
                c.turn = heading(p - g.hero.p) - g.yaw;
                g.tick(1.f / 30, c);
                frames++;
            }
        }
        check(dist(g.hero.p, end) < .76f && frames < 2100,
              format("Blocked on route to port {:.1f} {:.1f}", g.hero.p.x, g.hero.p.z));
    }
    check(g.zone() == "별바람 비행항", "Port name");
    log << "PASS · walk to Starwind via the bridge and east road in " << frames << " frames" << endl;
    for (bool winter : {false, true}) {
        auto path = cinema::Sequence::airship(winter);
        auto file = winter ? "Saved/Validation/StarwindWinter.json" : "Saved/Validation/Starwind.json";
        cinema::Sequence restored;
        check(path.save(file) && !restored.load(file, g.world) && restored.load(file, g.world, true) &&
                  restored.voyage && restored.length() == 36,
              "Flight export snapshot");
        V before{};
        for (int frame = 0; frame < 1080; frame++) {
            float t = frame / 30.f;
            auto ship = aerie::at(t);
            int j = 0;
            auto p = restored.sample(t, j);
            check(j == frame / 180 && p.snow == winter && p.p.y > max(0.f, field(p.p.x, p.p.z)) + .32f &&
                      !g.world.blocked(p.p, .27f),
                  format("Camera blocked on flight {}", frame));
            if (frame % 180 != 0)
                check((p.p - before).length() < 1.1f, "Airship camera discontinuity");
            before = p.p;
            for (float z : {-6.f, 0.f, 6.f}) {
                V hull = point({0, z == 0 ? -1.93f : -.25f, z}, ship.matrix());
                check(hull.y > field(hull.x, hull.z) + 1.9f && !g.world.blocked(hull, 1.75f),
                      format("Keel obstruction {}", frame));
            }
        }
    }
    check((aerie::at(0).p - aerie::at(36).p).length() < .001f, "Airship route loop");
    log << "PASS · 2160 summer and winter flight frames, keel clearance, motion and route snapshots" << endl;
}

inline void verifyPilot(Adventure &g, ostream &log) {
    using aerie::Pilot;
    Pilot p;
    p.start(g.world, true);
    p.castOff();
    for (int i = 0; i < 300; i++)
        p.advance(1.f / 90, {});
    check(p.stage == Pilot::Roaming && p.ship.p.y > 25, "Vertical launch");
    for (int i = 0; i < 75; i++)
        p.advance(1.f / 60, {1, .72f, 1, true, false});
    check(p.ship.yaw > .85f && p.ship.roll < -.04f && p.velocity > 15 && p.ship.p.y > 30 && !p.assisted,
          "Manual controls");
    for (int i = 0; i < 100; i++)
        p.advance(1.f / 60, {-1, 0, -1});
    check(p.velocity < .02f && p.ship.p.y >= p.air.floor(p.ship.p), "Braking and altitude");
    p.landNow();
    for (int i = 0; i < 640; i++)
        p.advance(1.f / 60, {});
    check(p.stage == Pilot::Complete && !p.done() && dist(p.ship.p, aerie::dock) < .02f, "Early recall");
    log << "PASS · manual ascent, turn, pitch, thrust, brake, altitude and early landing" << endl;
    for (int hz : {30, 60, 144}) {
        p.reset();
        for (int i = 0; i < 45 * hz; i++) {
            int previous = p.passed;
            p.example(1.f / hz);
            auto q = p.camera(.18f, Weather{});
            check(!g.world.blocked(q.p, .24f) && q.p.y > max(0.f, field(q.p.x, q.p.z)) + .42f,
                  format("Pilot camera {} {}", hz, i));
            check(!g.world.blocked(p.ship.p, .8f), "Airship collision");
            if (p.passed != previous)
                log << "Gate " << p.passed << " · " << p.time << endl;
            if (p.stage == Pilot::Complete)
                break;
        }
        log << "Landing " << hz << " Hz · " << p.time << " s · " << p.passed << " gates · " << p.run << " s"
            << endl;
        check(p.done() && p.assisted && p.stage == Pilot::Complete && p.time < 36, "Pilot course timings");
    }
    check(p.records.record(27, false) && p.records.record(23, true) && !p.records.record(28, false) &&
              p.records.record(26, false),
          "Best times");
    auto saved = json::parse(ifstream(p.records.path));
    check(saved.at("manual") == 26 && saved.at("guided") == 23, "Separate records");
    log << "PASS · six gates at 30, 60 and 144 Hz, two independent records" << endl;
    aerie::FlightTape record;
    p.reset();
    p.castOff();
    Weather snow;
    snow.toggleWinter();
    for (int i = 0; i < 65 * 60; i++) {
        p.advance(1.f / 60.f, {1, .34f, .1f, false, false}, false);
        record.capture(p, p.camera(-1.43f, snow));
    }
    check(record.frames.size() == 1800 && abs(record.frames.front().time - 5.f) < .1f, "Rolling flight window");
    p.frozen = true;
    float end = record.frames.back().time;
    for (int i = 0; i < 30; i++) {
        p.advance(.05f, {});
        record.capture(p, p.camera(.18f, Weather{}));
    }
    check(end == record.frames.back().time, "Record ignored pause");
    fs::path file = "Saved/Validation/Test.flight.json";
    check(record.save(file, true), "Replay file");
    aerie::FlightTape copy;
    copy.load(file);
    for (int i = 0; i < 1800; i++) {
        copy.apply(i, p);
        auto &f = record.frames[i];
        check((p.ship.p - f.ship.p).length() < .0001f && copy.lens.snow && abs(copy.lens.sun + 1.43f) < .0001f &&
                  (copy.lens.p - f.lens.p).length() < .0001f,
              "Replay data");
    }
    bool rejected = false;
    try {
        copy.load(p.records.path);
    } catch (...) {
        rejected = true;
    }
    check(rejected && copy.frames.size() == 1800, "Invalid flight file");
    log << "PASS · 65 seconds resampled to 1800 frames, pause, replay, malformed file" << endl;
}

inline void verifySkiff(const Adventure &g, ostream &report) {
    using namespace water;
    for (int hz : {30, 60, 144}) {
        Skiff s;
        s.reset();
        Weather w;
        RiverTape tape;
        for (int i = 0; i < hz * 36; i++) {
            s.example(1.f / hz);
            auto eye = s.camera(w);
            check(eye.valid(g.world), format("Boat camera at {} Hz, frame {} ({:.2f}, {:.2f}, {:.2f})", hz, i,
                                             eye.p.x, eye.p.y, eye.p.z));
            if (abs(eye.p.z - 32) < 3.6f)
                check(abs(eye.p.x - 29) < 1.32f && eye.p.y < 2.27f, "Arch camera clearance");
            if (hz == 60)
                tape.capture(s, eye);
        }
        check(s.done() && s.z > 52, format("Guidance {} Hz marks {} z {:.2f}", hz, s.caught, s.z));
        if (hz != 60)
            continue;
        const string path = "Saved/Validation/skiff-test.river.json";
        check(tape.frames.size() >= 1079 && tape.save(path, true), "Boat recording");
        RiverTape copy;
        copy.load(path, g.world);
        Skiff replay;
        replay.reset();
        for (int j = 0; j < int(copy.frames.size()); j++)
            copy.apply(j, replay);
        check(replay.done() && dist(s.pos(), replay.pos()) < .05f, "Boat replay");
        s.frozen = true;
        auto t = s.time;
        s.advance(1, -1, -1, true, false);
        tape.capture(s, s.camera(w));
        check(s.time == t && tape.frames.size() == copy.frames.size(), "Boat pause");
        s.frozen = false;
        for (int i = 0; i < 31 * hz; i++) {
            s.advance(1.f / hz, -1, -1, false, false);
            tape.capture(s, s.camera(w));
        }
        check(tape.frames.size() == 1800 && s.z < -15, "Boat reverse and last minute");
        ofstream(path) << R"({"version":1,"fps":30,"frames":[[0,0]]})";
        bool refused = false;
        try {
            copy.load(path, g.world);
        } catch (const exception &) {
            refused = true;
        }
        check(refused, "Damaged river film");
    }
    for (int side : {-1, 1}) {
        Skiff s;
        s.reset();
        Weather w;
        for (int i = 0; i < 46 * 60; i++) {
            s.advance(1.f / 60, i < 15 * 60 ? 1.f : -1.f, float(side), true, false);
            check(field(s.pos().x, s.z) < -.36f, format("Shallows at {:.2f} {:.2f}", s.pos().x, s.z));
            for (V v : array<V, 4>{
                     {{0, .85f, 2.04f}, {-1.052f, .24f, -.71f}, {1.052f, .24f, -.71f}, {0, .23f, -1.81f}}}) {
                V q = point(v, s.frame());
                check(field(q.x, q.z) < -.02f && (abs(q.z - 32) > 3.23f || abs(q.x - 29) < 1.98f),
                      format("Hull clearance {:.2f} {:.2f}", q.x, q.z));
            }
            for (int k = 0; k < 3; k++) {
                s.view = k;
                auto q = s.camera(w);
                check(q.valid(g.world), format("Bank camera {} {} at {:.2f} {:.2f}", side, k, q.p.x, q.p.z));
            }
        }
    }
    report << "PASS · River at 30/60/144Hz, 6 lamps, hull, arch, reverse, pause, replay and 60s limit" << endl;
}

inline void verifyVault(const Adventure &g, ostream &report) {
    using namespace water;
    for (int hz : {30, 60, 144}) {
        Skiff s;
        s.reset(true);
        Weather w;
        RiverTape tape;
        for (int i = 0; i < hz * 36; i++) {
            s.example(1.f / hz);
            auto eye = s.camera(w);
            check(vault::cameraClear(eye), format("Cave camera {}Hz at {:.3f}", hz, s.z));
            if (hz == 60)
                tape.capture(s, eye);
        }
        check(s.done() && s.z > 116, format("Vault {}Hz seals {} z {:.2f}", hz, s.caught, s.z));
        if (hz != 60)
            continue;
        const string path = "Saved/Validation/vault-test.river.json";
        check(tape.frames.size() >= 1079 && tape.save(path, true), "Cave snapshot");
        RiverTape copy;
        copy.load(path, g.world);
        Skiff replay;
        replay.reset();
        for (int i = 0; i < int(copy.frames.size()); ++i) {
            copy.apply(i, replay);
            check(replay.cavern && abs(replay.z - tape.frames[i].state.z) < .001f &&
                      replay.caught == tape.frames[i].state.caught,
                  "Cave replay position");
        }
        check(replay.done() && dist(replay.pos(), s.pos()) < .04f, "Cave playback");
    }
    report << "PASS · Grotto at 30/60/144 Hz, 3 locks, orrery and replay" << endl;
    for (float side : {-1.f, 1.f}) {
        Skiff s;
        s.reset(true);
        Weather w;
        auto inspect = [&]() {
            for (int k = 0; k < 3; k++) {
                s.view = k;
                for (float zoom : {-.86f, 1.35f}) {
                    s.zoom = zoom;
                    auto q = s.camera(w);
                    check(vault::cameraClear(q), format("Cave sight line {} {:.2f} z {:.2f}", k, q.p.x, q.p.z));
                }
            }
            for (V v : array<V, 4>{
                     {{0, .87f, 2.026f}, {-1.03f, .24f, -.71f}, {1.03f, .24f, -.71f}, {0, .33f, -1.81f}}}) {
                V p = point(v, s.frame());
                check(abs(p.x - vault::center(p.z)) < vault::width(p.z) - 1.58f,
                      format("Cave wall at {:.2f}", p.z));
                for (float gate : vault::gates)
                    if (abs(p.z - gate) < 1)
                        check(abs(p.x - vault::center(gate)) < 3.13f, format("Cave arch at {:.2f}", p.z));
            }
        };
        for (int gate = 0; gate < 3; gate++) {
            for (int i = 0; i < 300; i++) {
                vault::advance(s, 1.f / 60, 1, side, true, false, false);
                inspect();
            }
            check(abs(s.z - vault::gates[gate] + 3.2f) < .02f && s.caught == gate, "Closed lock");
            float z = s.z;
            for (int i = 0; i < 88; i++) {
                vault::advance(s, 1.f / 60, 1, side, true, false, i == 0);
                check(s.z == z && s.caught == gate + 1, "Crossed before gate opening");
            }
        }
        for (int i = 0; i < 255; i++) {
            vault::advance(s, 1.f / 60, 1, side, true, false, false);
            inspect();
        }
        check(s.done(), "Manual orrery");
        for (int i = 0; i < 1560; i++) {
            vault::advance(s, 1.f / 60, -1, -side, true, false, false);
            inspect();
        }
        check(abs(s.z - vault::entry) < .001f && s.done(), "Reverse through opened gates");
    }
    report << "PASS · Manual pulses, barriers at boost, reverse passage and all zoom limits" << endl;
}

inline void verifyOrrery(const Adventure &g, ostream &report) {
    using namespace water;
    for (int hz : {30, 60, 144}) {
        Skiff a;
        a.reset(true);
        a.openChart();
        RiverTape tape;
        Weather w;
        int events = 0;
        for (int i = 0; i < hz * 36; ++i) {
            auto before = a.chart;
            a.example(1.f / hz);
            orrery::effects(before, a.chart, [&](const char *clip, float gain, float rate) {
                check(g.sound.clips.contains(clip) && gain > 0 && rate > 0, "Orrery effects");
                ++events;
            });
            auto q = a.camera(w);
            check(orrery::safe(q), format("Orrery camera {} Hz {:.2f}", hz, a.time));
            if (hz == 60)
                tape.capture(a, q);
        }
        check(a.chart.complete() && a.chart.marks == orrery::target && a.chart.win > 20 && events == 17,
              "Automatic star alignment");
        if (hz != 60)
            continue;
        auto n = tape.frames.size();
        a.frozen = true;
        float age = a.time;
        a.turnChart(1, {});
        tape.capture(a, a.camera(w));
        check(a.time == age && tape.frames.size() == n, "Chart pause");
        string path = "Saved/Validation/chart-test.river.json";
        check(n >= 1079 && tape.save(path, true), "Save orrery");
        RiverTape copy;
        copy.load(path, g.world);
        Skiff other;
        other.reset();
        for (int j = 0; j < int(n); ++j) {
            copy.apply(j, other);
            auto &frame = tape.frames[j];
            check(other.chart.active && other.chart.pack() == frame.state.chart.pack() &&
                      (copy.lens.p - frame.camera.p).length() < .0001f,
                  "Rebuild chart");
        }
        auto bad = other.chart.pack();
        bad[1][2] = 12;
        bool refused = false;
        try {
            orrery::Chart::unpack(bad);
        } catch (const exception &) {
            refused = true;
        }
        check(refused, "Orrery dial bounds");
    }
    report << "PASS · 30/60/144 Hz orrery, 17 cues, pause, camera, version 2 recording and replay" << endl;
    for (int k = 0; k < 3; k++) {
        float r = orrery::radii[k] * 450 / ((orrery::pivot.z - 114.12f) * tan(29 * pi / 180));
        check(orrery::pick(800, 450 + r, 1600, 900) == k, "Dial selection");
        for (int angle = 0; angle < 12; angle++) {
            orrery::Chart c;
            c.active = true;
            c.focus = k;
            c.marks[k] = angle;
            for (int j = 0; j < 12; j++)
                c.update(.033f, {-1, 1, false, false});
            check(c.marks[k] == angle, "Dial period");
            c.update(.033f, {-1, 0, true, false});
            check(c.locked(k) == (angle == orrery::target[k]), "Seal correctness");
        }
    }
    array<int, 3> order{0, 1, 2};
    do {
        orrery::Chart chart;
        chart.active = true;
        for (int k : order) {
            chart.update(.016f, {k, 0, false, false});
            int d = chart.distance(k);
            for (int j = 0; j < abs(d); j++)
                chart.update(.016f, {-1, d, false, false});
            chart.update(.016f, {-1, 0, true, false});
            check(chart.locked(k), "Ring confirmation");
        }
        check(chart.complete(), "Free dial order");
    } while (next_permutation(order.begin(), order.end()));
    report << "PASS · Selection, 36 positions, full turns, wrong seals and all six manual orders" << endl;
}

inline void verifyDawn(const Adventure &g, ostream &report) {
    using namespace water;
    for (int hz : {30, 60, 144}) {
        Skiff s;
        s.depart();
        int cues = 0;
        RiverTape tape;
        for (int i = 0; i < 36 * hz; i++) {
            Sample before = s;
            s.example(1.f / hz);
            dawn::cues(before, static_cast<const Sample &>(s), [&](const char *name, float gain, float rate) {
                check(g.sound.clips.contains(name) && gain > 0 && rate > 0, "Dawn effect");
                cues++;
            });
            auto q = s.camera({});
            check(dawn::safe(q) && dawn::clear(s.pos(), dawn::shoal - .001f) &&
                      s.pos().length() <= dawn::radius + .001f,
                  "Open sea clearance");
            if (hz == 60)
                tape.capture(s, q);
        }
        check(s.done() && s.sea.count() == 3 && dawn::finale(s) > 9 && cues == 9, "Dawn sequence");
        if (hz != 60)
            continue;
        s.frozen = true;
        float stop = s.time;
        auto size = tape.frames.size();
        dawn::advance(s, 1, 1, 1, true, true, true);
        tape.capture(s, s.camera({}));
        check(stop == s.time && size == tape.frames.size() && size >= 1079, "Dawn pause");
        const string file = "Saved/Validation/dawn-test.river.json";
        check(tape.save(file, true), "Dawn save");
        RiverTape copy;
        copy.load(file, g.world);
        Skiff other;
        other.reset();
        for (int i = 0; i < int(size); i++) {
            auto &f = tape.frames[i];
            copy.apply(i, other);
            check(other.sea.active && other.sea.lit == f.state.sea.lit && other.yaw == f.state.yaw &&
                      (copy.lens.p - f.camera.p).length() < .0001f,
                  "Dawn replay");
        }
        auto bad = json::parse(ifstream(file));
        bad["frames"][7][11][1] = 100;
        const string broken = "Saved/Validation/invalid-dawn.river.json";
        ofstream(broken) << bad;
        bool rejected = false;
        try {
            copy.load(broken, g.world);
        } catch (const exception &) {
            rejected = true;
        }
        check(rejected && copy.frames.size() == size, "Future signals must be rejected");
    }
    report << "PASS · Three lights and nine cues at 30/60/144 Hz, pause, version 3 replay and invalid signal"
           << endl;
    array<int, 3> order{0, 1, 2};
    do {
        Skiff s;
        s.depart();
        dawn::advance(s, .1f, 0, 0, false, false, true);
        check(s.caught == 0, "Remote signal");
        for (int k : order) {
            s.x = dawn::towers[k].x;
            s.z = dawn::towers[k].z - 9;
            dawn::advance(s, .1f, 0, 0, false, false, true);
            float hit = s.hit;
            dawn::advance(s, .1f, 0, 0, false, false, true);
            check(hit == s.hit && s.sea.lit[k] == hit, "Repeated light");
        }
        check(s.done(), "Light order");
    } while (next_permutation(order.begin(), order.end()));
    for (V b : dawn::towers)
        for (int i = 0; i < 72; i++) {
            Skiff s;
            s.depart();
            V p = b + dir(i * tau / 72) * 12;
            s.x = p.x;
            s.z = p.z;
            s.yaw = heading(b - p);
            for (int k = 0; k < 50; k++)
                dawn::advance(s, .04f, 1, 0, true, false, false);
            check(dawn::clear(s.pos(), dawn::shoal - .002f) && dist(s.pos(), b) < 6.2f, "Shoal collision");
            for (int v = 0; v < 3; v++)
                for (float z : {-1.34f, 1.43f}) {
                    s.view = v;
                    s.zoom = z;
                    for (int k = 0; k < 36; k++) {
                        s.yaw = k * tau / 36;
                        check(dawn::safe(s.camera({})), "Tower camera sweep");
                    }
                }
        }
    for (int i = 0; i < 36; i++) {
        Skiff s;
        s.depart();
        s.yaw = i * tau / 36;
        for (int j = 0; j < 32; j++)
            dawn::advance(s, .05f, -1, 0, true, false, false);
        check(s.pos().length() <= dawn::radius + .002f, "Outer boundary");
        for (int j = 0; j < 1100 && !s.done(); j++)
            dawn::advance(s, .05f, 0, 0, false, true, false);
        check(s.done(), format("Course recovery {}", i));
    }
    report << "PASS · Six orders, distance, duplicate, 46656 camera positions, reverse and recovery from 36 "
              "headings"
           << endl;
}

inline void verifyPalace(const Adventure &g, ostream &report) {
    using namespace water;
    for (int hz : {30, 60, 144}) {
        Skiff s;
        s.landPalace();
        RiverTape tape;
        int cues = 0;
        float longest = 0;
        for (int k = 0; k < hz * 36; k++) {
            Sample prior = s;
            s.example(1.f / hz);
            auto q = s.camera({});
            check(s.walk.safe(q, s.time), "Palace travel");
            longest = max(longest, dist(prior.walk.pos, s.walk.pos) * hz);
            water::effects(prior, s, [&](const char *name, float gain, float rate) {
                check(g.sound.clips.contains(name) && gain > 0 && rate > 0, "Palace effects");
                if (string_view(name) != "step")
                    cues++;
            });
            if (hz == 60)
                tape.capture(s, q);
        }
        check(longest < 3.49f && s.done() && s.walk.unfold(s.time) > .999f && cues == 8, "Guided walk");
        if (hz != 60)
            continue;
        s.frozen = true;
        auto last = s.walk.pack();
        auto n = tape.frames.size();
        s.explore(.5f, {1, 1, 2, 1, true, true, false});
        tape.capture(s, s.camera({}));
        check(n >= 1079 && n == tape.frames.size() && s.walk.pack() == last, "Palace freeze");
        const string file = "Saved/Validation/sol-test.river.json";
        check(tape.save(file, true), "Palace archive");
        RiverTape copy;
        copy.load(file, g.world);
        Skiff other;
        other.reset();
        for (int j = 0; j < int(n); j++) {
            copy.apply(j, other);
            check(other.walk.active && other.walk.pack() == tape.frames[j].state.walk.pack() &&
                      other.walk.safe(copy.lens, other.time),
                  "Palace replay");
        }
        auto broken = json::parse(ifstream(file));
        broken["frames"][20][11][9] = 0;
        string bad = "Saved/Validation/invalid-palace.river.json";
        ofstream(bad) << broken;
        bool refused = false;
        try {
            copy.load(bad, g.world);
        } catch (const exception &) {
            refused = true;
        }
        check(refused && copy.frames.size() == n, "Premature sun");
    }
    report
        << "PASS · Palace at 30/60/144 Hz, 8 cues, door, both lenses, pause, version 4 replay and bad events"
        << endl;
    for (int first : {0, 1}) {
        Skiff s;
        s.landPalace();
        palace::Input in;
        in.use = true;
        s.explore(.1f, in);
        check(s.walk.opened < 0, "Gate range");
        in.use = false;
        in.forward = 1;
        in.run = true;
        for (int j = 0; j < 72; j++)
            s.explore(.08f, in);
        check(s.walk.pos.z < -1.25f && s.walk.pos.z > -1.4f, "Closed palace");
        in.use = true;
        s.explore(.1f, in);
        check(s.walk.opened > 0 && s.walk.pos.z < -1.25f, "Gate latch");
        in.use = false;
        s.explore(3, in);
        check(s.walk.pos.z > 10 && s.walk.door(s.time) == 1, "Enter palace");
        auto moveTo = [&](V p) {
            for (int i = 0; i < 500 && dist(p, s.walk.pos) > .18f; i++) {
                V d = p - s.walk.pos;
                s.explore(1.f / 60, {d.z, d.x});
                check(s.walk.safe(s.camera({}), s.time), "Nave bounds");
            }
            check(dist(p, s.walk.pos) < .19f, "Walk route");
            s.explore(.01f, {0, 0, 0, 0, false, true});
        };
        moveTo(palace::dais);
        check(!s.done(), "Early iris");
        for (int k : {first, 1 - first}) {
            auto p = palace::lenses[k];
            moveTo({.62f * p.x, 0, p.z});
            check(s.walk.light(k) >= 0 && !s.done(), "Manually light lens");
        }
        moveTo(palace::dais);
        check(s.done(), "Iris latch");
        for (int k = 0; k < 900; k++) {
            float t = k * .019f;
            s.explore(1.f / 60, {sin(t), cos(t), .047f, .019f * sin(t), true});
            check(s.walk.safe(s.camera({}), s.time), "Free look and wall limits");
        }
    }
    for (int i = 0; i < 36; i++) {
        Skiff s;
        s.landPalace();
        s.walk.pos.x = 2.4f * sin(i * 2.4f);
        s.walk.yaw = remainderf(i * pi / 18, tau);
        for (int k = 0; k < 700; k++)
            s.explore(.05f, {0, 0, 0, 0, false, false, true});
        check(s.done(), "Assisted visit after manual control");
    }
    report << "PASS · Gate collision, both manual orders, early trigger, 1800 free looks and 36 guided "
              "approaches"
           << endl;
}

inline void verifyCanopy(const Adventure &g, ostream &report) {
    using namespace water;
    for (int hz : {30, 60, 144}) {
        Skiff s;
        s.takeWing();
        RiverTape tape;
        int events = 0;
        for (int i = 0; i < hz * 36; i++) {
            Sample prev = s;
            auto p = s.camera({});
            s.example(1.f / hz);
            auto q = s.camera({});
            check(s.trail.safe(q, s.time) && (q.p - p.p).length() * hz < 22, "Canopy camera path");
            water::effects(prev, s, [&](const char *name, float gain, float rate) {
                check(g.sound.clips.contains(name) && gain > 0 && rate > 0, "Canopy effect");
                if (string_view(name) != "step")
                    events++;
            });
            tape.capture(s, q);
            if (i == hz * 12)
                check(s.trail.count() == 3 && !s.trail.landed(s.time), "Three air pickups");
        }
        check(s.done() && s.trail.panorama == 1 && events == 8, "Canopy finale");
        auto count = tape.frames.size();
        auto last = s.trail.pack();
        s.frozen = true;
        s.explore(.43f, {1, 1, 0, 0, true, true, false});
        tape.capture(s, s.camera({}));
        check(s.trail.pack() == last && count == tape.frames.size() && count >= 1079, "Canopy pause");
        string file = "Saved/Validation/cloud-test.river.json";
        check(tape.save(file, true), "Canopy recording");
        RiverTape copy;
        copy.load(file, g.world);
        Skiff other;
        other.reset();
        for (int j = 0; j < int(count); j++) {
            copy.apply(j, other);
            check(other.trail.active && other.trail.pack() == tape.frames[j].state.trail.pack() &&
                      other.trail.safe(copy.lens, other.time),
                  "Canopy playback");
        }
        auto data = json::parse(ifstream(file));
        auto &rows = data["frames"];
        string bad = "Saved/Validation/invalid-cloud.river.json";
        auto reject = [&](json &entry, json value) {
            auto saved = entry;
            entry = value;
            ofstream(bad) << data;
            entry = saved;
            bool refused = false;
            try {
                copy.load(bad, g.world);
            } catch (const exception &) {
                refused = true;
            }
            check(refused && copy.frames.size() == count, "Invalid canopy tape accepted");
        };
        reject(rows[25][11][1], .1f);
        reject(rows[247][11][2][0], -1);
        reject(rows[600][11][5], 10.8);
        reject(rows[839][10]["position"][2], 0);
    }
    report << "PASS · Sky garden at 30/60/144 Hz, three aerial feathers, eight cues, pause, v5 playback and 12 "
              "malformed tapes"
           << endl;
    // All eight combinations of missed and captured feathers using only digital keys.
    for (int mask = 0; mask < 8; mask++) {
        Skiff s;
        s.takeWing();
        auto &a = s.trail;
        int dtIndex = 0;
        while (!a.landed(s.time)) {
            int k = a.upcoming(s.time);
            float lane = k < 3 && (mask & (1 << k)) ? canopy::lanes[k] : 0;
            palace::Input in;
            in.use = a.launch < 0;
            in.side = abs(lane - a.lane) < .4f ? 0.f : lane > a.lane ? 1.f : -1.f;
            s.explore(array<float, 4>{.065f, .0125f, .031f, .018f}[dtIndex++ % 4], in);
        }
        for (int j = 0; j < 3; j++)
            check((a.found[j] >= 0) == bool(mask & (1 << j)), "Canopy flight steering");
        s.explore(.01f, {0, 0, 0, 0, false, true, false});
        check(!a.done(), "Early blossom");
        for (int i = 0; i < 1350 && !a.done(); i++) {
            V d = a.destination() - a.foot;
            s.explore(.02f, {1, 0, remainderf(heading(d) - a.yaw, tau), 0, false, a.ready(), false});
        }
        check(a.done() && a.count() == 3, "Ground recovery");
        float bloom = a.blossom;
        for (int k = 0; k < 72; k++) {
            s.explore(.048f, {1, 0, k * pi / 6 - a.yaw, .91f, true, true, false});
            check(canopy::onIsland(a.foot) && a.blossom == bloom && a.safe(s.camera({}), s.time),
                  "Island bounds");
        }
        for (int k = 0; k < 160; k++)
            s.explore(.05f, {0, 0, 0, 0, false, false, true});
        check(a.panorama == 1, "Canopy panorama");
        for (int k = 0; k < 40; k++)
            s.explore(.05f, {});
        check(a.panorama == 0, "Leave panorama");
    }
    report << "PASS · Eight manual flight patterns, recovery on foot, edge and look bounds, one bloom, return "
              "to walking"
           << endl;
}

inline void verifyAtlas(const Adventure &g, ostream &report) {
    using atlas::Input;
    using atlas::Journal;
    using atlas::Route;
    auto silent = [](const char *, float, float) {};
    for (int hz : {30, 60, 144}) {
        water::Skiff s;
        water::RiverTape tape;
        Route r;
        r.open({});
        r.start(0, true);
        int chapter = -1, prior = 0, changes = 0, cues = 0;
        auto emit = [&](const char *name, float volume, float speed) {
            check(g.sound.clips.contains(name) && volume > 0 && speed > 0, "Atlas sound");
            cues++;
        };
        for (int i = 0; i < 260 * hz && r.finale < 11; i++) {
            r.tick(s, tape, 1.f / hz, {}, emit);
            check((r.journal.stamps & prior) == prior, "Lost stamp");
            prior = r.journal.stamps;
            if (chapter != r.chapter) {
                check(r.chapter == chapter + 1 && tape.frames.empty() && r.cover() > .99f, "Route chapter cut");
                chapter = r.chapter;
                changes++;
            }
            if (!r.browsing) {
                check(s.active, "No scenery in atlas");
                auto q = s.camera({});
                check(s.trail.active   ? s.trail.safe(q, s.time)
                      : s.walk.active  ? s.walk.safe(q, s.time)
                      : s.sea.active   ? dawn::safe(q)
                      : s.chart.active ? orrery::safe(q)
                      : s.cavern       ? vault::cameraClear(q)
                                       : q.valid(g.world),
                      "Invalid atlas camera");
                if (hz == 60)
                    tape.capture(s, q);
            }
        }
        check(changes == 6 && r.finished() && r.finale >= 11 && cues > 56 && !s.active,
              "Incomplete guided itinerary");
    }
    report << "PASS · Six connected atlas chapters at 30/60/144 Hz, camera safety, clean recording boundaries "
              "and finale"
           << endl;
    const string file = "Saved/Validation/AtlasJournal.json";
    auto fresh = [&] { ofstream(file) << R"({"version":1,"places":0})"; };
    fresh();
    for (int k : {2, 4, 3, 5, 0, 1}) {
        Route r;
        r.open(file);
        check(!r.journal.has(k), "Atlas stamp granted early");
        water::Skiff s;
        water::RiverTape tape;
        r.start(k, false);
        auto tick = [&](Input in = {}) { r.tick(s, tape, 1.f / 60, in, silent); };
        auto settle = [&] {
            for (int i = 0; i < 110 && r.busy(); i++)
                tick();
        };
        settle();
        Input input;
        input.move.forward = 1;
        input.move.use = true;
        input.dial.turn = 1;
        tick(input);
        input = {};
        input.pause = true;
        tick(input);
        auto elapsed = s.time;
        for (int i = 0; i < 10; i++)
            tick();
        check(s.frozen && s.time == elapsed, "Atlas pause");
        tick(input);
        input = {};
        input.restart = true;
        tick(input);
        check(s.time == 0 && !s.frozen && !r.journal.has(k), "Restart leaked progress");
        input = {};
        input.toggle = true;
        tick(input);
        for (int i = 0; i < 377; i++)
            tick();
        elapsed = s.time;
        input = {};
        input.map = true;
        tick(input);
        check(r.hasReturn() && !s.active, "Map return point");
        r.start(k, false);
        settle();
        check(!r.browsing && s.active && s.time == elapsed && !r.guided, "Map resume drift");
        input = {};
        input.move.guide = input.dial.autoAlign = true;
        for (int i = 0; i < 60 * 50 && !r.credited; i++)
            tick(input);
        check(r.credited && r.journal.has(k) && !r.journal.blocked && !r.journal.writeFailed, "Atlas journal");
        input = {};
        Route fromPlace;
        fromPlace.open({});
        auto previous = s;
        fromPlace.adopt(previous);
        check(fromPlace.focus == k && fromPlace.hasReturn() && fromPlace.journal.stamps == (1 << k) &&
                  !previous.active,
              "Register finished place from shortcut");
        input.move.use = true;
        tick(input);
        settle();
        check(k == 5 ? r.browsing : r.chapter == k + 1, "Manual atlas advance");
    }
    Journal j;
    j.read(file);
    check(j.stamps == atlas::full && j.next() == 0, "All stamps after reload");
    for (string bad :
         {"{", R"({"version":1,"places":64})", R"({"version":2,"places":4})", R"({"version":1,"places":-1})"}) {
        ofstream(file) << bad;
        j.read(file);
        j.mark(2);
        string stored;
        getline(ifstream(file), stored);
        check(j.blocked && stored == bad, "Invalid atlas journal replaced");
    }
    fresh();
    Journal first, second;
    first.read(file);
    second.read(file);
    first.mark(2);
    second.mark(0);
    j.read(file);
    check(j.stamps == 5 && j.next() == 1, "Merge stamps and next place");
    report
        << "PASS · All six visits out of order, pause, resume, retry, saved stamps, four bad journals and merge"
        << endl;
    for (auto [w, h] :
         array<pair<int, int>, 5>{{{1600, 900}, {2560, 1080}, {1280, 1024}, {1024, 600}, {1920, 1080}}}) {
        Scene view;
        float fov = atan(atlas::extent(float(w), float(h)) / sqrt(1088.f)) * 360 / pi;
        view.camera({0, 11, -32}, atlas::center, atlas::center, 0, .6f, .41f, fov, float(w), float(h));
        for (int k = 0; k < 6; k++) {
            V p = point(atlas::node(k), X(atlas::pitch) * T(atlas::center));
            auto pos = view.project(p, float(w), float(h));
            auto aim = atlas::anchor(k, float(w), float(h));
            check(abs(pos.x - aim.x) < .1f && abs(pos.y - aim.y) < .1f &&
                      atlas::pick(pos.x, pos.y, float(w), float(h)) == k,
                  "Atlas projection");
        }
        check(atlas::pick(w * .5f, h * .5f, float(w), float(h)) < 0, "Atlas empty hit");
    }
    report << "PASS · Atlas pointer projection on six 3D miniatures at five window sizes" << endl;
}

inline void verifyBookmarks(ostream &report) {
    const fs::path file = "Saved/Validation/ResumeProbe.json";
    ofstream(file) << R"({"version":1,"places":0})";
    atlas::Bookmarks probe;
    probe.open(file);
    fs::create_directories(probe.folder);
    for (int k = 0; k < 6; ++k)
        ofstream(probe.path(k)) << json{{"version", 1}, {"place", k + 1}, {"state", nullptr}};
    atlas::Route route;
    route.open(file);
    water::RiverTape tape;
    water::Skiff boat;
    auto tick = [&](atlas::Input in = {}) { route.tick(boat, tape, 1.f / 30, in, [](auto...) {}); };
    auto settle = [&] {
        for (int j = 0; j < 60 && route.busy(); ++j)
            tick();
        check(!route.busy(), "Resume cut unfinished");
    };
    array<json, 6> records;
    array<water::Skiff, 6> reference;
    for (int k = 0; k < 6; ++k) {
        route.start(k, true);
        settle();
        for (int j = 0; j < array<int, 6>{386, 247, 253, 343, 451, 281}[k]; ++j)
            tick();
        check(!route.credited && route.saved(k), "Five second autosave");
        if (k < 2 || k == 3) {
            atlas::Input helm;
            helm.camera = true;
            helm.zoom = 1;
            helm.move.side = -.6f;
            tick(helm);
        }
        reference[k] = boat;
        records[k] = atlas::snapshot(boat);
        atlas::Input map;
        map.map = true;
        tick(map);
        check(route.browsing && route.saved(k) && !route.bookmarks.slots[k].failed &&
                  atlas::snapshot(*route.saved(k)) == records[k],
              "Save on map");
    }
    check(records[5].at("trail")[2][0] >= 0 && records[5].at("trail")[2][1] >= 0, "Missing flight feathers");
    check(records[2].at("chart")[4] != 0 && records[4].at("walk")[6] >= 0, "Missing locks or door");
    for (int k : {5, 4, 2, 0, 3, 1}) {
        route.open(file);
        check(route.saved(k) && atlas::snapshot(*route.saved(k)) == records[k], "Lost location on disk");
        route.start(k, false);
        tape.frames.emplace_back();
        settle();
        check(boat.active && !boat.frozen && tape.frames.empty() && route.restored > 0 &&
                  atlas::snapshot(boat) == records[k],
              "Resume drift");
        auto uninterrupted = reference[k];
        route.guided = true;
        for (int j = 0; j < 64; ++j) {
            uninterrupted.example(1.f / 30);
            tick();
            check(atlas::snapshot(boat) == atlas::snapshot(uninterrupted), "Continuation drift");
        }
    }
    report << "PASS · Autosave, six disk restores, camera, locks, gate, flight and 384 continuous simulation "
              "frames"
           << endl;

    // The continuity traces above may have reached a pickup and triggered a new autosave.
    route.open(file);
    auto beforeShowcase = route.bookmarks;
    route.start(0, true, true);
    for (int i = 0; i < 7500 && !route.finished(); ++i)
        tick();
    check(route.finished(), "Uninterrupted showcase");
    route.open(file);
    for (int k = 0; k < 6; k++)
        check(route.saved(k) && beforeShowcase.slots[k].point &&
                  route.bookmarks.slots[k].modified == beforeShowcase.slots[k].modified &&
                  atlas::snapshot(*route.saved(k)) == atlas::snapshot(*beforeShowcase.slots[k].point),
              "Showcase replaced a bookmark");
    route.start(4, false);
    settle();
    atlas::Input reset;
    reset.restart = true;
    tick(reset);
    check(!route.saved(4) && route.saved(5) && route.journal.stamps == atlas::full, "Reset isolation");
    for (int i = 0; i < 19; i++)
        tick();
    atlas::Input pause;
    pause.pause = true;
    tick(pause);
    auto paused = atlas::snapshot(boat);
    route.open(file);
    check(route.saved(4) && atlas::snapshot(*route.saved(4)) == paused, "Paused position");
    route.start(0, true);
    for (int j = 0; j < 6600 && !route.finished(); ++j)
        tick();
    check(route.finished(), "Resume all six locations");
    route.open(file);
    check(route.bookmarks.newest() < 0 && route.journal.stamps == atlas::full, "Completed slots were kept");
    report << "PASS · Showcase preserves positions, single-place reset, pause, resume-to-finale, stamps "
              "preserved"
           << endl;

    auto reject = [&](int k, json data) {
        json record{{"version", 1}, {"place", k + 1}, {"state", data}};
        string bytes = record.dump();
        ofstream(probe.path(k)) << bytes;
        probe.open(file);
        check(probe.slots[k].blocked && !probe.slots[k].point, "Accepted damaged bookmark");
        probe.store(k, nullptr);
        string after;
        getline(ifstream(probe.path(k)), after);
        check(bytes == after, "Damaged bookmark overwritten");
    };
    auto bad = records;
    bad[0]["boat"][0] = 40;
    bad[1]["boat"][1] = 116;
    bad[2]["chart"][3] = 26;
    bad[3]["lit"][0] = 600;
    bad[4]["walk"][0] = 99;
    bad[5]["trail"][2][1] = .5;
    for (int k = 0; k < 6; k++)
        reject(k, bad[k]);
    reject(0, json::object());
    reject(0, json{{"time", "broken"}});
    json next{{"version", 2}, {"place", 1}, {"state", records[0]}};
    ofstream(probe.path(0)) << next;
    ofstream(probe.path(1)) << json{{"version", 1}, {"place", 2}, {"state", records[1]}};
    probe.open(file);
    probe.store(0, &boat);
    check(probe.slots[0].blocked && json::parse(ifstream(probe.path(0))) == next && probe.slots[1].point &&
              probe.newest() == 1,
          "Newer bookmark protection");
    fs::last_write_time(probe.path(1), probe.slots[1].modified + chrono::seconds(3));
    probe.store(1, nullptr);
    check(probe.slots[1].blocked && json::parse(ifstream(probe.path(1))).at("state") == records[1],
          "A later session was overwritten");
    report << "PASS · Eight bad bookmarks, newer format, isolated files and external change detection"
           << endl;
}

// Exercise the encounter with ordinary movement, fire, burst and dodge inputs only.
inline storm::Input stormPilot(const storm::Raid &a) {
    storm::Input in;
    V p = a.boat.pos();
    in.fire = true;
    in.burst = a.charge == 10;
    V goal{a.boat.x, 0, -3};
    bool dash = false;
    if (a.seals) {
        float d = 100;
        for (int j = 0; j < 3; ++j)
            if ((a.seals >> j) & 1 && dist(a.seal(j), p) < d) {
                d = dist(a.seal(j), p);
                goal = a.seal(j);
            }
    } else if (a.warning == storm::Raid::Surge)
        goal.x = a.gap;
    else if (!a.waves.empty())
        goal.x = a.waves.front().gap;
    for (auto &s : a.strikes)
        if (s.age < 0 && s.age >= -12 && dist(p, s.p) < s.radius + .33f)
            dash = true;
    for (auto &b : a.bolts)
        if (dist(b.p, p) < 1.59f && dot(b.v, p - b.p) > 0)
            dash = true;
    for (auto &wave : a.waves)
        if (!wave.passed && wave.z - p.z < 1.31f && abs(p.x - wave.gap) > a.opening())
            dash = true;
    in.dash = dash && !a.cooldown;
    if (dist(goal, p) > .27f)
        in.move = goal - p;
    if (in.dash && in.move.length() < .1f)
        in.move.x = p.x > 0 ? -1.f : 1.f;
    return in;
}
inline void verifyStorm(Adventure &g, ostream &report, vector<storm::Raid> *frames = nullptr) {
    using storm::Raid;
    auto silent = [](auto...) {};
    Raid a;
    auto capture = [&]() {
        if (frames)
            frames->push_back(a);
    };
    a.open(false);
    capture();
    a.start();
    for (int i = 0; i < 10000 && !a.finished(); ++i)
        a.tick(1.f / 60, {}, silent);
    check(a.state == Raid::Lost && a.hits == 6 && !a.hull, "Storm standing still must lose");
    capture();
    report << "PASS · Idle defeat at " << a.elapsed() << " ms and hull collision" << endl;
    a.start();
    a.tick(.25f, {}, silent);
    int before = a.ticks;
    a.pause();
    a.tick(1.f, {{1, 0, 1}, true, true, true}, silent);
    check(a.ticks == before && a.shots.empty() && !a.cooldown, "Storm pause");
    a.pause();
    a.tick(.002f, {{-1, 0, 0}, true, false, true}, silent);
    a.tick(.02f, {{-1, 0, 0}, true}, silent);
    check(a.cooldown && a.boat.x < 0, "Storm dash queue");
    a.start();
    a.ticks = a.limit() - 1;
    a.tick(1.f / 60, {}, silent);
    check(a.timeout && a.state == Raid::Lost, "Storm deadline");
    a.start();
    check(a.ticks == 0 && a.hp == a.capacity() && !a.hits && !a.cooldown && a.bolts.empty(), "Storm retry");
    report << "PASS · Storm pause, input buffering, timeout, reset" << endl;
    // Launch at each possible point in a voyage, including retries with the same blessings.
    for (int lit = 0; lit <= 3; ++lit) {
        a.open(true, false, lit);
        a.start();
        check(a.charge == (lit ? 5 : 0) && a.guard == (lit == 3) && !a.canSail(), "Storm beacons");
        a.tick(.009f, {{1, 0, 0}, false, false, true}, silent);
        check(a.cooldown == (lit >= 2 ? 204 : 252), "Storm beacon dodge time");
        a.hurt(silent);
        check(a.evades == 1 && a.guard == (lit == 3) && a.cooldown == a.dashDelay() - 120,
              "Storm evade saves ward");
        a.start();
        for (int i = 0; i < 156; ++i)
            a.tick(1.f / 60, {}, silent);
        check(!a.guard && a.hits == (lit == 3 ? 0 : 1) && a.hull == a.lives() - a.hits, "Storm first hit");
        for (int i = 0; i < 310 && a.hits == 0; ++i)
            a.tick(1.f / 60, {}, silent);
        check(a.hits == 1 && a.hull == 5, "Storm one ward per attempt");
        a.open(a.returning, true, a.beacons);
        a.start();
        check(a.hard && a.hull == 5 && a.guard == (lit == 3) && a.charge == (lit ? 5 : 0),
              "Storm blessings after difficulty change");
    }
    a.open(false);
    check(a.canSail() && !a.beacons && !a.guard && !a.charge, "Storm standalone resets blessings");
    report << "PASS · Lighthouse charge, cooldown, one shield per attempt and reset on leaving" << endl;
    fs::path path = "Saved/Validation/StormCheck.json";
    auto oldRecord = g.stormRecord;
    auto baseline = g.maxHP();
    ofstream(path) << json{{"version", 1},
                           {"scores", json::array({json{{"ms", 0}, {"wins", 0}, {"flawless", false}},
                                                   json{{"ms", 0}, {"wins", 0}, {"flawless", false}}})}};
    auto &save = g.stormRecord;
    save.load(path);
    for (bool hard : {false, true}) {
        for (int rate : {30, 60, 144}) {
            a.open(false, hard);
            a.start();
            int seen = 0;
            for (int step = 0; step <= rate * 122 && !a.finished(); ++step) {
                auto in = stormPilot(a);
                a.tick(1.f / rate, in, silent);
                check(abs(a.boat.x) <= a.edge && a.boat.z >= a.bottom && a.boat.z <= a.top && a.charge <= 10,
                      "Storm arena bounds");
                if (rate == 60) {
                    auto once = [&](bool condition, int bit) {
                        if (condition && !(seen & (1 << bit))) {
                            seen |= 1 << bit;
                            capture();
                        }
                    };
                    once(a.warning == Raid::Lightning && a.tell < 55, 0);
                    once(a.warning == Raid::Volley && a.tell < 75, 1);
                    once(!a.bolts.empty() && a.bolts.front().p.z < 1, 2);
                    once(!a.waves.empty() && a.waves[0].z < .2f, 3);
                    once(a.seals && a.phase == 1, 4);
                    once(a.phase == 2 && !a.seals && a.hp < a.capacity() / 2, 5);
                    once(a.evadeText > 46 && a.roll > 0, 6);
                    once(!a.strikes.empty() && a.strikes[0].age >= 4, 7);
                }
            }
            report << "Storm " << (hard ? "abyss" : "normal") << " " << rate << " Hz · " << a.elapsed()
                   << " ms · " << a.hits << " hits · " << a.evades << " dodged · " << a.bursts
                   << " bursts · phase " << a.phase + 1 << " HP " << a.hp << endl;
            if (rate == 60)
                capture();
            check(a.state == Raid::Won && a.phase == 2 && a.bursts >= 3 && a.evades > 0 && !a.seals,
                  "Storm guided victory");
            if (rate == 60) {
                check(save.win(hard, a.elapsed(), a.hits == 0), "Storm first record");
                check(!save.win(hard, a.elapsed() + 60, false), "Storm slower score");
                save.load(path);
                check(!save.blocked && save.scores[hard].wins == 2 && save.scores[hard].best == a.elapsed() &&
                          g.maxHP() == baseline + (hard ? 25 : 15),
                      "Storm account relic");
            }
        }
    }
    report << "PASS · Both storm difficulties at 30, 60, 144 Hz with valid abilities and saved rewards"
           << endl;
    for (int level = 0; level <= 2; ++level) {
        Adventure probe;
        probe.sound.muted = true;
        probe.hero.p = {0, 20, -1};
        for (float x : {0.f, 3.f, 1.f, 2.f, 8.f})
            probe.enemies.emplace_back(V{x, 20, 0}, 1);
        if (level > 0)
            probe.stormRecord.win(false, 40000, false);
        if (level > 1)
            probe.stormRecord.win(true, 43000, false);
        int bolt = level == 0 ? 0 : level == 1 ? 12 : 20;
        auto cast = [&]() {
            probe.strike.foe = 0;
            probe.strike.power = 10;
            probe.resolve(probe.strike, .01f);
        };
        probe.counter = 2;
        cast();
        auto loss = [&](int j) { return int(probe.enemies[j].maxhp - probe.enemies[j].hp); };
        check(loss(0) == 16 + bolt && loss(1) == 0 && loss(2) == bolt && loss(3) == bolt && loss(4) == 0,
              "Storm counter target cap");
        cast();
        check(loss(0) == 26 + bolt && loss(2) == bolt, "Storm counter consumption");
        probe.trial.active = true;
        probe.counter = 1;
        cast();
        check(loss(0) == 42 + bolt && loss(2) == bolt && probe.maxHP() == 210,
              "Training ignores storm relic");
    }
    report << "PASS · Journey lightning in both relic tiers, target priority, single consumption and "
              "practice isolation"
           << endl;
    fs::last_write_time(path, save.stamp + chrono::seconds(2));
    auto doc = json::parse(ifstream(path));
    save.win(false, 35000, false);
    check(save.blocked && doc == json::parse(ifstream(path)), "Storm stale writer");
    doc["version"] = 4;
    ofstream(path) << doc;
    save.load(path);
    save.win(false, 36000, true);
    check(save.blocked && json::parse(ifstream(path)) == doc, "Storm incompatible record");
    save = oldRecord;
    report << "PASS · Storm record guard and journey isolation" << endl;
}

inline void verifyReel(ostream &report) {
    using namespace atlas;
    Reel list;
    list.example();
    Studio current, seek;
    auto silent = [](auto...) {};
    Reel reader;
    for (auto &t : list.shots)
        reader.shots.push_back(Take::decode(t.pack()));
    for (int i = 0; i < list.length(); ++i) {
        list.sample(current, i, i > 0, silent);
        if (i % 13 && i != list.start(list.selected) && i != list.length() - 1)
            continue;
        reader.sample(seek, i, false, silent);
        check(seek.frame == current.frame && seek.chapter == current.chapter && current.hidden &&
                  seek.zoom == current.zoom && seek.fade == current.fade &&
                  snapshot(current.subject) == snapshot(seek.subject),
              "Reel sample drift");
    }
    check(seek.fade == 1 && reader.selected == 7, "Reel fade end");
    report << "PASS · Reel sequential and random seek, all eight scene boundaries and fade out" << endl;
    for (int k = 0; k < atlas::count; ++k) {
        for (int f : {0, 81, Studio::hero[k], Studio::lengths[k]}) {
            Studio original;
            original.select(k);
            original.seek(f);
            original.live = true;
            original.frame = 0;
            original.focus(.1f, .9f);
            original.aim(.8f, -.04f, 1.f);
            original.grade = k % 5;
            original.crop = (k + 1) % 5;
            Take photo(original);
            auto state = photo.pack();
            try {
                auto restored = Take::decode(json::parse(state.dump()));
                check(restored.pack() == state && restored.source.live, "Reel round trip");
            } catch (const exception &e) {
                throw runtime_error(format("Live scene {} at {} · {}", k, f, e.what()));
            }
        }
    }
    report << "PASS · 24 live compositions including completed routes, lens settings and boat wakes" << endl;
    Reel fresh;
    fresh.example();
    fresh.enter(current);
    fresh.edit(current, 13);
    check(fresh.shots.empty() && fresh.undoReady && !fresh.demo, "Blank reel from example");
    fresh.edit(current, 10);
    check(fresh.length() == 1080 && fresh.images[0] == 0, "Restore demo");
    fs::path temp = "Saved/Validation/ReelGuard.json";
    check(list.write(temp, true), "Reel test write");
    auto doc = json::parse(ifstream(temp));
    for (auto [width, height] : array<pair<unsigned, unsigned>, 5>{
             {{1600u, 900u}, {2560u, 1080u}, {1080u, 1920u}, {1024u, 768u}, {1555u, 951u}}}) {
        ReelViewport view(width, height);
        auto frame = view.reference;
        check(frame.w * 9 == frame.h * 16 &&
                  abs(tan(view.lens(61) * pi / 360) * frame.h / height - tan(61 * pi / 360)) < .00001f,
              "Reel viewport lens");
        for (int mode = 0; mode < 5; mode++) {
            auto b = view.bounds(mode);
            check(width - b.w - b.x * 2 <= 2 && height - b.h - b.y * 2 <= 2 && b.w && b.h,
                  "Reel viewport crop");
        }
        Scene preview{};
        preview.optics = {.563f, .295f, 1, 1};
        view.focus(preview, 4);
        check(abs((preview.optics.x - .5f) * width / frame.w - .063f) < .00001f &&
                  abs((preview.optics.y - .5f) * height / frame.h + .205f) < .00001f,
              "Reel viewport focus");
    }
    report << "PASS · 25 resized editor masks with fitted lens and focus in landscape, square and portrait"
           << endl;
    auto legacy = doc;
    legacy.erase("output");
    ofstream(temp) << legacy;
    reader.load(temp);
    check(!reader.blocked && reader.canvas().width == 1600, "Legacy reel upgrade");
    for (int j = 0; j < int(atlas::formats.size()); ++j) {
        list.output = j;
        check(list.write(temp, true), "Write reel output profile");
        reader.load(temp);
        const auto &fmt = reader.canvas();
        check(!reader.blocked && reader.output == j && fmt.width % 2 == 0 && fmt.height % 2 == 0 &&
                  fmt.renderHeight() >= fmt.height,
              "Reel output bounds");
        reader.shots[0].source.fx = .55f;
        reader.enter(seek);
        check(seek.crop == fmt.cropFor(1), "Output crop preview");
        reader.leave(seek, true);
        check(seek.crop == 1 && seek.fx == .55f, "Preserve original lens");
        reader.sample(seek, 0, false, silent);
        float focus = seek.fx;
        reader.sample(seek, 1, true, silent);
        check(focus == seek.fx && (fmt.crop != 4 || (focus > .65f && focus < .67f && !seek.crop)),
              "Reel focus remap");
    }
    list.output = 1;
    report
        << "PASS · Legacy 900p plus all six export profiles, original lens, focus mapping and even dimensions"
        << endl;
    for (int t = 0; t < 6; ++t) {
        auto bad = doc;
        if (t == 5)
            bad["output"] = "invalid";
        if (t == 0)
            bad["version"] = 2;
        if (t == 1)
            bad["takes"][1]["seconds"] = 0;
        if (t == 2)
            bad["takes"][1]["look"][2] = 91;
        if (t == 3)
            bad["takes"][0]["frame"] = -2;
        if (t == 4)
            bad["takes"].push_back(doc["takes"][0]);
        ofstream(temp) << bad;
        reader.load(temp);
        reader.save();
        check(reader.blocked && reader.shots.empty() && json::parse(ifstream(temp)) == bad,
              "Reel file guard");
    }
    check(list.write(temp, true), "Reel clean write");
    reader.load(temp);
    fs::last_write_time(temp, reader.stamp + chrono::seconds(3));
    reader.edit(seek, 7);
    check(reader.blocked && json::parse(ifstream(temp)) == doc, "Reel competing writer");
    report << "PASS · Six invalid reel files and concurrent save protection" << endl;
}

inline void verifyStudio(ostream &report) {
    atlas::Studio studio;
    atlas::Route route;
    route.open({});
    studio.open(route, {});
    for (int k = 0; k < atlas::count; ++k) {
        studio.select(k);
        auto pose = studio.camera({});
        const auto state = atlas::snapshot(studio.subject);
        int frame = studio.frame;
        studio.seek(studio.lengths[k] + 10);
        check(studio.frame == studio.lengths[k] && atlas::completion(studio.subject) >= 0,
              "Studio end point");
        studio.seek(-50);
        check(studio.frame == 0, "Studio seek start");
        studio.seek(frame);
        auto back = studio.camera({});
        check(atlas::snapshot(studio.subject) == state && dist(pose.p, back.p) < .0001f &&
                  pose.yaw == back.yaw && pose.tilt == back.tilt && pose.lens == back.lens,
              "Studio seek drift");
        for (int hz : {30, 60, 144}) {
            studio.select(k);
            studio.seek(0);
            studio.playing = true;
            for (int j = 0; j < hz * 3; j++)
                studio.tick(1.f / hz);
            check(abs(studio.frame - 90) <= 1, "Studio frame rate drift");
        }
        for (int sign : {-1, 1}) {
            studio.aim(float(sign * 14), float(sign * 4), float(sign * 50));
            auto q = studio.camera({});
            check(abs(q.yaw) <= pi && abs(q.tilt) < 1.46f && q.lens >= 13 && q.lens <= 99,
                  "Studio lens limits");
        }
    }
    report << "PASS · Six studio sequences, backward seek, 30/60/144 Hz playback and lens limits" << endl;
    for (auto [w, h] : array<pair<unsigned, unsigned>, 6>{
             {{1600, 900}, {1920, 1080}, {1921, 1081}, {2560, 1080}, {1080, 1920}, {1024, 600}}}) {
        for (int c = 0; c < 5; c++) {
            studio.crop = c;
            auto b = studio.bounds(w, h);
            check(b.w && b.h && b.x + b.w <= w && b.y + b.h <= h && w - b.x * 2 - b.w <= 1 &&
                      h - b.y * 2 - b.h <= 1,
                  "Studio crop outside screen");
            if (c)
                check(b.w * array{1, 5, 1, 5, 16}[c] == b.h * array{1, 12, 1, 4, 9}[c], "Studio aspect");
            else
                check(b.w == w && b.h == h, "Full studio size");
        }
    }
    check(route.journal.stamps == 0 && route.bookmarks.newest() < 0, "Studio profile changed");
    report << "PASS · 30 centered print rectangles at six sizes, including portrait and odd dimensions"
           << endl;
}
