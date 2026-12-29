inline upland::Input fleetGunner(const upland::Fleet &s) {
    upland::Input c;
    c.hit = c.skill = true;
    c.heal = s.cargo <= 76;
    c.dash = s.enemies() && s.alarm < 1.15f;
    return c;
}
inline void verifyFleet(Adventure &g, ostream &report) {
    using namespace upland;
    auto before = json(g.hero);
    g.openRange({});
    auto &r = g.trek;
    auto &s = r.fleet;
    Input start;
    start.interact = true;
    Input leave;
    leave.wing = true;
    Input drive;
    drive.up = 1;
    drive.run = true;
    for (int i = 0; i <= channelLength(); i += 2) {
        V p = alongChannel(float(i));
        check(g.canSail(p) && g.canSail(p + dir(channelCourse(float(i)) + pi / 2) * 12),
              "Shipping lane clearance");
    }
    g.goFort(0);
    g.goFleet(true);
    check(!s.aboard, "Drydock rejected");
    g.goFleet();
    auto origin = g.hero.p;
    for (int i = 0; i < 450; i++)
        g.rangeTick(1.f / 60, drive);
    check(dist(origin, g.hero.p) > 360 && !s.active && fortNear(g.hero.p, 185) < 0,
          "Manual boost outside docking radius");
    g.rangeTick(.016f, leave);
    check(!s.aboard, "Disembark at sea");
    origin = g.hero.p;
    g.goFleet(true);
    check(s.aboard && dist(g.hero.p, origin) < .01f, "Board at same location");
    g.hero.p = channel[0];
    s.course = heading(forts[0] - g.hero.p);
    for (int i = 0; i < 360; i++)
        g.rangeTick(1.f / 60, drive);
    check(g.canSail(g.hero.p) && dist(g.hero.p, forts[0]) > 55 && s.throttle < 1, "Reef collision");
    g.rangeTick(.016f, leave);
    check(fortFloor(g.hero.p) == 0, "Battery landing");
    g.goFleet();
    g.rangeTick(.016f, start);
    drive.up = -1;
    for (int i = 0; i < 300; i++)
        g.rangeTick(1.f / 60, drive);
    check(s.waiting && !s.follow && s.sailed < 120, "Straggler hold");
    r.pause = true;
    float elapsed = s.elapsed;
    g.rangeTick(.08f, start);
    check(s.elapsed == elapsed, "Fleet pause");
    r.pause = false;
    s.follow = true;
    g.rangeTick(.016f, leave);
    check(s.aboard && s.active, "No disembark in mission");
    for (int i = 0; i < 5000 && !s.lost; i++)
        g.rangeTick(1.f / 60, {});
    check(s.lost && !s.active && !s.cargo && !r.log.fleetMs, "Unprotected tender sinks");
    report << "PASS · Manual boost, reef guard, free boarding, dock, lag hold, pause, unprotected loss"
           << endl;
    for (int hz : {30, 60, 144}) {
        float dt = 1.f / hz;
        g.rangeTick(dt, start);
        check(s.active && s.follow && s.cargo == 100 && !s.sailed, "Fresh convoy");
        array<int, 4> count{};
        for (int i = 0; i < hz * 250 && s.active; i++) {
            if (s.enemies())
                count[s.stage] = max(count[s.stage], s.enemies());
            Input play = fleetGunner(s);
            if (hz == 144)
                play.heal = s.cargo < 100;
            if (hz == 60)
                play.heal = false;
            if (hz != 30 && s.supplyTarget(g.hero.p) >= 0) {
                auto box = supplyCrate(s.supplyTarget(g.hero.p));
                play.salvage = dist(g.hero.p, box) < 30;
            }
            g.rangeTick(dt, play);
            if (!g.canSail(g.hero.p) || !g.canSail(s.tender) || s.waiting || (!s.follow && s.active))
                throw runtime_error(format("Channel contact, {:.1f}m, stage {}", s.sailed, s.stage));
        }
        report << "Fleet " << hz << " Hz, " << s.sailed << " m, " << s.elapsed << " s, " << s.cargo << "%, "
               << s.recovered << " crates, " << s.sunk << " sunk, " << s.blocks << " deflections" << endl;
        check(s.won && s.blocks > 0 && s.sunk == 14 && s.stage == 4 && count == array<int, 4>{2, 3, 4, 5} &&
                  r.log.fleetMs > 0,
              "Escort victory");
        // Two unblocked flagship volleys cost 48. Ten plates absorb 40; a late repair restores the rest.
        check(s.recovered == (hz == 30 ? 0 : 10) && s.plating == 0, "Supply recovery and armor");
        check(s.cargo == (hz == 30 ? 76 : hz == 60 ? 92 : 100), "Repair and residual hull damage");
        report << "PASS · Four blockades incl flagship at " << hz << " Hz" << endl;
    }
    g.rangeTick(.016f, leave);
    check(!s.aboard && fortFloor(g.hero.p) == 2, "Final landing");
    g.rangeTick(.016f, start);
    g.health = 190;
    Input heal;
    heal.heal = true;
    g.rangeTick(.016f, heal);
    check(g.cd[3] == 7 && g.health == 283, "Supply perk applies only to forts");
    auto file = fs::path("Saved/Validation/FlotillaProgress.json");
    r.log.path = file;
    r.log.stamp = fs::exists(file) ? fs::last_write_time(file) : fs::file_time_type::min();
    g.rangeSave();
    r.log.path.clear();
    Record fresh;
    fresh.load(file, g.continent);
    check(!fresh.blocked && fresh.fleetCargo == r.log.fleetCargo && fresh.fleetMs == r.log.fleetMs,
          "Fleet medals");
    auto saved = json::parse(ifstream(file));
    saved.erase("escort");
    ofstream(file) << saved.dump();
    fresh.load(file, g.continent);
    check(!fresh.blocked && !fresh.fleetMs, "v36 compatible");
    saved["escort"] = {10000, 101};
    ofstream(file) << saved.dump();
    fresh.load(file, g.continent);
    check(fresh.blocked, "Corrupt escort save blocked");
    g.goFleet();
    g.rangeWarp(0);
    check(!s.aboard && g.zoom < 11, "Fleet recall");
    g.leaveRange();
    check(json(g.hero) == before, "Journey restored");
    report << "PASS · Arrival, fort support, best cargo/time, v36 migration, malformed record, restoration"
           << endl;
}
// Record a continuous playthrough. No fabricated combat state for the screenshots.
inline void fleetFrame(Interface &ui, int frame) {
    auto &g = ui.g;
    auto &r = g.trek;
    auto &s = r.fleet;
    auto advance = [&](auto reached, bool defend = true) {
        for (int i = 0; i < 12000 && s.active && !reached(); ++i)
            g.rangeTick(1.f / 60, defend ? fleetGunner(s) : upland::Input{});
        check(reached(), format("Fleet frame {}", frame));
    };
    if (frame == 164)
        advance([&] { return s.sailed >= 185; }, false);
    if (frame == 166)
        advance([&] { return s.enemies() && s.alarm < 1.3f; }, false);
    if (frame == 172)
        advance([&] { return s.cargo < 100; }, false);
    if (frame == 148)
        advance([&] { return s.sailed >= 165; });
    if (frame == 149) {
        advance([&] { return s.sailed >= 180; });
        upland::Input hook;
        hook.salvage = true;
        g.rangeTick(.016f, hook);
        check(s.plating == 4, "Salvage key at sea");
        r.hidden = true;
        s.swing = -.98f;
        g.rangeTick(.016f, {});
    }
    if (frame == 150) {
        r.hidden = false;
        s.swing = 0;
        advance([&] { return s.enemies() && s.alarm < 1.17f; }, false);
    }
    if (frame == 151) {
        for (int j = 0; j < 26; j++)
            g.rangeTick(1.f / 60, fleetGunner(s));
    }
    if (frame == 152)
        advance([&] { return s.stage == 1 && s.sailed > 1040; });
    if (frame == 153) {
        advance([&] { return s.stage == 1 && s.enemies(); });
        r.sky.set(1);
    }
    if (frame == 154) {
        advance([&] { return s.stage == 2 && s.enemies(); });
        r.sky.set(0);
    }
    if (frame == 155) {
        advance([&] { return s.stage == 3 && s.enemies(); });
    }
    if (frame == 156)
        advance([&] { return s.shield > 0 && s.alarm < .52f; });
    if (frame == 157) {
        r.hidden = true;
        s.swing = .57f;
        g.rangeTick(.016f, {});
    }
    if (frame == 158) {
        r.hidden = false;
        s.swing = 0;
        advance([&] { return s.stage == 3 && s.enemies() == 1; });
    }
    if (frame == 159)
        advance([&] { return s.won; });
    if (frame == 160) {
        upland::Input c;
        c.wing = true;
        g.rangeTick(.016f, c);
    }
    if (frame == 161) {
        g.goFleet();
        upland::Input c;
        c.interact = true;
        g.rangeTick(.016f, c);
        advance([&] { return s.lost; }, false);
        for (int i = 0; i < 101; i++)
            g.rangeTick(1.f / 60, {});
    }
}
