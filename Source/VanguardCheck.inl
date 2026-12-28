// Integration tests use ordinary movement, action timers and attack range.
inline void verifySiege(Adventure &g, ostream &report) {
    using namespace upland;
    auto before = json(g.hero);
    g.openRange({});
    auto &r = g.trek;
    auto &s = r.siege;
    Input start;
    start.interact = true;
    for (auto q : forts) {
        for (int k = 0; k < 32; k++) {
            auto u = q + dir(tau * k / 32) * 28;
            check(g.continent.height(u.x, u.z) == q.y, "Level deck");
            u = q + dir(tau * k / 32) * 117;
            check(g.continent.height(u.x, u.z) < 0, "Offshore perimeter");
        }
    }
    g.goFort(0);
    g.rangeTick(.016f, start);
    check(s.active, "Battery F");
    check(dist(s.slide(s.turret(0)), s.turret(0)) >= 3.49f && dist(s.slide(forts[2]), forts[2]) > 3.4f,
          "Fort collisions");
    s.units[0].hp = 0;
    check(dist(s.slide(s.turret(0)), s.turret(0)) < .01f, "Destroyed turret passable");
    s.units[0].hp = 875;
    r.pause = true;
    g.rangeTick(.2f, {});
    r.pause = false;
    check(!s.elapsed, "Fort pause");
    Input fly;
    fly.wing = fly.ride = fly.jump = true;
    g.rangeTick(.016f, fly);
    check(g.grounded && !g.riding && !g.glide, "No flight during battle");
    for (int i = 0; i < 1400 && s.active; i++)
        g.rangeTick(.016f, {});
    check(!s.active && !r.log.heldForts(), "Mortar KO");
    g.goFort(1);
    g.rangeTick(.016f, start);
    g.rangeTick(.016f, start);
    check(s.lock > 0 && !s.progress, "Early reflection");
    for (int i = 0; i < 1700 && s.active; i++)
        g.rangeTick(.016f, {});
    check(!s.active && !r.log.heldForts(), "Missed reflection");
    g.goFort(2);
    g.rangeTick(.016f, start);
    for (int i = 0; i < 1100 && s.active; i++)
        g.rangeTick(.016f, {});
    check(!s.active && !s.hull && !r.log.heldForts(), "Broken forge");
    g.goFort(0);
    g.rangeTick(.016f, start);
    Input out;
    out.up = -1;
    out.run = true;
    for (int i = 0; i < 95 && s.active; i++)
        g.rangeTick(.016f, out);
    check(!s.active && !r.log.heldForts(), "Voluntary exit");
    g.goFort(0);
    g.rangeTick(.016f, start);
    s.elapsed = 69.99f;
    g.rangeTick(.02f, {});
    check(!s.active && !r.log.heldForts(), "Siege timeout");
    report << "PASS · Three island perimeters, pause, flight lock, premature input, three loss routes and "
              "deadline"
           << endl;
    for (int job = 0; job < 3; job++)
        for (int hz : {30, 60, 144}) {
            r.log.vanguard = {};
            g.hero.job = job;
            for (int k = 0; k < 3; ++k) {
                int n = (k + job) % 3;
                g.goFort(n);
                float dt = 1.f / hz;
                g.rangeTick(dt, start);
                for (int frame = 0; frame < hz * 72 && s.active; frame++) {
                    Input c;
                    V goal;
                    c.run = true;
                    c.heal = g.health < 208;
                    if (n == 1) {
                        goal = s.pad();
                        c.interact = s.canReflect(g.hero.p);
                    } else {
                        c.hit = c.skill = true;
                        int who = s.nearest(g.hero.p);
                        check(who >= 0, "Live siege target");
                        auto p = s.units[who].p;
                        goal = p + flat(forts[n] - p).unit() * (n == 0 ? 4.f : 2.7f);
                        if (n == 0 && s.wind < .15f && !g.dodge && dist(g.hero.p, s.strike) < 6.3f)
                            c.dash = true;
                    }
                    auto d = flat(goal - g.hero.p);
                    if (d.length() > .26f) {
                        c.up = d.unit().z;
                        c.side = d.unit().x;
                    }
                    if (c.dash) {
                        auto v = flat(forts[n] - g.hero.p).unit();
                        c.up = v.z;
                        c.side = v.x;
                    }
                    g.rangeTick(dt, c);
                }
                check(!s.active && s.finish > 0 && r.log.vanguard[n] && r.log.heldForts() == k + 1,
                      format("Fort {} job {} {} Hz, hp {}, count {}, elapsed {}, hull {}", n, job, hz,
                             g.health, s.progress, s.elapsed, s.hull));
                check(dist(r.log.pin, k == 2 ? altar : forts[r.log.nextFort()]) < .1f, "Pin next operation");
            }
            report << "PASS · Three island wins job " << job << " at " << hz << " Hz, ms "
                   << r.log.vanguard[0] << "/" << r.log.vanguard[1] << "/" << r.log.vanguard[2] << endl;
        }
    auto file = fs::path("Saved/Validation/VanguardProgress.json");
    r.log.path = file;
    r.log.stamp = fs::exists(file) ? fs::last_write_time(file) : fs::file_time_type::min();
    g.rangeSave();
    Record copy;
    copy.load(file, g.continent);
    check(!copy.blocked && copy.vanguard == r.log.vanguard && copy.marked && dist(copy.pin, altar) < 1,
          "Fort progress reload");
    auto saved = json::parse(ifstream(file));
    saved.erase("vanguard");
    ofstream(file) << saved.dump();
    copy.load(file, g.continent);
    check(!copy.blocked && copy.heldForts() == 0, "v35 reload");
    saved["vanguard"] = {0, 46000, 0};
    ofstream(file) << saved.dump();
    copy.load(file, g.continent);
    check(copy.blocked, "Bad fort records");
    r.log.stamp = fs::last_write_time(file);
    g.goHeart();
    g.rangeTick(.016f, start);
    g.hero.p = altar - V{0, 0, 6};
    Input c;
    c.skill = true;
    g.rangeTick(.016f, c);
    auto &a = r.heart;
    check(a.damage == 228, "First island increases 198 to 228");
    a.hp = 3601;
    g.attack = g.cd[1] = 0;
    g.rangeTick(.016f, c);
    check(a.cast == Heart::Seal && a.duration == 9.5f, "Second island extends seal");
    a.remain = .01f;
    g.health = 100;
    g.rangeTick(.016f, {});
    check(a.revived && a.active && g.health == 180, "Third island revives once");
    a.remain = .01f;
    g.health = 100;
    g.rangeTick(.016f, {});
    check(!a.active && a.revived, "No second revive");
    g.leaveRange();
    check(json(g.hero) == before && !r.active, "Journey restored");
    report << "PASS · New and old saves, malformed record, damage buff, extended seals and one revival per "
              "attempt"
           << endl;
}
inline void siegeFrame(Interface &ui, int i) {
    using namespace upland;
    auto &g = ui.g;
    auto &r = g.trek;
    auto &s = r.siege;
    if (i == 117) {
        for (int j = 0; j < 108; j++)
            g.rangeTick(1.f / 60, {});
        return;
    }
    if (i == 118) {
        g.hero.p = forts[0] + V{8, 0, -5};
        Input c;
        c.skill = true;
        g.rangeTick(.016f, c);
        return;
    }
    int n = i <= 121 ? 0 : i <= 126 ? 1 : 2;
    g.goFort(n);
    r.hidden = false;
    if (i == 119 || i == 126 || i == 131) {
        g.hero.p = forts[n] + V{-38, 27, -37};
        g.yaw = g.face = .71f;
        g.pitch = .38f;
        g.glide = true;
        g.grounded = false;
        r.hidden = true;
        return;
    }
    if (i == 120 || i == 125 || i == 130) {
        s.site = n;
        s.elapsed = 19.f + n;
        s.progress = s.goal();
        g.endSiege(true);
        return;
    }
    if (i == 121 || i == 132) {
        r.map = true;
        r.focusFort(i == 121 ? 1 : 2);
        return;
    }
    if (i == 133 || i == 134) {
        g.goHeart();
        if (i == 134) {
            Input c;
            c.interact = true;
            g.rangeTick(.016f, c);
            g.hero.p = altar + V{0, 0, -7};
            r.heart.phase = 1;
            r.heart.seals = 1;
            r.heart.hp = 3600;
            r.heart.seal(2);
        }
        return;
    }
    if (i == 135) {
        r.map = true;
        r.showPlate(1);
        return;
    }
    if (i == 122 || i == 127)
        return;
    Input c;
    c.interact = true;
    g.rangeTick(.016f, c);
    if (i == 123 || i == 124) {
        g.hero.p = forts[1] + V{0, 0, -12};
        s.wind = 2.41f;
        if (i == 124) {
            g.hero.p = s.pad();
            s.wind = .51f;
        }
    } else if (i == 128 || i == 129) {
        g.hero.p = forts[2] + V{2, 0, -10};
        if (i == 129)
            s.launch(2);
        for (int j = 0; j < (i == 128 ? 110 : 311); j++)
            g.rangeTick(1.f / 60, {});
    }
}