#pragma once
// Navigate using the same target, signal and danger radii exposed on the chart.
inline bay::Input salvagePilot(const bay::Voyage &v) {
    bay::Input in;
    auto &cargo = v.boxes[v.target];
    V p = v.boat.pos();
    V aim = v.tow >= 0 ? V{} : cargo.p;
    in.move = aim - p;
    in.boost = in.move.length() > 10;
    in.scan = !cargo.seen && in.move.length() < 17 && !v.cooldown;
    // Pilot waits in sheltered water at each end. Approach the far side of the box so
    // the returning boat has a full tank and a charged ward before the next crossing.
    float r = p.length();
    if (v.tow < 0 && v.wait && r < 7) {
        in.move = {};
        in.boost = false;
    } else if (v.tow < 0 && cargo.seen && in.move.length() < 6.7f) {
        V berth = cargo.p.unit() * max(34.f, cargo.p.length() + .3f);
        in.move = dist(p, berth) < .5f ? V{} : berth - p;
        in.boost = false;
        in.hook = !v.wait && r >= 33.3f && dist(p, cargo.p) < 5.45f;
        if (cargo.p.length() < 29.f) {
            in.move = cargo.p - p;
            in.hook = in.move.length() < 5.4f;
        }
    }
    for (int j = 0; j < v.hazards(); ++j)
        if (dist(v.vortex(j), p) < 5.85f && !v.wait && r < 32.7f)
            in.ward = true;
    return in;
}

