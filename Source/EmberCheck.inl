// Run from the south steps with unupgraded equipment. All movement and hits go through rangeTick.
inline void verifyHeart(Adventure &g, ostream &report) {
    using namespace upland;
    auto before = json(g.hero);
    g.openRange({});
    auto &r = g.trek;
    auto &a = r.heart;
    Input start;
    start.interact = true;
    g.goHeart();
    for (int i = -30; i <= 30; ++i)
        for (int j = -30; j <= 30; ++j)
            if (i * i + j * j <= 900)
                check(g.continent.height(altar.x + i, altar.z + j) == altar.y, "Altar footing");
    a.heroic = true;
    g.rangeTick(.016f, start);
    check(a.active && !a.heroic, "Heroic is locked on a fresh record");
    r.pause = true;
    g.rangeTick(.2f, {});
    check(a.elapsed == 0, "Paused during challenge");
    r.pause = false;
    Input air;
    air.wing = air.ride = air.jump = true;
    g.rangeTick(.016f, air);
    check(!g.riding && g.grounded && !g.glide, "No flight bypass");
    g.hero.p = altar + V{0, 0, -5};
    a.set(Heart::Surge, .02f);
    g.rangeTick(.025f, {});
    check(g.health == 219, "Close hit");
    a.set(Heart::Halo, .02f);
    g.rangeTick(.025f, {});
    check(g.health == 219, "Inside ring safe");
    a.angle = 0;
    a.set(Heart::Beams, .02f);
    Input dodge;
    dodge.dash = true;
    g.rangeTick(.025f, dodge);
    check(g.health == 219 && g.counter > 0, "Timed evasion");
    a.set(Heart::Seal, .02f);
    a.phase = 1;
    a.seals = 1;
    a.rune = altar + V{0, 0, 13};
    g.rangeTick(.025f, start);
    check(g.health == 108 && a.cast == Heart::Seal, "Missed seal hurts and remains");
    for (int i = 0; i < 500 && a.active; ++i)
        g.rangeTick(.025f, {});
    check(!a.active && !r.log.bestMs[0] && g.health == 300 && atAltar(g.hero.p), "KO, no free reward");
    g.rangeTick(.016f, start);
    a.elapsed = a.limit() - .01f;
    g.rangeTick(.016f, {});
    check(!a.active && !r.log.bestMs[0], "Enrage timeout");
    g.rangeTick(.016f, start);
    Input flee;
    flee.up = -1;
    for (int j = 0; j < 120 && a.active; ++j)
        g.rangeTick(1.f / 60, flee);
    check(!a.active && !r.log.bestMs[0], "Leave via rim");
    report << "PASS · Altar footing, pause, lockout, evasion, missed seal, knockout, timeout and retreat"
           << endl;
    for (int job = 0; job < 3; ++job)
        for (int hz : {30, 60, 144}) {
            r.log.bestMs = {};
            g.hero.job = job;
            for (int n = 0; n < 2; n++) {
                g.goHeart();
                a.heroic = n == 1;
                float dt = 1.f / hz;
                g.rangeTick(dt, start);
                int broken = 0, mask = 0;
                check(a.active && a.heroic == bool(n), "Difficulty");
                for (int frame = 0; frame < hz * 101 && a.active; ++frame) {
                    Input c;
                    mask |= 1 << a.cast;
                    c.run = true;
                    c.hit = c.skill = true;
                    c.heal = g.health <= 198;
                    V goal = altar + V{0, 0, -5.1f};
                    if (a.cast == Heart::Seal) {
                        goal = a.rune;
                        if (dist(g.hero.p, goal) < 2.82f) {
                            c.interact = true;
                            ++broken;
                        }
                    }
                    auto delta = flat(goal - g.hero.p);
                    if (delta.length() > .24f) {
                        c.up = dot(delta.unit(), dir(g.yaw));
                        c.side = dot(delta.unit(), dir(g.yaw + pi / 2));
                    }
                    if (a.exposed(g.hero.p) && a.remain < .17f && g.dodge <= 0) {
                        c.dash = true;
                        c.up = 0;
                        c.side = 1;
                    }
                    g.rangeTick(dt, c);
                }
                check(!a.active && a.finish > 0 && r.log.bestMs[n] && broken == 2 + 2 * n && a.phase == 2 &&
                          mask == 63,
                      format("Heart {} {} Hz hp {} broken {} time {}", n, hz, a.hp, broken, a.elapsed));
                report << "PASS · Heart " << (n ? "heroic" : "normal") << " job " << g.hero.job << " at "
                       << hz << " Hz, " << a.elapsed << "s, " << broken << " seals, spell mask " << mask
                       << endl;
            }
        }
    auto file = fs::path("Saved/Validation/EmberProgress.json");
    r.log.path = file;
    r.log.stamp = fs::exists(file) ? fs::last_write_time(file) : fs::file_time_type::min();
    g.rangeSave();
    Record copy;
    copy.load(file, g.continent);
    check(!copy.blocked && copy.bestMs == r.log.bestMs && copy.total() == 1, "Both clears saved separately");
    auto v2 = json::parse(ifstream(file));
    v2.erase("heart");
    ofstream(file) << v2.dump();
    copy.load(file, g.continent);
    check(!copy.blocked && !copy.bestMs[0] && copy.total() == 1, "Pre-Heart two-continent file");
    r.log.stamp = fs::last_write_time(file);
    g.rangeSave();
    g.rangeWarp(0);
    Input c;
    c.dash = true;
    g.rangeTick(.015f, c);
    check(g.dodge == 1.45f, "Reduced dodge cooldown");
    c.wing = true;
    g.rangeTick(.015f, c);
    check(r.boostCd == 4.f, "Reduced flight cooldown");
    g.leaveRange();
    check(json(g.hero) == before && !g.trek.active, "Unchanged journey after heart");
    report << "PASS · Heart best times, two perks across continents, unmodified journey" << endl;
}
inline void heartFrame(Interface &ui, int i) {
    using namespace upland;
    auto &g = ui.g;
    auto &r = g.trek;
    auto &a = r.heart;
    r.hidden = r.map = false;
    if (i >= 90 && i <= 95) {
        g.hero.p = altar + V{0, 0, -8};
        g.yaw = g.face = 0;
        g.pitch = .57f;
        g.zoom = 19;
        r.notice = 0;
        a.active = true;
        a.elapsed = (i - 89) * 4.15f;
        a.angle = .45f;
        a.target = g.hero.p;
        a.hp = 5100 - (i - 90) * 350;
        a.impact = 0;
        a.heroic = false;
        a.set(Heart::Cast(i - 89), 2.5f);
        if (i >= 94) {
            a.phase = 1;
            a.seals = 1;
            a.seal();
            a.hp = 3600;
        }
        if (i == 95)
            g.hero.p = a.rune;
        a.remain = 1.1f;
        return;
    }
    if (i == 96) {
        a.elapsed = 29.83f;
        a.hp = 0;
        g.finishHeart(true);
        a.finish = 4.22f;
        return;
    }
    if (i == 97) {
        g.goHeart();
        a.heroic = true;
        Input c;
        c.interact = true;
        g.rangeTick(.016f, c);
        g.hero.p = altar + V{0, 0, -6};
        a.castNext(g.hero.p);
        a.remain = .51f;
        return;
    }
    g.goHeart();
    r.hidden = true;
    if (i == 98) {
        g.hero.p = altar + V{-45, 35, -22};
        g.yaw = g.face = 1.09f;
        g.pitch = .39f;
        g.glide = true;
        g.grounded = false;
    }
    if (i == 99) {
        g.hero.p = altar + V{-17, 0, -8};
        g.yaw = g.face = 1.13f;
        g.pitch = -.09f;
        g.zoom = 8.4f;
    }
}