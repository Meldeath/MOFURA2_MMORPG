#pragma once
inline convoy::Input escortPilot(const convoy::Run &a) {
    using R = convoy::Run;
    convoy::Input in;
    V p = a.boat.pos(), goal = {0, 0, 3.2f};
    float best = 999, danger = 100.f;
    for (auto &e : a.foes) {
        float d = dist(e.p, R::center), cost = d;
        if (e.kind == R::Ram || e.kind == R::Mine)
            danger = min(danger, d);
        if (e.kind == R::Crown)
            cost -= 6;
        if (cost < best) {
            goal = e.kind == R::Crown ? V{e.p.x * .41f, 0, 4.36f} : V{e.p.x * .58f, 0, 3.65f};
            best = cost;
        }
    }
    for (auto &b : a.missiles)
        danger = min(danger, dist(b.p, R::center));
    for (auto &b : a.blasts)
        if (b.delay < 70 && dist(b.p, R::center) < 4)
            danger = 0;
    if (!a.cooldown && danger < 8 && dist(p, R::center) < a.radius() - .24f)
        in.shield = true;
    if (a.offered && a.supply.z > 1.5f && a.stage != 2)
        goal = a.supply;
    if (!a.cooldown && danger < 9)
        goal = {0, 0, 2.67f};
    if (dist(p, goal) > .57f)
        in.move = goal - p;
    in.fire = true;
    in.salvo = a.charge == R::maxCharge;
    return in;
}

