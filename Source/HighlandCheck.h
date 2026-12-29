#pragma once
#include "RedmoonCheck.inl"
#include "EmberCheck.inl"
#include "VanguardCheck.inl"
#include "FlotillaCheck.inl"
#include "SkyCheck.inl"
#include "GalesCheck.inl"
constexpr int rangeScreens = 233;
inline void rangeFrame(Interface &ui, int i) {
    auto &g = ui.g;
    auto &r = g.trek;
    if (i == 0) {
        g.openRange({});
        return;
    }
    r.map = r.pause = r.help = r.hidden = false;
    r.notice = r.regionTime = 0;
    g.grounded = true;
    g.glide = g.riding = false;
    g.yaw = 0;
    g.pitch = .17f;
    g.zoom = 8.9f;
    int site = i <= 9 ? (i - 1) * 10 : 0;
    auto q = g.continent.sites[site].p;
    g.hero.p = g.continent.ground(q.x, q.z + 23);
    g.face = 0;
    if (i >= 2 && i <= 9) {
        g.hero.p = q + V{52, 118, -179};
        g.hero.p.y = max(g.hero.p.y, g.continent.height(g.hero.p.x, g.hero.p.z) + 105);
        g.glide = true;
        g.grounded = false;
        g.pitch = .39f;
        g.yaw = -.21f;
    }
    if (i == 10) {
        r.map = true;
        r.selected = 10;
    }
    if (i == 11) {
        r.map = true;
        r.mapCenter = q;
        r.mapZoom = 5;
    }
    if (i == 12) {
        r.help = true;
    }
    if (i == 13) {
        g.hero.p = g.continent.sites[3].p + V{0, 0, -6};
        g.riding = true;
    }
    if (i == 14) {
        g.hero.p = g.continent.sites[6].p + V{0, 0, -8};
        g.enemies[0].strike = g.hero.p;
        g.enemies[0].wind = .73f;
        r.enemy = 0;
        g.pitch = .39f;
    }
    if (i == 15) {
        r.enemy = -1;
        g.hero.p = g.continent.sites[8].p + V{0, 0, -7};
    }
    if (i == 16) {
        g.hero.p = g.continent.ground(600, -700);
        g.yaw = -1.19f;
    }
    if (i == 17) {
        g.hero.p = {0, 431, -2020};
        g.glide = true;
        g.grounded = false;
        g.pitch = .22f;
    }
    if (i == 18) {
        r.sky.set(1);
        g.hero.p = {1070, 594, -1300};
        g.yaw = -.74f;
        g.pitch = .27f;
        g.glide = true;
        g.grounded = false;
        r.hidden = true;
    }
    if (i == 19) {
        r.sky.set(0);
        r.pause = true;
    }
    if (i == 20) {
        g.hero.p = {0, 1170, 3270};
        g.yaw = pi;
        g.pitch = .28f;
        g.glide = true;
        g.grounded = false;
    }
    r.region = g.continent.nearby(g.hero.p).zone;
    r.nearSite = g.closestSite();
    if (dist(g.hero.p, g.continent.sites[r.nearSite].p) > 10)
        r.nearSite = -1;
    g.face = g.yaw;
}
inline void verifyRange(Adventure &g, ostream &report) {
    using namespace upland;
    auto before = json(g.hero);
    auto &r = g.trek;
    g.openRange({});
    skyClockTest(g, report);
    verifyCapital(g, report);
    auto &land = g.continent;
    size_t dry = 0;
    float high = 0;
    for (int i = 0; i < 2048; i++)
        for (int j = 0; j < 2048; j++) {
            float y = land.h(i, j);
            dry += y > 0;
            high = max(y, high);
        }
    check(dry > 2600000 && high > 1000, "Continental terrain size");
    for (int k = 0; k < 2; k++) {
        check(land.ridgeCount[k] > 20 && land.ridgeRise[k] > 10, "Terrain relief missing");
        report << "PASS · " << continents[k] << " " << land.ridgeCount[k] << " ridges, " << land.ridgeCells[k]
               << " raised grid points, maximum lift " << land.ridgeRise[k] << " m" << endl;
    }
    report << land.ruins.size() << " fixed placements" << endl;
    report << "PASS · Wind plate 67.108864 km2, land " << dry * .000016 << " km2, elevation " << high << " m"
           << endl;
    check(!g.rangeWarp(10) && g.rangeWarp(0) && !g.rangeWarp(3), "Waystone unlock gate");
    for (int fps : {30, 60, 144}) {
        float dt = 1.f / fps;
        g.rangeWarp(0);
        Input c;
        c.up = 1;
        c.run = true;
        c.ride = true;
        for (int i = 0; i < fps; ++i) {
            g.rangeTick(dt, c);
            c.ride = false;
        }
        check(g.riding && g.hero.p.z > land.sites[0].p.z + 33, "Ride out");
        c.wing = true;
        c.rise = true;
        c.dash = true;
        V launch = g.hero.p;
        for (int i = 0; i < fps * 151; ++i) {
            g.rangeTick(dt, c);
            c.wing = c.dash = false;
            check(g.hero.p.y + .01f >= land.height(g.hero.p.x, g.hero.p.z), "Terrain collision");
        }
        check(g.glide && g.hero.p.z > 4090 && g.hero.p.z < 4096 && g.hero.p.y == 1580 &&
                  dist(g.hero.p, launch) > 5600,
              "Cross continent to northern boundary");
        c = {};
        c.dive = true;
        for (int i = 0; i < fps * 38; ++i)
            g.rangeTick(dt, c);
        check(g.grounded && g.hero.p.y == 0, "Surface landing");
        c = {};
        c.side = 1;
        c.run = true;
        for (int i = 0; i < fps; i++)
            g.rangeTick(dt, c);
        check(g.hero.p.x > 10, "Water traversal");
    }
    report << "PASS · Ride, boost flight across 5.8 km, northern limit, descent, water at 30/60/144 Hz"
           << endl;
    verifyPassage(g, report);
    g.rangeWarp(0);
    for (int i = 0; i < upland::count; i++) {
        auto site = land.sites[i];
        auto p = site.p;
        int type = site.type;
        g.glide = g.riding = false;
        g.grounded = true;
        g.hero.p = land.ground(p.x, p.z - (type == 0 ? 10 : type == 3 ? 4 : 5));
        Input c;
        c.interact = true;
        g.rangeTick(1.f / 60, c);
        if (type == 3) {
            int k = i / 10 * 2 + i % 10 - 6;
            check(r.enemy == k, "Guardian territory");
            g.health = 300;
            g.cd[1] = g.cd[3] = g.evade = 0;
            for (int j = 0; j < 1800 && !r.log.found[i]; j++) {
                c = {};
                c.hit = c.skill = true;
                c.heal = g.health < 215;
                g.rangeTick(1.f / 60, c);
            }
        }
        check(r.log.found[i], format("Site {} failed at {} {}", i, g.hero.p.x, g.hero.p.z));
        if (type == 4)
            check(g.glide && r.boost > 0, "Thermal launch");
        if (type < 2)
            check(g.rangeWarp(i), "Unlocked travel");
    }
    check(r.log.total() == 180 && r.log.total(3) == 36 && r.log.total(2) == 54, "Progress totals");
    report << "PASS · All 180 sites, 54 fast travel points, 54 caches, 36 field guardians, 36 thermals"
           << endl;
    auto path = fs::path("Saved/Validation/HighlandsProgress.json");
    r.log.path = path;
    r.log.stamp = fs::exists(path) ? fs::last_write_time(path) : fs::file_time_type::min();
    g.markRange(land.sites[43].p);
    g.rangeSave();
    Record copy;
    copy.load(path, land);
    check(!copy.blocked && copy.total() == 180 && copy.marked && dist(copy.pin, r.log.pin) < .1f &&
              dist(copy.where, g.hero.p) < .1f,
          "Expedition save");
    g.leaveRange();
    check(!g.suspended && json(g.hero) == before && !r.active, "Field state");
    ofstream(path) << "{broken";
    copy.load(path, land);
    copy.save();
    check(copy.blocked && fs::file_size(path) == 7, "Broken ledger protection");
    g.openRange({});
    g.hero.p = land.sites[6].p + V{0, 0, 3};
    for (int i = 0; i < 1200 && dist(g.hero.p, land.sites[6].p) < 15; i++)
        g.rangeTick(1.f / 60, {});
    check(dist(g.hero.p, land.sites[0].p) < 16 && g.health == 300 && !r.log.found[6],
          "Knockout to last tower");
    g.leaveRange();
    verifyHeart(g, report);
    verifySiege(g, report);
    verifyFleet(g, report);
    report << "PASS · Expedition reload, malformed data protection, field restoration and knockout" << endl;
}

