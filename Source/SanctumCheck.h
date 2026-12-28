#pragma once
struct SanctumFrame {
    JourneyState combat;
    eclipse::Run fight;
    eclipse::Archive archive;
};
inline Controls sanctumPilot(const Adventure &g) {
    using R = eclipse::Run;
    const auto &r = g.raid;
    Controls c;
    V p = g.hero.p;
    int target = g.target;
    if (target < 0 || g.enemies[target].hp <= 0)
        return c;
    V q = g.enemies[target].p;
    float range = dist(p, q);
    c.turn = heading(q - p) - g.yaw;
    c.forward = range > (g.hero.job == 0 ? 2.73f : 7.15f) ? 1.f : 0.f;
    c.run = true;
    c.skills[0] = true;
    c.skills[1] = range < (g.hero.job == 0 ? 8.3f : 18.f);
    c.skills[2] = range < (g.hero.job == 0 ? 8.3f : 18.f);
    c.skills[3] = g.health < g.maxHP() - 65 || g.party[1].hp <= 0;
    c.potion = g.health < 67 && g.hero.potions > 0;
    c.interrupt = r.pattern == R::Chant && r.wind < .8f;
    if (r.pattern == R::Share) {
        c.turn = heading(r.aim - p) - g.yaw;
        c.forward = dist(p, r.aim) > 2.8f;
        if (c.forward)
            c.skills[1] = false;
    }
    if (r.pattern == R::Halo)
        c.forward = range > 2.8f;
    if (r.wind > 0 && r.wind < .165f && r.unsafe(p)) {
        c.dash = true;
        c.forward = 0;
    }
    return c;
}
inline void verifySanctum(Adventure &g, ostream &report, vector<SanctumFrame> *frames = nullptr) {
    using R = eclipse::Run;
    auto snapshot = [&]() {
        if (frames)
            frames->push_back({static_cast<const JourneyState &>(g), g.raid, g.sanctum});
    };
    auto original = g.sanctum;
    auto before = json(g.hero);
    auto hp = g.health;
    auto party = g.party[1].hp;
    auto count = g.enemies.size();
    auto at = g.hero.p;
    g.sanctum = {};
    g.enterSanctum(true, true, true);
    check(!g.raid.hard && g.trial.active && g.raid.lobby, "Heroic lock");
    snapshot();
    g.tick(1, {});
    check(g.trial.time == 0, "Lobby clock");
    int wins = 0, casts = 0, links = 0, perfect = 0;
    for (int hard = 0; hard < 2; ++hard)
        for (int job : {0, 1, 2})
            for (int fps : {60, 30, 144}) {
                g.hero.job = job;
                g.enterSanctum(true, hard != 0, false);
                bool show = job == 0 && fps == 60;
                if (show)
                    snapshot();
                int flags = 0;
                for (int n = 0; n < 181 * fps && !g.trial.result; ++n) {
                    g.tick(1.f / fps, sanctumPilot(g));
                    auto &r = g.raid;
                    if (!show)
                        continue;
                    int k = r.phase == R::Shards ? 7 + r.seals : r.stun > 1 ? 7 : int(r.pattern);
                    if (k && !(flags & (1 << k)) && (k >= 7 || r.wind < r.total * .56f)) {
                        flags |= 1 << k;
                        snapshot();
                    }
                }
                auto &r = g.raid;
                if (show || g.trial.result != 1)
                    report << "sanctum " << hard << " job " << job << " at " << fps << "Hz " << g.trial.time
                           << "s, result " << g.trial.result << " " << r.reason << " perfect "
                           << g.trial.perfect << " interrupts " << r.interrupts << " links " << r.links
                           << " shards " << r.shattered << " hp " << g.health << endl;
                if (show)
                    snapshot();
                check(g.trial.result == 1 && r.hard == bool(hard) && r.seals == 2 &&
                          r.shattered == (hard ? 6 : 4),
                      "Sanctum victory");
                ++wins;
                casts += r.interrupts;
                links += r.links;
                perfect += g.trial.perfect;
                g.tick(.5f, {});
                check(g.sanctum.scores[hard].wins == wins - 9 * hard, "Single award");
            }
    check(wins == 18 && casts && links && perfect, "Sanctum cast coverage");
    report << "PASS · 18 clears, all three jobs and both tiers at 30/60/144 Hz, " << casts << " interrupts, "
           << links << " shared hits, " << perfect << " perfect dodges" << endl;
    g.enterSanctum(true, false, false);
    for (int i = 0; i < 60 * 80 && !g.trial.result; ++i)
        g.tick(1.f / 60, {});
    check(g.trial.result < 0 && g.sanctum.scores[0].wins == 9, "Idle loss");
    snapshot();
    g.enterSanctum(true, true, false);
    g.trial.time = g.raid.limit();
    g.tick(.01f, {});
    check(g.trial.result < 0, "Enrage timer");
    g.enterSanctum(true, true, false);
    g.dropShield();
    g.raid.ttl = .01f;
    g.tick(.03f, {});
    check(g.trial.result < 0 && g.sanctum.scores[1].wins == 9, "Sanctum shield timer");
    g.leaveSanctum();
    check(!g.raid.active && !g.trial.active && before == json(g.hero) && g.health == hp &&
              g.party[1].hp == party && g.enemies.size() == count && dist(g.hero.p, at) < .001f,
          "Sanctum return");
    report << "PASS · Lobby, heroic lock, idle defeat, enrage and shield loss, journey restoration" << endl;
    fs::path path = "Saved/Validation/SanctumLedger.json";
    auto &book = g.sanctum;
    book.path = path;
    book.stamp = fs::exists(path) ? fs::last_write_time(path) : fs::file_time_type::min();
    book.save();
    int best = book.scores[1].best;
    book.load(path);
    check(!book.blocked && book.earned(1) && book.scores[0].wins == 9 && book.scores[1].best == best,
          "Sanctum reload");
    auto valid = json::parse(ifstream(path));
    for (int i = 0; i < 4; ++i) {
        auto bad = valid;
        if (i == 0)
            bad["scores"][0]["ms"] = -3;
        if (i == 1)
            bad["scores"][1]["wins"] = 0;
        if (i == 2)
            bad["scores"][0] = {{"wins", 0}, {"ms", 0}};
        if (i == 3)
            bad["scores"][0]["wins"] = 1.7;
        ofstream(path) << bad;
        book.load(path);
        book.save();
        check(book.blocked && json::parse(ifstream(path)) == bad, "Protect sanctum data");
    }
    ofstream(path) << valid;
    book.load(path);
    auto saved = static_cast<JourneyState &>(g);
    auto checkRewards = [&](bool trial) {
        g.trial.active = trial;
        g.hero.p = R::center + V{0, 0, -2};
        g.hero.quest = 12;
        g.hero.job = 0;
        g.enemies.back() = Enemy(R::center, 2);
        g.health = 80;
        g.cd[1] = g.cd[2] = g.cd[3] = 3;
        g.perfectDodge();
        check(g.cd[1] == (trial ? 3.f : 1.5f) && g.cd[2] == g.cd[1] && g.cd[3] == g.cd[2],
              "Heroic recharge reward");
        g.strike = {int(g.enemies.size()) - 1, 0, 0, .01f, 13, R::center, rgb(0xaaffff), g.hero.p};
        g.strike.link = 3;
        g.resolve(g.strike, .02f);
        check(g.health == (trial ? 80.f : 88.f), "Combo healing reward");
    };
    checkRewards(false);
    checkRewards(true);
    static_cast<JourneyState &>(g) = move(saved);
    auto conflict = book;
    fs::last_write_time(path, conflict.stamp - chrono::seconds(3));
    conflict.clear(false, 12);
    check(conflict.blocked && json::parse(ifstream(path)) == valid, "Concurrent change protected");
    g.sanctum = original;
    report << "PASS · Field combo heal, cooldown reduction, practice isolation and concurrent save protection"
           << endl;
    report << "PASS · Sanctum ledger, best times, malformed records protected" << endl;
}