inline void verifyConvoy(ostream &report, vector<convoy::Run> *frames = nullptr) {
    using R = convoy::Run;
    auto mute = [](auto...) {};
    R a;
    auto capture = [&]() {
        if (frames)
            frames->push_back(a);
    };
    a.open();
    capture();
    for (bool shooting : {false, true}) {
        a.start();
        for (int j = 0; j < 6000 && !a.finished(); ++j) {
            if (a.state == R::Refit)
                a.choose(1);
            a.tick(1.f / 60, {{}, shooting}, mute);
        }
        check(a.state == R::Lost && !a.caravan, "Convoy unattended defeat");
    }
    capture();
    a.start();
    check(!a.ticks && !a.wounds && !a.kills && a.caravan == 12 && a.hull == 6, "Convoy reset");
    a.tick(1.f / 300, {{}, false, false, true}, mute);
    a.tick(1.f / 120, {}, mute);
    check(a.protects(R::center) && a.ward == a.duration(), "Convoy shield input buffer");
    a.pause();
    a.tick(1.0f, {{1, 0, 0}, true}, mute);
    check(a.ticks == 1 && a.ward == a.duration(), "Convoy frozen");
    a.pause();
    a.missiles.push_back({R::center, {}});
    a.blasts.push_back({R::center, 1});
    a.tick(1.f / 120, {}, mute);
    check(a.guards == 2 && a.charge == 4 && !a.wounds && a.missiles.empty(), "Convoy barrier");
    a.boat.x = 12;
    a.missiles.push_back({a.boat.pos(), {}});
    a.tick(1.f / 120, {{}, false, false, true}, mute);
    check(!a.protects(a.boat.pos()) && a.protects(R::center) && a.hull == 5, "Convoy anchored shield");
    a.ward = 0;
    a.blasts.push_back({R::center, 1});
    a.tick(1.f / 120, {}, mute);
    check(a.wounds == 1 && a.caravan == 11 && !a.choose(3), "Convoy exposed barge");
    a.state = R::Refit;
    a.hull = 1;
    a.caravan = 1;
    check(!a.choose(4) && a.choose(3) && a.service == 1 && a.caravan == 5 && a.hull == 4 && a.stage == 1,
          "Convoy repair cost");
    a.state = R::Refit;
    check(a.choose(2) && a.radius() > 6.8f && a.duration() == 396 && a.stage == 2, "Convoy field upgrade");
    a.age = a.limit() - 1;
    a.tick(1.f / 60, {}, mute);
    check(a.state == R::Lost && a.timeout && a.caravan > 0, "Convoy flagship timeout");
    for (int gear = 0; gear < 4; ++gear) {
        a.open(false, gear);
        a.start();
        a.foes.push_back({R::Gun, {-6, 0, 7}, 20, 20});
        a.foes.push_back({R::Gun, {-4, 0, 7}, 20, 20});
        a.fire(false, mute);
        check(a.reload == (gear == 1 ? 25 : 30) && a.charge == 1, "Convoy repeater");
        a.charge = 8;
        a.fire(true, mute);
        check((a.foes[0].hp + a.foes[1].hp) == (gear == 2 ? 14 : 20) && !a.charge, "Convoy burst area");
        a.hull = 2;
        a.hurt(false, mute);
        check(a.hull == (gear == 3 ? 3 : 1), "Convoy bulkhead");
        a.stun = 0;
        a.hurt(false, mute);
        if (gear == 3) {
            a.stun = 0;
            a.hurt(false, mute);
            check(a.hull == 1 && a.repaired, "Convoy single repair");
        } else
            check(a.state == R::Lost && a.hull == 0, "Convoy hull defeat");
    }
    report << "PASS · Escort defeat, timeout, retry, pause, shield, upgrades, three modules" << endl;
    for (bool early : {false, true}) {
        a.open();
        a.start();
        a.stage = 2;
        a.beginLeg();
        a.nextRam = a.nextMine = a.nextBlast = a.limit();
        for (int j = 0; j < 250; ++j)
            a.tick(1.f / R::hz, {}, mute);
        if (!early)
            capture();
        // First volley targets the barge and the escort. Wait for a round to reach the shield radius.
        for (int j = 0; j < 300 && !a.guards; ++j) {
            bool cast = early ? j == 0 : any_of(a.missiles.begin(), a.missiles.end(), [&](auto &b) {
                return dist(b.p, a.boat.pos()) <= a.radius() + .28f;
            });
            a.tick(1.f / R::hz, {{}, false, false, cast}, mute);
        }
        check(a.guards > 0 && bool(a.reflections) == !early, "Convoy timing window");
        if (!early) {
            a.tick(.14f, {}, mute);
            capture();
        }
        for (int j = 0; j < 100; ++j)
            a.tick(1.f / R::hz, {}, mute);
        check(a.foes.front().hp == a.flagship() - 7 * a.reflections, "Convoy counter damage");
    }
    report << "PASS · Timed missile return, ordinary barrier and counter damage" << endl;
    for (bool hard : {false, true}) {
        a.open(hard);
        a.start();
        a.stage = 2;
        a.beginLeg();
        for (int j = 0; j < a.limit(); ++j) {
            a.grace = a.stun = 10;
            a.tick(1.f / R::hz, {}, mute);
            for (auto &e : a.foes)
                if (e.kind != R::Crown)
                    check(dist(e.p, a.foes.front().p) > 4.3f, "Convoy flagship clearance");
        }
    }
    report << "PASS · Both flagship routes clear of escorts and drifting mines" << endl;
    int runs = 0;
    for (bool hard : {false, true})
        for (int gear = 0; gear < 4; ++gear)
            for (int rate : {30, 60, 144}) {
                a.open(hard, gear);
                a.start();
                bool shots = false, supply = false, shield = false, boss = false, barrage = false,
                     burst = false;
                bool show = frames && rate == 60 && !gear;
                for (int j = 0; j < 110 * rate && !a.finished(); ++j) {
                    if (a.state == R::Refit) {
                        if (show && !hard)
                            capture();
                        check(a.choose(a.stage == 0 ? 1 : 2), "Convoy next leg");
                        continue;
                    }
                    a.tick(1.f / rate, escortPilot(a), mute);
                    check(a.charge >= 0 && a.charge <= 8 && a.caravan <= a.cargo() && a.hull <= a.lives(),
                          "Convoy bounds");
                    if (!show || a.finished())
                        continue;
                    if (hard && a.stage == 2 && (a.age == 392 || a.age == 707 * 2))
                        capture();
                    if (!hard && a.stage == 0 && a.age == 240)
                        capture();
                    if (!hard && !shield && a.ward && a.guards) {
                        shield = true;
                        capture();
                    }
                    if (!hard && !supply && a.offered && a.supply.z < 9) {
                        supply = true;
                        capture();
                    }
                    if (!hard && !shots && a.stage == 1 && a.missiles.size() && !a.rays.empty()) {
                        shots = true;
                        capture();
                    }
                    if (!hard && !boss && a.stage == 2 && a.age >= 208) {
                        boss = true;
                        capture();
                    }
                    if (!barrage && a.stage == 2 && a.blasts.size() > int(hard) && a.blasts[0].delay < 79) {
                        barrage = true;
                        capture();
                    }
                    if (!burst && a.stage == 2 && !a.rays.empty() && a.rays.back().big &&
                        a.rays.back().age > 7) {
                        burst = true;
                        capture();
                    }
                }
                check(a.state == R::Won && a.stage == 2 && a.hull > 0 && a.caravan > 0 && a.guards &&
                          a.bursts && a.power == 1 && a.field == 1,
                      "Convoy guided victory");
                if (show) {
                    int score = a.points();
                    a.tick(.43f, {}, mute);
                    check(a.sinking(), "Convoy victory feedback");
                    if (!hard)
                        capture();
                    a.tick(.88f, {}, mute);
                    check(!a.sinking() && a.points() == score, "Convoy victory score frozen");
                    capture();
                }
                ++runs;
            }
    report << "PASS · " << runs << " victories, normal and abyss, four loadouts at 30/60/144 Hz" << endl;

    fs::path file = "Saved/Validation/ConvoyLedger.json";
    ofstream(file)
        << R"({"version":1,"scores":[{"ms":35000,"wins":2,"flawless":false},{"ms":0,"wins":0,"flawless":false}],"moonbay":{"owned":5,"gear":3,"scores":[{"ms":0,"wins":0,"flawless":false},{"ms":0,"wins":0,"flawless":false}]}})";
    storm::Record book;
    book.load(file);
    check(!book.blocked && book.gear == 3 && !book.reinforced() && !book.charged(), "Convoy v27 ledger");
    check(book.deliver(false, 11900, false) && !book.deliver(false, 10800, true), "Convoy high score");
    book.load(file);
    check(book.reinforced() && !book.charged() && book.convoys[0].wins == 2 && book.convoys[0].flawless &&
              book.convoys[0].best == 11900,
          "Convoy normal unlock");
    bay::Voyage b;
    b.open(true, 5, book.reinforced());
    b.start();
    check(b.hull == 4 && b.layout == 5, "Convoy hull bonus");
    book.deliver(true, 12000, false);
    book.load(file);
    check(book.charged() && book.gear == 3 && book.owned == 5 && book.scores[0].wins == 2,
          "Convoy abyss unlock");
    storm::Raid r;
    r.open(false, false, 3, book.gear, book.charged());
    r.start();
    check(r.charge == 8 && r.gear == 3, "Convoy stacks with beacons");
    auto corrupt = json::parse(ifstream(file));
    corrupt["convoy"][0]["points"] = -1;
    ofstream(file) << corrupt;
    book.load(file);
    book.deliver(false, 14200, false);
    check(book.blocked && json::parse(ifstream(file)) == corrupt, "Convoy malformed ledger protected");
    report << "PASS · v27 migration, high score, perfect cargo, perks, invalid ledger protected" << endl;
}
