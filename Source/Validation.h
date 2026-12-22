#pragma once
#include "SongTour.h"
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
