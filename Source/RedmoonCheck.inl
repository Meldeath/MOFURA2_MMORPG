inline void verifyPassage(Adventure &g, ostream &report) {
    using namespace upland;
    auto &land = g.continent;
    auto &r = g.trek;
    size_t dry = 0;
    float high = 0;
    int west = 0, east = 4096;
    for (int j = 0; j < 2048; ++j)
        for (int i = 0; i < 4096; ++i) {
            float y = land.h(i, j);
            if (y <= 0)
                continue;
            if (i < 2048)
                west = max(west, i);
            else {
                east = min(east, i);
                ++dry;
                high = max(y, high);
            }
        }
    check(dry > 1800000 && high > 1300 && (east - west) * 4 >= 1250, "Redmoon and separating sea");
    report << "PASS · Redmoon dry " << dry * .000016 << " km2, peak " << high
           << " m, coastline separation >= " << (east - west) * 4
           << " m on the 4 m grid, world 134.217728 km2 including ocean" << endl;
    auto file = fs::path("Saved/Validation/HighlandsLegacy.json");
    string mask(90, '0');
    mask[0] = mask[10] = mask[88] = '1';
    ofstream(file) << json{{"version", 1},    {"seen", mask},   {"home", 10}, {"position", {156, 17}},
                           {"pin", {31, 24}}, {"marked", true}, {"yaw", 1}}
                          .dump();
    Record v;
    v.load(file, land);
    check(!v.blocked && v.total() == 3 && v.found[88] && v.home == 10 && v.marked && v.where.x == 156,
          "Legacy load");
    v.found[90] = true;
    v.where = land.sites[90].p;
    v.save();
    v.load(file, land);
    check(!v.blocked && v.total() == 4 && v.total(-1, 1) == 1 && v.found[88] && v.pin.z == 24 &&
              plate(v.where) == 1,
          "Save both plates");
    report << "PASS · Migrated a v1 90-site file, retained home, old progress, new position and pin" << endl;
    for (int hz : {30, 60, 144}) {
        g.rangeWarp(0);
        for (int direction : {1, -1}) {
            g.changePlate(true);
            int crossed = 0;
            for (int i = 0; i < hz * 32; ++i) {
                int old = r.lane;
                g.rangeTick(1.f / hz, {});
                if (r.lane != old && r.boost > 3.4f)
                    ++crossed;
            }
            check(!r.lane && g.glide && crossed == 8 && r.log.marked &&
                      (direction > 0 ? g.hero.p.x > 5255 : g.hero.p.x < 3750),
                  format("Flight {} at {} Hz, {} gates x={}, y={}", direction, hz, crossed, g.hero.p.x,
                         g.hero.p.y));
            for (int j = 0; j < 9 * hz; ++j)
                g.rangeTick(1.f / hz, {});
            check(!r.autorun && land.height(g.hero.p.x, g.hero.p.z) > 0, "Brake over dry land");
        }
    }
    g.changePlate(false);
    check(!g.glide && r.log.home == 90 && r.log.found[90] && plate(g.hero.p) == 1, "East landing");
    g.changePlate(false);
    check(r.log.home == 0 && plate(g.hero.p) == 0, "West landing");
    g.hero.p = land.ground(3776, laneZ);
    g.yaw = pi * .5f;
    Input move;
    move.up = 1;
    for (int i = 0; i < 60 * 106; ++i)
        g.rangeTick(1.f / 60, move);
    check(g.grounded && g.hero.p.x > 5110 && g.hero.p.y == 0, "Cross the water without flight");
    report << "PASS · Flight through 8 gates east and west at 30/60/144 Hz, both ports and water crossing"
           << endl;
}
inline void redmoonFrame(Interface &ui, int i) {
    auto &g = ui.g;
    auto &r = g.trek;
    if (i == 60) {
        for (int n = 0; n < 60 * 10; ++n)
            g.rangeTick(1.f / 60, {});
        return;
    }
    if (i == 61) {
        g.rangeWarp(0);
        g.changePlate(true);
        for (int n = 0; n < 60 * 5; ++n)
            g.rangeTick(1.f / 60, {});
        return;
    }
    if (i == 62) {
        g.rangeWarp(90);
        r.showPlate(1);
        r.map = true;
        return;
    }
    int site = 90 + clamp((i - 63) * 10, 0, 80);
    auto p = g.continent.sites[site].p;
    r.map = r.hidden = r.autorun = r.log.marked = false;
    r.notice = r.regionTime = 0;
    r.nearSite = r.enemy = -1;
    g.glide = true;
    g.grounded = false;
    g.hero.p = p + V{-170, 128, -56};
    g.hero.p.y = max(g.hero.p.y, g.continent.height(g.hero.p.x, g.hero.p.z) + 94);
    g.pitch = .39f;
    g.yaw = 1.21f;
    if (i == 64) {
        g.hero.p = {6948, 271, 149};
        g.yaw = 1.14f;
        g.pitch = .256f;
    }
    if (i == 72) {
        g.hero.p = g.continent.sites[96].p + V{0, 0, -8};
        g.enemies[18].strike = g.hero.p;
        g.enemies[18].wind = .76f;
        r.enemy = 18;
        g.yaw = 0;
        g.glide = false;
        g.grounded = true;
    }
    if (i == 73) {
        g.hero.p = {8260, 1210, -2310};
        g.yaw = .28f;
        g.pitch = .45f;
        r.hidden = true;
    }
    if (i == 74) {
        g.hero.p = {7560, 411, -808};
        g.yaw = -.34f;
        g.pitch = .19f;
        r.sky.set(1);
        r.hidden = true;
    }
    if (i == 75) {
        g.hero.p = {5966, 474, -477};
        g.yaw = 1.29f;
        g.pitch = .16f;
        r.hidden = true;
    }
    if (i == 76) {
        g.hero.p = {8890, 1520, 1550};
        g.yaw = .067f;
        g.pitch = .52f;
        r.hidden = true;
    }
    if (i == 77) {
        g.hero.p = {7063, 242, 195};
        g.yaw = 1.182f;
        g.pitch = .023f;
        r.sky.set(0);
        r.hidden = true;
    }
    if (i == 78) {
        g.hero.p = {7105, 190, 194};
        g.yaw = 1.12f;
        g.pitch = -.038f;
        r.hidden = true;
    }
    if (i == 79) {
        g.hero.p = {8480, 234, -2836};
        g.yaw = 1.015f;
        g.pitch = .235f;
        r.hidden = true;
    }
    r.region = g.continent.nearby(g.hero.p).zone;
    g.face = g.yaw;
}