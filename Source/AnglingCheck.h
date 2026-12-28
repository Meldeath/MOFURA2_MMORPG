#pragma once
inline angling::Input fishingPilot(const angling::Session &a, bool &winding) {
    using A = angling::Session;
    if (a.phase == A::Aim)
        return {true, true};
    if (a.phase == A::Charging)
        return {false, a.castDistance() < a.depth(a.rank()) - .12f};
    if (a.phase == A::Bite)
        return {true, true};
    if (a.phase == A::Fight) {
        if (a.tension > .66f)
            winding = false;
        else if (a.tension < .37f)
            winding = true;
        return {false, winding, a.pull()};
    }
    return {};
}
inline void verifyAngling(ostream &report, vector<angling::Session> *frames = nullptr) {
    using A = angling::Session;
    A a;
    auto hush = [](auto...) {};
    auto capture = [&]() {
        if (frames)
            frames->push_back(a);
    };
    a.open({});
    capture();
    a.turn(1);
    a.tick(1.f / 60, {true, true}, hush);
    check(a.phase == A::Aim && a.notice && !a.book.known(), "Legend needs both catches");
    a.turn(-1);
    a.tick(1.f / 300, {true, true}, hush);
    a.tick(1.f / 120, {false, true}, hush);
    check(a.phase == A::Charging, "Buffered cast");
    int time = a.ticks;
    a.pause();
    a.tick(1.f, {}, hush);
    check(a.phase == A::Charging && time == a.ticks, "Angling pause");
    a.pause();
    a.tick(.69f, {}, hush);
    check(a.phase == A::Missed && a.cause == A::OffCourse && !a.book.shells, "Missed cast");
    capture();
    auto reach = [&](A::Phase goal) {
        bool wind = true;
        a.retry();
        for (int i = 0; i < 720 && a.phase != goal; ++i)
            a.tick(1.f / 60, fishingPilot(a, wind), hush);
        check(a.phase == goal, "Angling setup");
    };
    reach(A::Waiting);
    a.tick(1.f / 60, {true, true}, hush);
    check(a.phase == A::Missed && a.cause == A::TooSoon, "Early hook");
    reach(A::Bite);
    a.tick(1.4f, {}, hush);
    check(a.phase == A::Missed && a.cause == A::TooLate, "Late hook");
    reach(A::Fight);
    a.tick(3.f, {false, true}, hush);
    check(a.phase == A::Missed && a.cause == A::Broken, "Overtension");
    reach(A::Fight);
    a.tick(3.f, {}, hush);
    check(a.phase == A::Missed && a.cause == A::Loose && !a.dirty && !a.book.known(), "Slack");
    reach(A::Fight);
    a.age = 32 * A::hz - 1;
    a.tick(1.f / 60, {}, hush);
    check(a.phase == A::Missed && a.cause == A::Escaped, "Fish escape timeout");
    report << "PASS · Cast input buffer, pause, locks, accuracy, early/late hook, tension, slack and timeout"
           << endl;
    int total = 0;
    for (int rate : {30, 60, 144}) {
        a.open({});
        a.toggleBook();
        check(!a.purchase(1) && !a.book.silk, "Fishing insufficient shells");
        a.toggleBook();
        for (int j = 0; j < 9; ++j) {
            a.visit(j / 3);
            a.turn(A::order[j % 3] - 1);
            check(a.id() == j && a.book.unlocked(j), "Fishing lanes");
            bool show = frames && rate == 60;
            if (show && j % 3 == 0 && j > 0)
                capture();
            bool wind = true, cast = false, bite = false, pull = false, hook = false;
            for (int n = 0; n < rate * 41 && a.phase != A::Missed && a.phase != A::Landed; ++n) {
                a.tick(1.f / rate, fishingPilot(a, wind), hush);
                if (a.phase == A::Fight) {
                    auto pos = a.hooked();
                    check(abs(pos.x) < 8.99f && pos.z > 2.f, "Angling line stays clear of shore");
                }
                if (!show)
                    continue;
                if (j == 0 && !cast && a.phase == A::Charging && a.age > 31) {
                    cast = true;
                    capture();
                }
                if (j == 1 && !bite && a.phase == A::Bite) {
                    bite = true;
                    capture();
                }
                if (j % 3 == 2 && !pull && a.phase == A::Fight && a.surge() &&
                    a.age % a.period() >= a.period() - 37) {
                    pull = true;
                    capture();
                }
                if (j == 2 && !hook && a.phase == A::Waiting) {
                    hook = true;
                    capture();
                }
            }
            check(a.phase == A::Landed && a.dirty && a.book.fish[j].count == 1 && a.book.known() == j + 1 &&
                      a.first && a.personal,
                  "Angling pilot landing");
            int shells = a.book.shells;
            a.dirty = false;
            a.tick(1.3f, {}, hush);
            check(!a.dirty && shells == a.book.shells, "Angling duplicate award");
            if (show)
                capture();
            ++total;
            a.retry();
        }
        check(a.book.allWaters() && a.book.master(), "Fishing permanent bonuses");
    }
    report << "PASS · " << total << " catches, all nine species at 30/60/144 Hz without upgrades" << endl;
    // Give the player 150 ms to respond to the meter and steering changes.
    A human;
    int relaxed = 0;
    for (int j = 0; j < 9; ++j) {
        human.open(a.book);
        human.visit(j / 3);
        human.turn(A::order[j % 3] - 1);
        bool wind = true;
        angling::Input delayed;
        for (int frame = 0; frame < 2500 && (frame == 0 || !human.idle()); ++frame) {
            auto input = fishingPilot(human, wind);
            if (human.phase == A::Fight) {
                if (frame % 9 == 0)
                    delayed = input;
                input = delayed;
            } else if (human.phase == A::Bite && human.age < 18)
                input = {};
            human.tick(1.f / 60, input, hush);
        }
        check(human.phase == A::Landed, "Fishing with delayed steering");
        ++relaxed;
    }
    report << "PASS · " << relaxed << " catches at 150 ms input intervals, all ship-side lanes clear" << endl;
    int before = a.book.shells;
    a.toggleBook();
    check(a.purchase(1) && a.purchase(2) && !a.purchase(2) && !a.purchase(1) && a.book.shells == before - 20,
          "Angling upgrades once");
    a.page = 8;
    capture();
    a.selectPage();
    check(a.id() == 8 && a.spot == 2 && !a.journal, "Journal travel");
    bool wind = true;
    for (int j = 0; j < 2200 && a.phase != A::Landed; ++j)
        a.tick(1.f / 60, fishingPilot(a, wind), hush);
    check(a.phase == A::Landed && !a.first && a.book.fish[8].count == 2, "Angling upgraded replay");
    auto &b = a.book;
    int record = b.fish[8].best;
    check(!b.land(8, record - 1, 2) && b.fish[8].best == record, "Keep largest fish");
    fs::path path = "Saved/Validation/AnglingLedger.json";
    ofstream(path)
        << R"({"version":1,"scores":[{"ms":34567,"wins":1,"flawless":true},{"ms":0,"wins":0,"flawless":false}]})";
    storm::Record ledger;
    ledger.load(path);
    check(!ledger.blocked && !ledger.fishing.known() && ledger.bonus() == 15, "Legacy fishing book");
    ledger.recover(7, true, false, 39000, true);
    ledger.deliver(false, 10447, true);
    ledger.deliver(true, 13770, false);
    ledger.fishing = b;
    ledger.save();
    ledger.load(path);
    check(!ledger.blocked && ledger.fishing.encode() == b.encode() && ledger.gear == 1 &&
              ledger.scores[0].best == 34567 && ledger.charged(),
          "Fishing journal round trip");
    convoy::Run c;
    c.open(false, ledger.gear, ledger.fishing.allWaters());
    c.start();
    storm::Raid r;
    r.open(false, true, 3, ledger.gear, ledger.charged(), ledger.fishing.master());
    r.start();
    check(c.charge == 2 && r.charge == 10 && r.gear == 1, "Angling charge rewards");
    auto doc = json::parse(ifstream(path));
    doc["angling"]["fish"][4][0] = 90000;
    ofstream(path) << doc;
    ledger.load(path);
    ledger.save();
    check(ledger.blocked && json::parse(ifstream(path)) == doc, "Bad fish data preserved");
    report
        << "PASS · Shell spending, journal travel, record replay, saves, other modes, invalid data protection"
        << endl;
}
