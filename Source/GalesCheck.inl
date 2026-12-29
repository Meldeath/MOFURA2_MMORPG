inline void verifyCapital(Adventure &g, ostream &report) {
    using namespace upland;
    auto &land = g.continent;
    V hub = land.sites[10].p;
    V gate = hub + V{0, 0, -24};
    for (V d : {V{-9, 1, 0}, V{9, 1, 0}, V{0, 11, 0}, V{4, 14, 1}}) {
        V moved = land.slide(gate + d) - gate;
        check(!Land::gateBlock(moved, .47f), "Gate piers and overhead clearance");
    }
    for (float x : {-3.f, 0.f, 3.f}) {
        for (int z = -6; z <= 6; z++) {
            V q = gate + V{x, 0, float(z)};
            check(dist(land.slide(q), q) < .02f, "Open south gate");
        }
    }
    report << "PASS · South gate centre, twin columns and overhead flight collision" << endl;
    for (int fps : {30, 60, 144})
        for (bool ride : {false, true}) {
            g.approachCapital();
            g.riding = ride;
            Input run;
            run.up = 1;
            for (int j = 0; j < fps * 10 && g.hero.p.z < hub.z - 10; j++)
                g.rangeTick(1.f / fps, run);
            check(g.trek.nearSite == 10 && dist(g.hero.p, hub) < 11, "Reach capital tower");
            g.riding = false;
        }
    check(!g.trek.log.found[10], "Entrance must not grant travel");
    Input activate;
    activate.interact = true;
    g.rangeTick(1.f / 60, activate);
    check(g.trek.log.found[10] && g.rangeWarp(10), "Capital activation");
    report << "PASS · Walk and ride south avenue at 30/60/144 Hz, interact and warp" << endl;
    g.leaveRange();
    g.openRange({});
}
inline void capitalFrame(Interface &ui, int i) {
    auto &g = ui.g;
    if (i == 208) {
        g.leaveRange();
        g.openRange({});
        g.approachCapital();
        return;
    }
    auto &r = g.trek;
    auto center = g.continent.sites[10].p;
    r.hidden = true;
    r.regionTime = r.notice = 0;
    r.log.marked = false;
    g.clock = 3.4f;
    g.grounded = true;
    g.riding = g.glide = false;
    g.zoom = 5.27f;
    g.yaw = 0;
    g.pitch = -.205f;
    auto standing = [&](float x, float z, float angle, float tilt) {
        g.hero.p = g.continent.ground(center.x + x, center.z + z);
        g.yaw = angle;
        g.pitch = tilt;
    };
    int key = (i - 209) % 4;
    r.sky.set(key);
    if (i < 213)
        standing(0, -51, 0, -.236f);
    else if (i < 217)
        standing(0, -34, 0, -.18f);
    else if (i < 221)
        standing(1, -19, -.22f, -.275f);
    else if (i < 225)
        standing(7, -8, 1.868f, -.174f);
    else if (i < 229) {
        g.hero.p = center + V{47, 71, -118};
        g.glide = true;
        g.grounded = false;
        g.yaw = -.359f;
        g.pitch = .381f;
    } else {
        standing(-4, 14, -2.79f, -.11f);
        g.riding = i == 231;
    }
    g.face = g.yaw;
}