inline void verifyBay(ostream &report, vector<bay::Voyage> *frames = nullptr) {
    using B = bay::Voyage;
    auto mute = [](auto...) {};
    B a;
    auto snap = [&]() {
        if (frames)
            frames->push_back(a);
    };
    a.open();
    snap();
    a.start();
    a.tick(.003f, {{}, false, true}, mute);
    a.tick(.012f, {}, mute);
    check(a.ping > 0 && !a.boxes[0].seen, "Bay sonar buffer");
    a.pause();
    int tick = a.ticks;
    a.tick(1, {{1, 0, 1}, true, true, true, true}, mute);
    check(tick == a.ticks && !a.ward && a.hull == 4, "Bay frozen");
    a.pause();
    while (a.state == B::Sailing)
        a.tick(1.f / 30, {}, mute);
    check(a.hull == 4 && a.state == B::Lost && !a.mask && a.elapsed() == 120000, "Bay idle timeout");
    a.start();
    check(!a.ticks && a.fuel == B::fuelMax && !a.cooldown && !a.ping && a.tow < 0, "Bay reset");
    report << "PASS · Bay idle timeout, pause, high refresh input buffer and retry" << endl;
    for (bool ward : {false, true}) {
        a.open();
        a.start();
        auto p = a.vortex(0);
        a.boat.x = p.x;
        a.boat.z = p.z;
        a.boxes[0].p = p + V{2.5f, 0, 0};
        a.boxes[0].seen = true;
        a.tick(1.f / 60, {{}, false, false, true, ward}, mute);
        check(ward ? a.hull == 4 && a.tow == 0 : a.hull == 3 && a.tow < 0 && a.boxes[0].seen && a.safe,
              "Bay guarded impact");
        if (!ward) {
            snap();
            a.tick(1.f / 60, {{}, false, false, true}, mute);
            check(a.tow == 0, "Bay recover line");
        }
    }
    report << "PASS · Bay rope break, recovery and ward protection" << endl;
    int total = 0;
    for (bool hard : {false, true}) {
        int worst = 0;
        for (int rate : {30, 60, 144})
            for (int route = 0; route < 15; ++route) {
                a.open(hard, route);
                a.start();
                bool saveViews = frames && rate == 60 && route == 0;
                int seen = 0;
                for (int i = 0; i <= 121 * rate && !a.done(); ++i) {
                    auto input = salvagePilot(a);
                    a.tick(1.f / rate, input, mute);
                    check(a.boat.pos().length() <= B::radius + .01f && a.fuel >= 0 && a.fuel <= B::fuelMax,
                          "Bay bounds");
                    if (a.tow >= 0)
                        check(!a.banked(a.tow) && a.boxes[a.tow].seen &&
                                  dist(a.boxes[a.tow].p, a.boat.pos()) < 6,
                              "Bay cable limit");
                    if (saveViews) {
                        auto once = [&](bool condition, int bit) {
                            if (condition && !(seen & (1 << bit))) {
                                snap();
                                seen |= 1 << bit;
                            }
                        };
                        once(a.ticks > 40, 0);
                        once(a.ping > 0 && a.ping < 113, 1);
                        once(a.boxes[0].seen && a.tow < 0 && a.boxes[0].rise < 65, 2);
                        once(a.tow == 0 && a.distanceToAim() < 27, 3);
                        once(a.tow >= 0 && a.ward > 0, 4);
                        once(a.mask > 0 && a.arrival > 0 && a.arrival < 137, 5);
                        once(a.count() == 2 && a.tow >= 0, 6);
                        once(a.tow >= 0 && a.distanceToAim() < 11.5f, 7);
                        once(a.mask != 0 && a.tow >= 0 && a.distanceToAim() < 20.f, 8);
                    }
                }
                if (a.state != B::Won || (route == 0 && rate == 60))
                    report << "Bay " << hard << " route " << route << " at " << rate << " Hz · "
                           << a.elapsed() << " ms · " << a.impacts << " impacts, " << a.mask << " mask, "
                           << a.tow << " tow" << endl;
                check(a.state == B::Won && a.mask == 7 && a.hull > 0 && a.tow == -1, "Bay guided victory");
                worst = max(worst, a.elapsed());
                ++total;
                if (saveViews)
                    snap();
            }
        report << "PASS · Bay " << (hard ? "deep" : "coastal") << " 15 courses, 30/60/144 Hz, slowest "
               << worst << " ms" << endl;
    }
    check(total == 90, "Bay route count");
    fs::path file = "Saved/Validation/BayRecord.json";
    ofstream(file)
        << R"({"version":1,"scores":[{"ms":38000,"wins":2,"flawless":true},{"ms":0,"wins":0,"flawless":false}]})";
    storm::Record book;
    book.load(file);
    check(book.bonus() == 15 && !book.gear && !book.owned && !book.equip(3), "Legacy bay ledger");
    book.recover(2, false, false, 15000, false);
    book.load(file);
    check(book.gear == 2 && book.owned == 2 && !book.salvage[0].wins && !book.equip(1),
          "Bay gear on partial return");
    check(book.recover(7, true, false, 53400, true), "Bay best");
    check(!book.recover(7, true, false, 55400, false) && book.equip(3), "Bay slower");
    book.recover(7, true, true, 65000, false);
    book.win(false, 39000, false);
    book.load(file);
    check(book.gear == 3 && book.owned == 7 && book.salvage[0].wins == 2 && book.salvage[0].best == 53400 &&
              book.salvage[1].wins == 1 && book.salvage[0].flawless && book.scores[0].best == 38000 &&
              book.scores[0].wins == 3,
          "Bay independent records");
    auto doc = json::parse(ifstream(file));
    doc["moonbay"]["gear"] = 10;
    ofstream(file) << doc;
    book.load(file);
    book.recover(1, false, false, 45000, false);
    check(book.blocked && doc == json::parse(ifstream(file)), "Bay malformed record protected");
    report << "PASS · Legacy, partial delivery, equipment, dual records and corrupt ledger protection"
           << endl;
    for (int id = 0; id <= 3; ++id) {
        storm::Raid battle;
        battle.open(false, false, 0, id);
        battle.start();
        battle.tick(.009f, {{}, true}, mute);
        check(battle.reload == (id == 1 ? 30 : 36), "Bay repeater");
        battle.impact(true, mute);
        check(battle.hp == battle.capacity() - (id == 2 ? 12 : 9), "Bay storm lens");
        for (int j = 0; j < 5; ++j) {
            battle.safe = 0;
            battle.hurt(mute);
        }
        check(battle.hull == (id == 3 ? 3 : 1), "Bay emergency hull");
        if (id == 3) {
            for (int j = 0; j < 2; ++j) {
                battle.safe = 0;
                battle.hurt(mute);
            }
            check(battle.hull == 1 && battle.repaired, "Bay hull once");
        }
    }
    report << "PASS · Three distinct raid modules, stock ship and one repair per battle" << endl;
}
