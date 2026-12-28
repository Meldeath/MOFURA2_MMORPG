#pragma once
inline harbor::Input harborPilot(const harbor::Voyage &a, bool guard = true, bool fast = true) {
    harbor::Input in;
    V delta = a.goal() - a.boat.pos();
    V drift = delta - a.velocity * .145f;
    float error = remainderf(heading(drift) - a.boat.yaw, tau);
    in.helm = clamp(error * 5.9f, -1.f, 1.f);
    in.throttle = abs(error) < 1.04f ? 1.f : 0.f;
    in.boost = fast && abs(error) < .65f;
    for (int j = 0; j < a.hazards(); ++j)
        if (dist(a.boat.pos(), a.eddy(j)) < 8.f && !a.cooldown && guard)
            in.shield = true;
    return in;
}
inline void verifyBeaconIsles(Adventure &g, ostream &report, vector<harbor::Voyage> *frames = nullptr) {
    using H = harbor::Voyage;
    auto mute = [](auto...) {};
    auto photo = [&](const H &a) {
        if (frames)
            frames->push_back(a);
    };
    fs::path path = "Saved/Validation/HarborLedger.json";
    ofstream(path)
        << R"({"version":1,"scores":[{"ms":0,"wins":0,"flawless":false},{"ms":0,"wins":0,"flawless":false}]})";
    storm::Record book;
    book.load(path);
    H a;
    a.open(book);
    photo(a);
    check(!book.blocked && !book.earned() && !a.lights() && a.port() == 4, "Harbor legacy");
    check(!a.depart(0), "Remote cargo pickup");
    for (int i = 0; i < 4; ++i) {
        a.resume(i, book);
        check(a.port() == i && !a.depart(i) && a.event == H::Need, "Locked cargo");
    }
    book.fishing.land(0, 256, 2);
    check(book.earned() == 1, "Fishing seal");
    book.recover(1, false, false, 1000, false);
    check(book.earned() == 3, "Treasure seal");
    book.deliver(false, 8080, false);
    check(book.earned() == 7, "Convoy seal");
    book.win(false, 32000, false);
    book.load(path);
    check(!book.blocked && book.earned() == 15 && book.port.cargo == -1, "Four routes earned");
    a.open(book);
    a.map(true);
    photo(a);
    a.map(false);
    a.resume(2, book);
    check(a.depart(2), "Begin cargo");
    a.save(book);
    a.tick(.75f, {1, 0, true, true}, mute);
    a.map(true);
    int ticks = a.ticks;
    a.tick(1.75f, {1, 1, true, false}, mute);
    check(ticks == a.ticks && ticks == 90 && a.ward > 0, "Paused course time, shield");
    book.load(path);
    a.open(book);
    check(a.mode == H::Course && a.run == 2 && a.port() == 2 && !a.ticks && a.gate == 0,
          "Resume from original dock");
    a.tick(1, {}, mute);
    check(!a.ticks, "Stationary clock");
    a.cancel();
    a.save(book);
    book.load(path);
    check(!book.blocked && book.port.cargo == -1 && !book.port.lights() && book.earned() == 15,
          "Cargo cancellation");
    report << "PASS · Legacy save, four unlocks, cargo resume, neutral start, chart pause, safe return"
           << endl;
    int completed = 0, deflected = 0, penalties = 0;
    for (int fps : {30, 60, 144})
        for (int style : {0, 1, 2}) {
            auto journey = book;
            journey.file.clear();
            for (int k = 0; k <= 4; ++k) {
                bool sample = fps == 60 && style == 2;
                a.open(journey);
                if (k < 4) {
                    a.selectIsland(k);
                    check(abs(a.bearing()) < .01f, "Harbor heading");
                    for (int n = 0; n < 20 * fps && a.port() != k; ++n) {
                        a.tick(1.f / fps, harborPilot(a), mute);
                        check(H::gap(a.boat.pos()) >= -.001f, "Sailing intersects island");
                    }
                    if (sample)
                        photo(a);
                }
                check(a.port() == k && a.depart(k), "Arrival by helm");
                if (sample && k == 0)
                    photo(a);
                if (sample && k == 4) {
                    a.map(true);
                    photo(a);
                    a.map(false);
                }
                for (int n = 0; n < 95 * fps && a.mode == H::Course; ++n) {
                    a.tick(1.f / fps, harborPilot(a, style != 0, style != 1),
                           [&](const char *clip, float, float) {
                               if (string_view(clip) == "perfect")
                                   ++deflected;
                           });
                    if (sample && ((k == 0 && n == 118) || (k == 4 && n == 230)))
                        photo(a);
                    check(H::gap(a.boat.pos()) >= -.001f && a.fuel >= 0 && a.fuel <= 100,
                          "Harbor hull and boost");
                }
                check(a.mode == H::Result && a.gate == a.count() && a.log.best[k] == a.elapsed() &&
                          a.newBest && a.raised == (k != 4) && a.lights() == min(k + 1, 4) &&
                          a.elapsed() == a.ticks * 1000 / 120 + a.fouls * 2000,
                      "Course settlement");
                penalties += a.fouls;
                ++completed;
                a.save(journey);
                if (sample) {
                    report << "Route " << k << " time " << a.elapsed() << " ms, center " << a.perfect << " / "
                           << a.count() << ", fouls " << a.fouls << endl;
                    a.tick(2.6f, {}, mute);
                    if (k == 0 || k >= 3)
                        photo(a);
                    book.port = a.log;
                    book.save();
                    book.load(path);
                    check(!book.blocked && book.port.encode() == a.log.encode(), "Save completed routes");
                }
                a.again();
                check(a.mode == H::Course && !a.gate && !a.ticks && a.lights() == journey.port.lights(),
                      "Retry rewards");
                a.log.finish(k, journey.port.best[k] + 120);
                check(a.log.best[k] == journey.port.best[k], "Keep faster record");
            }
            if (fps == 60 && style == 2) {
                // Other frame rates start from an unlocked, unbuilt tower.
                book.port = {};
            }
        }
    book.load(path);
    check(completed == 45 && deflected > 0 && penalties > 0 && book.port.restored() && book.port.best[4],
          "Completed regatta");
    a.open(book);
    photo(a);
    a.map(true);
    photo(a);
    report << "PASS · 45 voyages at 30/60/144 Hz, 4 cargo routes + regatta, " << deflected << " blocks, "
           << penalties << " penalties" << endl;
    auto old = g.stormRecord.port;
    bool trial = g.trial.active;
    g.trial.active = false;
    g.stormRecord.port = book.port;
    check(g.manaRate() == 10, "Lighthouse bonus");
    g.trial.active = true;
    check(g.manaRate() == 8, "Trial isolation");
    g.trial.active = trial;
    g.stormRecord.port = old;
    auto doc = json::parse(ifstream(path));
    for (int k = 0; k < 5; ++k) {
        auto bad = doc;
        if (k == 0)
            bad["harbor"]["ms"][2] = -1;
        if (k == 1)
            bad["harbor"]["cargo"] = 4;
        if (k == 2)
            bad["harbor"]["ms"][0] = .5;
        if (k == 3)
            bad["harbor"]["ms"].push_back(1);
        if (k == 4)
            bad.erase("convoy");
        ofstream(path) << bad;
        book.load(path);
        book.save();
        check(book.blocked && json::parse(ifstream(path)) == bad, "Protect malformed harbor");
    }
    ofstream(path) << doc;
    report << "PASS · Best times, tier count, field mana, trial isolation, five invalid ledgers protected"
           << endl;
}
