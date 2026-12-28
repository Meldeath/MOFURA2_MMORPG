#pragma once
inline Controls belfryPilot(const Adventure &g) {
    using R = eclipse::Run;
    Controls c = sanctumPilot(g);
    const auto &r = g.raid;
    c.interrupt = r.lance() && r.frost.locked > 0 && r.wind < 1.85f && r.frost.provoke <= 0;
    c.guard = r.lance() && r.frost.locked == 0 && r.wind < .63f && r.frost.shieldCD <= 0;
    if (r.pattern == R::Gale) {
        c.turn = heading(r.aim - g.hero.p) - g.yaw;
        c.forward = dist(g.hero.p, r.aim) > 1.4f;
        c.run = true;
        if (!g.hero.job)
            c.skills[1] = false;
        c.dash = false;
    }
    return c;
}
inline void verifyBelfry(Adventure &g, ostream &report, vector<SanctumFrame> *frames = nullptr) {
    using R = eclipse::Run;
    auto before = json(g.hero);
    auto old = g.belfry;
    auto snapshot = [&]() {
        if (frames)
            frames->push_back({static_cast<const JourneyState &>(g), g.raid, g.belfry});
    };
    auto eclipseRecords = g.sanctum.scores;
    g.belfry = {};
    g.enterSanctum(true, true, true, true);
    check(g.raid.lobby && g.raid.frost.on && !g.raid.hard, "Belfry tier independence");
    snapshot();
    g.enterSanctum(true, false, false, true);
    auto &r = g.raid;
    auto &f = r.frost;
    for (int n = 0; n < 300 && !r.lance(); ++n)
        g.tick(1.f / 60, {});
    check(r.pattern == R::Hunt && f.locked == 2, "Healer marked");
    while (r.wind > .24f)
        g.tick(1.f / 60, {});
    g.tick(.026f, {});
    snapshot();
    for (int n = 0; n < 21; ++n)
        g.tick(1.f / 60, {});
    check(g.party[1].hp == 0 && f.rescue > 0, "Unprotected healer knocked down");
    snapshot();
    Controls heal;
    heal.skills[3] = true;
    g.tick(.034f, heal);
    check(g.party[1].hp > 0 && !f.rescue && f.healerSaves == 1, "Revive within seven seconds");
    g.enterSanctum(true, false, false, true);
    for (int n = 0; n < 1000 && !g.trial.result; ++n)
        g.tick(1.f / 60, {});
    check(g.trial.result == -1 && f.rescue >= 7 && !g.belfry.earned(0), "Healer expiry");
    snapshot();
    g.enterSanctum(true, false, false, true);
    g.frostCage();
    r.ttl = .015f;
    g.tick(.04f, {});
    check(g.trial.result == -1 && !g.belfry.earned(0), "Prison timer");
    g.enterSanctum(true, false, false, true);
    f.threat = {10, 34, 12, 71};
    r.cycle = 2;
    g.castBelfry();
    check(f.locked == 3, "Highest threat selected");
    Controls redirect;
    redirect.interrupt = true;
    redirect.guard = true;
    g.tick(.027f, redirect);
    check(f.locked == 0 && f.redirected == 1 && f.brace > 0, "Taunt redirects and guard starts");
    float hp = g.health;
    for (int i = 0; i < 155; ++i)
        g.tick(1.f / 60, redirect);
    check(g.health < hp && f.parries == 0 && f.redirected == 1,
          "Early guard expires and keys cannot bypass cooldown");
    report << "PASS · Threat target, healer down and revive, failed rescue, prison timeout, early guard and "
              "cooldown"
           << endl;
    int wins = 0, blocks = 0, pulls = 0, warm = 0, freed = 0;
    for (bool hard : {false, true})
        for (int job : {0, 1, 2})
            for (int fps : {60, 30, 144}) {
                g.hero.job = job;
                g.enterSanctum(true, hard, false, true);
                bool show = job == (hard ? 2 : 0) && fps == 60;
                if (show)
                    snapshot();
                int flags = 0;
                for (int n = 0; n < fps * 175 && !g.trial.result; ++n) {
                    auto c = belfryPilot(g);
                    g.tick(1.f / fps, c);
                    if (show) {
                        int index = r.binds()                                ? 1
                                    : r.stun > 0                             ? 2
                                    : f.pulse > .17f                         ? 3
                                    : f.brace > 0                            ? 4
                                    : r.pattern == R::Gale && r.wind < 2.75f ? 5
                                    : r.pattern == R::Blade && r.wind < 1.5f ? 6
                                    : r.pattern == R::Hunt && r.wind > 2.f   ? 7
                                    : r.lance() && f.locked == 0             ? 8
                                                                             : 0;
                        if (index && !(flags & (1 << index))) {
                            flags |= 1 << index;
                            snapshot();
                        }
                    }
                }
                if (show || g.trial.result != 1)
                    report << "Tier " << hard << ", job " << job << " @ " << fps << "Hz, " << g.trial.time
                           << "s, " << r.reason << ", redirects " << f.redirected << ", counters "
                           << f.parries << ", fires " << f.fires << ", cages " << f.rescues << endl;
                if (show)
                    snapshot();
                check(g.trial.result == 1 && r.hard == hard && f.rescues == 2 && f.parries >= 2,
                      "Belfry clear");
                ++wins;
                blocks += f.parries;
                pulls += f.redirected;
                warm += f.fires;
                freed += f.rescues;
                g.tick(.05f, {});
                check(g.belfry.scores[hard].wins == wins - 9 * int(hard), "One clear per attempt");
            }
    check(warm && blocks && pulls && freed == 36 && wins == 18, "Belfry pattern coverage");
    report << "PASS · 18 clears across three jobs, 30/60/144 Hz and both difficulties. " << pulls
           << " taunts, " << blocks << " reflects, " << warm << " safe blizzards, " << freed << " rescues"
           << endl;
    // Isolate the telegraph boundaries from the automated clears.
    g.enterSanctum(true, false, false, true);
    g.party[0].hp = 13;
    g.party[2].hp = 61;
    float aggro = f.threat[2];
    check(g.belfryHeal() && g.party[0].hp == 45 && g.party[2].hp == 61 && f.threat[2] > aggro,
          "Healer triage and threat");
    r.cycle = 1;
    g.castBelfry();
    check(r.pattern == R::Blade && r.unsafe(g.hero.p) && r.unsafe(R::center + V{0, 0, 6}) &&
              !r.unsafe(R::center + V{6, 0, 0}),
          "Blade sectors coincide with both cones");
    Controls dodge;
    dodge.dash = true;
    r.wind = .19f;
    hp = g.health;
    snapshot();
    g.tick(.035f, dodge);
    for (int i = 0; i < 12; ++i)
        g.tick(.017f, {});
    check(g.health == hp && g.trial.perfect == 1 && g.counter > 0, "Blade perfect dodge");
    g.enterSanctum(true, false, false, true);
    r.cycle = 3;
    g.castBelfry();
    check(r.pattern == R::Gale && r.unsafe(g.hero.p) && !r.unsafe(r.aim + V{4.14f, 0, 0}) &&
              r.unsafe(r.aim + V{4.16f, 0, 0}),
          "Blizzard edges");
    hp = g.health;
    // Prevent the healer from immediately offsetting damage on the impact frame.
    g.party[frost::Chimes::healer].cd = 1.f;
    r.wind = .02f;
    g.tick(.03f, dodge);
    report << "Blizzard impact, HP " << hp << " -> " << g.health << ", perfect " << g.trial.perfect
           << ", sheltered " << f.fires << endl;
    check(g.health == hp - 128 && g.trial.perfect == 0 && !f.fires, "Cannot dash through blizzard");
    g.enterSanctum(true, true, false, true);
    g.damage(R::boss, 99999);
    g.tick(.017f, {});
    hp = g.enemies.back().hp;
    g.damage(R::boss, 99999);
    check(r.binds() && hp > 0 && g.enemies.back().hp == hp && r.seals == 1 && g.target == frost::Chimes::cage,
          "Cannot skip rescue");
    g.yaw = heading(g.enemies[frost::Chimes::cage].p - g.hero.p) + pi;
    snapshot();
    g.enterSanctum(true, true, false, true);
    g.trial.time = r.limit() - .01f;
    g.tick(.017f, {});
    check(g.trial.result == -1 && g.belfry.scores[1].wins == 9, "Timeout without reward");
    report << "PASS · Healer priorities, cone edges, perfect dodge, blizzard damage, cage immunity and enrage"
           << endl;
    g.leaveSanctum();
    check(!g.raid.active && !g.trial.active && before == json(g.hero) &&
              g.sanctum.scores[0].wins == eclipseRecords[0].wins &&
              g.sanctum.scores[1].wins == eclipseRecords[1].wins,
          "Return to field");
    auto saved = static_cast<JourneyState &>(g);
    fs::path path = "Saved/Validation/BelfryLedger.json";
    auto &book = g.belfry;
    book.path = path;
    book.stamp = fs::exists(path) ? fs::last_write_time(path) : fs::file_time_type::min();
    book.save();
    book.load(path);
    check(!book.blocked && book.earned(1) && book.scores[0].wins == 9 && book.scores[1].wins == 9,
          "Belfry reload");
    for (bool isolated : {false, true}) {
        g.trial.active = isolated;
        g.hero.job = 0;
        g.hero.quest = 12;
        g.hero.formation = 1;
        g.health = 40;
        g.mana = 100;
        g.cd[3] = 0;
        g.attack = 0;
        g.strike = {};
        g.glide = false;
        g.cast(3);
        check(g.health == (isolated ? 126 : 150), "Healing bonus");
        g.enemies.back() = Enemy(R::center, 2);
        g.party[0].p = R::center + V{0, 0, 2};
        g.support[0] = {int(g.enemies.size()) - 1, 0, 0, .01f, 20, R::center, rgb(0xabcdef), g.party[0].p};
        g.resolve(g.support[0], .03f, 0);
        check(g.enemies.back().hp == 1540 - (isolated ? 20 : 24), "Ally bonus");
    }
    static_cast<JourneyState &>(g) = move(saved);
    g.belfry = old;
    report << "PASS · Independent records, field healing and companion rewards, practice isolation and return"
           << endl;
}