inline void highlandsKeys(int i) {
    auto &io = ImGui::GetIO();
    for (auto [frame, k] : initializer_list<pair<int, ImGuiKey>>{
             {22, ImGuiKey_O},       {24, ImGuiKey_R},  {26, ImGuiKey_E},       {28, ImGuiKey_Q},
             {30, ImGuiKey_M},       {32, ImGuiKey_C},  {34, ImGuiKey_R},       {38, ImGuiKey_Enter},
             {40, ImGuiKey_H},       {42, ImGuiKey_H},  {44, ImGuiKey_Escape},  {46, ImGuiKey_X},
             {48, ImGuiKey_O},       {50, ImGuiKey_M},  {52, ImGuiKey_Tab},     {54, ImGuiKey_J},
             {56, ImGuiKey_M},       {58, ImGuiKey_G},  {81, ImGuiKey_M},       {83, ImGuiKey_B},
             {85, ImGuiKey_Enter},   {87, ImGuiKey_F},  {101, ImGuiKey_3},      {103, ImGuiKey_F},
             {105, ImGuiKey_Escape}, {107, ImGuiKey_B}, {109, ImGuiKey_M},      {111, ImGuiKey_N},
             {113, ImGuiKey_Enter},  {115, ImGuiKey_F}, {136, ImGuiKey_L},      {138, ImGuiKey_H},
             {140, ImGuiKey_H},      {142, ImGuiKey_F}, {144, ImGuiKey_W},      {146, ImGuiKey_V},
             {162, ImGuiKey_F},      {164, ImGuiKey_3}, {166, ImGuiKey_Q},      {168, ImGuiKey_2},
             {170, ImGuiKey_1},      {172, ImGuiKey_4}, {174, ImGuiKey_Escape}, {176, ImGuiKey_B}}) {
        if (i == frame || i == frame + 1)
            io.AddKeyEvent(k, i == frame);
    }
    if (i >= 178 && i <= 185) {
        if (i >= 182)
            io.AddKeyEvent(ImGuiMod_Shift, i % 2 == 0);
        io.AddKeyEvent(ImGuiKey_F10, i % 2 == 0);
    }
    if (i == 24 || i == 30)
        io.AddKeyEvent(ImGuiKey_W, i == 24);
    if (i == 36 || i == 37) {
        float u = min(io.DisplaySize.x / 1540.f, io.DisplaySize.y / 900.f);
        io.AddMousePosEvent(io.DisplaySize.x * .5f - (216 + (4096 + 156) * 762 / 16384.f) * u,
                            io.DisplaySize.y * .5f + 272 * 762 / 16384.f * u);
        io.AddMouseButtonEvent(0, i == 36);
    }
}
inline void checkRangeInput(Interface &ui, int i, ostream &report) {
    auto &g = ui.g;
    auto &r = g.trek;
    if (i == 163)
        check(r.fleet.active && !r.fleet.lost && r.fleet.cargo == 100, "F retry");
    if (i == 165)
        check(r.fleet.recovered == 1 && r.fleet.plating == 4, "3 salvage");
    if (i == 167)
        check(r.fleet.shield > 0, "Q barrier");
    if (i == 169)
        check(r.fleet.salvo > 0 && r.fleet.foes[0].hp == 138, "2 volley");
    if (i == 171)
        check(r.fleet.gun > 0, "1 cannon");
    if (i == 173)
        check(r.fleet.repair > 0 && r.fleet.cargo == 100 && r.fleet.blocks == 1,
              "4 repair after shield and hit");
    if (i == 175)
        check(r.pause && r.fleet.active, "Fleet pause");
    if (i == 177) {
        check(!r.fleet.aboard && !r.pause && dist(g.hero.p, g.continent.sites[r.log.home].p) < 15,
              "Port recall");
        report << "PASS · F retry, 3 salvage, Q barrier, 2 salvo, 1 cannon, 4 repair, Esc B recall" << endl;
    }
    if (i == 137)
        check(!r.map && r.fleet.aboard && !r.fleet.active, "Chart launch");
    if (i == 139)
        check(r.help, "Sailing help");
    if (i == 143)
        check(r.fleet.active && r.fleet.follow, "Escort begins");
    if (i == 145)
        check(!r.fleet.follow, "W manual override");
    if (i == 147) {
        check(r.fleet.follow, "V resume following");
        report << "PASS · L sailing, H notebook, F launch, W manual, V follow" << endl;
    }
    if (i == 22)
        check(r.active, "O entry");
    if (i == 25)
        check(g.riding && g.running, "R ride");
    if (i == 27)
        check(g.glide && !g.riding, "E glide");
    if (i == 29)
        check(r.boost > 0, "Q airborne burst");
    if (i == 32)
        check(r.map && r.mapZoom == 4, "C locate");
    if (i == 35)
        check(r.mapZoom == .5f, "World map");
    if (i == 53)
        check(r.map && r.mapCenter.x == 8192 && !upland::plate(g.hero.p), "Tab preview only");
    if (i == 55)
        check(!r.map && r.log.home == 90 && upland::plate(g.hero.p), "J to Redmoon");
    if (i == 59) {
        check(!r.map && r.lane == -1 && g.glide && r.autorun, "G over the strait");
        report << "PASS · Tab map preview, J continental jump, G flight route" << endl;
    }
    if (i == 84)
        check(r.map && r.selected == upland::focusBoss, "B selects Heart on map");
    if (i == 86)
        check(!r.map && upland::atAltar(g.hero.p), "Enter to altar");
    if (i == 88) {
        check(r.heart.active && g.grounded, "F starts fight");
        report << "PASS · M, B, Enter, F field boss input" << endl;
    }
    if (i == 102)
        check(r.heart.heroic && !r.heart.active, "3 selects heroic after win");
    if (i == 104)
        check(r.heart.active && r.heart.heroic && r.heart.life() == 8100, "F starts heroic");
    if (i == 106)
        check(r.pause && r.heart.active, "Pause Heart");
    if (i == 108) {
        check(!r.heart.active && dist(g.hero.p, g.continent.sites[r.log.home].p) < 15,
              "B returns to an unlocked site");
        report << "PASS · Heroic unlock via 3, F, pause and retreat to prior tower" << endl;
    }
    if (i == 112)
        check(r.map && upland::fortIndex(r.selected) == 0, "N next island");
    if (i == 114)
        check(!r.map && upland::fortFloor(g.hero.p) == 0, "Enter island");
    if (i == 116) {
        check(r.siege.active && r.siege.site == 0, "F starts battery");
        report << "PASS · N, Enter, F on offshore battery" << endl;
    }
    if (i == 37)
        check(r.selected == 10, format("Map click expected 10, found {}", r.selected));
    if (i == 39)
        check(!r.map && r.log.marked && dist(r.log.pin, g.continent.sites[10].p) < .1f, "Map selection");
    if (i == 40)
        check(r.help, "Guide");
    if (i == 44)
        check(r.pause, "Pause");
    if (i == 46) {
        check(!r.active && !g.suspended, "Exit");
        report << "PASS · O, R, W, E, Q, M, C, map click, Enter, H, pause and X return" << endl;
    }
}
