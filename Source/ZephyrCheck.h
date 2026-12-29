#pragma once
inline void playerCheck(Interface &ui, int i, ostream &report) {
    auto &g = ui.g;
    auto &v = ui.view;
    if (i >= 28) {
        if (i == 28) {
            ui.practice(false);
            ui.mode = Mode::Game;
            for (float side : {-1.f, 1.f}) {
                check(g.world.blocked(land(-4 + side * 6.1f, 70.28f)), "Stone guardian footprint");
                check(!g.world.blocked(land(-4 + side, 70.28f)), "Guardian lane blocked");
            }
            report << "PASS · Stone guardians and gate approach" << endl;
            auto landing = quay::center;
            check(g.world.walkable(landing) && g.world.clearWalk(land(2, 46), landing) &&
                      g.world.clearWalk(landing, land(2, 46)),
                  "Quay alley or stairs blocked");
            for (V origin : {land(2, 46), land(13, 32), land(45, 32), land(43, 48)}) {
                for (bool back : {false, true}) {
                    V p = back ? landing : origin, destination = back ? origin : landing;
                    auto path = g.nav.find(g.world, p, destination);
                    check(!path.empty() && dist(path.back(), destination) < .08f, "Quay path not found");
                    for (V next : path) {
                        check(g.world.clearWalk(p, next, .28f), "Quay path crosses an obstacle");
                        p = next;
                    }
                }
            }
            for (int i = 0; i < 5; i++) {
                V step = land(quay::foot + .421f * (i + .5f), quay::z);
                check(abs(step.y - (quay::base + .192f * (i + 1))) < .004f, "Bad quay step rise");
            }
            report << "PASS · Pavilion stairs and return routes from village, bridge and seal" << endl;
            for (V direction : {V{1, 0, 0}, V{0, 0, -1}, V{0, 0, 1}}) {
                V rail = landing + direction * quay::rim;
                check(g.world.blocked(rail) && dist(g.world.move(landing, direction * 5), landing) < 3.4f,
                      "Pavilion guard rail");
            }
            check(g.world.blocked(landing + V{1.1f, 0, 2.416f}) &&
                      g.world.cameraLimit(landing + V{0, 1.26f, 0}, {0, 1, 0}, 7) < 4,
                  "Pavilion camera roof and column");
            for (int i = 0; i <= 150; i++) {
                float z = quay::z - quay::half + i * .05f;
                float left = water::channel(z) - water::margin(z);
                check(left - quay::east > 1 && !g.world.blocked({left, 0, z}, .95f) && floorY(left, z) < 0,
                      "Boat channel at pavilion");
            }
            report << "PASS · Pavilion guard rails, roof, camera clearance and boat channel" << endl;
            for (int hz : {30, 60, 144}) {
                Adventure probe;
                probe.testing = true;
                probe.world.solids = g.world.solids;
                probe.init();
                probe.file = fs::path("Saved/Validation") / "quay-route.json";
                float dt = 1.f / hz;
                probe.hero.p = {quay::x, 10.43f, quay::z - 1.57f};
                probe.yaw = 0;
                probe.vertical = -2.27f;
                probe.glide = true;
                probe.grounded = false;
                for (int j = 0; j < hz * 2 && !probe.grounded; j++)
                    probe.tick(dt, {});
                check(probe.grounded && !probe.glide && probe.hero.p.y > quay::deck + 5 &&
                          abs(probe.hero.p.y - quay::roof.at(probe.hero.p).top) < .01f,
                      format("Glider missed the upper tiles at {} Hz ({:.2f}, {:.2f}, {:.2f})", hz,
                             probe.hero.p.x, probe.hero.p.y, probe.hero.p.z));
                probe.hero.p = {quay::x, quay::roof.at(landing).top, quay::z};
                probe.yaw = -pi * .5f;
                Controls walk;
                walk.forward = 1;
                bool fell = false;
                for (int j = 0; j < hz * 2 && probe.hero.p.x > quay::foot - .66f; j++) {
                    probe.tick(dt, walk);
                    fell |= !probe.grounded;
                }
                for (int j = 0; j < hz; j++)
                    probe.tick(dt, {});
                check(fell && probe.grounded && probe.hero.p.x < quay::foot &&
                          abs(probe.hero.p.y - floorY(probe.hero.p.x, probe.hero.p.z)) < .01f,
                      format("Pavilion eave descent at {} Hz ({:.2f},{:.2f},{:.2f})", hz, probe.hero.p.x,
                             probe.hero.p.y, probe.hero.p.z));
                probe.hero.p = land(quay::x + 2.26f, quay::z);
                float top = probe.hero.p.y;
                for (int j = 0; j < hz; j++) {
                    Controls jump;
                    jump.jump = j == 0;
                    probe.tick(dt, jump);
                    top = max(top, probe.hero.p.y);
                    check(probe.hero.p.y + 1.74f <= quay::roof.at(probe.hero.p).underside + .01f,
                          "Jump through the eaves");
                }
                check(top > quay::floor + .45f && probe.grounded, "Pavilion jump return");
                probe.hero.p = {reed::postX, 14.08f, 30.85f};
                probe.yaw = 0;
                probe.vertical = -2.27f;
                probe.grounded = false;
                probe.glide = true;
                for (int j = 0; j < hz * 2 && !probe.grounded; j++)
                    probe.tick(dt, {});
                check(probe.grounded && !probe.glide && probe.hero.p.y > 13.19f &&
                          abs(probe.hero.p.y - quay::crossing.at(probe.hero.p).top) < .01f,
                      format("Missed watch crest at {} Hz ({:.2f},{:.2f},{:.2f})", hz, probe.hero.p.x,
                             probe.hero.p.y, probe.hero.p.z));
            }
            report
                << "PASS · Watch crest and pavilion landings, roof descent and jump clearance at 30/60/144 Hz"
                << endl;
            {
                Adventure team;
                team.testing = true;
                team.world.solids = g.world.solids;
                team.init();
                const auto record = fs::path("Saved/Validation") / "reed-route.json";
                team.openEastWatch(record, false);
                check(team.file == record && team.hero.quest == 7 && team.alliesCount() == 2 &&
                          team.world.walkable(team.hero.p),
                      "East Watch launcher");
                V gate = land(reed::postX, 32);
                auto roof = quay::crossing.at(gate);
                check(roof.underside - gate.y > 4.8f && roof.top > 13.12f &&
                          g.world.cameraLimit(gate + V{0, 1, 0}, {0, 1, 0}, 17) < 6,
                      "Gate roof and camera");
                for (float side : {-1.f, 1.f})
                    check(
                        g.world.blocked(land(reed::postX, 32 + side * 4.066f)) &&
                            g.world.clearWalk(land(41, 32 + side * 1.45f), land(56, 32 + side * 1.45f), .41f),
                        "Gate pier or flanking lane");
                V p = land(13, 32);
                for (V destination : {land(45, 32), reed::seal, land(54, 46), land(58, 52)}) {
                    auto path = g.nav.find(g.world, p, destination);
                    check(!path.empty() && dist(path.back(), destination) < .08f, "Missing watch route");
                    for (V next : path) {
                        check(g.world.clearWalk(p, next, .28f), "Obstruction on watch route");
                        p = next;
                    }
                }
                int spawns = 0;
                for (auto &e : team.enemies)
                    if (e.type == 1) {
                        check(g.world.walkable(e.p),
                              format("Obstructed encounter at {:.1f}, {:.1f}", e.p.x, e.p.z));
                        auto path = g.nav.find(g.world, reed::seal, e.p);
                        check(!path.empty() && dist(path.back(), e.p) < .08f,
                              "Unreachable encounter from seal");
                        spawns++;
                    }
                check(spawns == 8, "Missing eastern encounters");
                report << "PASS · Watch lanes, roof, seal navigation and eight encounter positions" << endl;
                Controls ride, walk;
                ride.ride = true;
                walk.forward = 1;
                constexpr float dt = 1.f / 60;
                team.tick(dt, ride);
                for (int j = 0; j < 121; j++)
                    team.tick(dt, walk);
                check(team.riding && team.hero.p.x > 55, "Mount stopped at the gate");
                for (int j = 0; j < team.alliesCount(); j++)
                    check(team.party[j].p.x > 51,
                          format("Companion {} left behind at the gate ({:.2f},{:.2f})", j, team.party[j].p.x,
                                 team.party[j].p.z));
                report << "PASS · Mounted passage with two companions" << endl;
                team.tick(dt, ride);
                team.travel(land(45, 32));
                team.interact();
                check(team.dialog, "Watch contact");
                team.interact();
                check(team.hero.quest == 8 && team.alliesCount() == 3, "Watch handover");
                for (int j = 0; j < 270 && dist(team.hero.p, reed::seal) > .19f; j++) {
                    float z = min(48.f, team.hero.p.z + 1.f);
                    team.yaw = heading(land(reed::bend(z), z) - team.hero.p);
                    team.tick(dt, walk);
                }
                check(dist(team.hero.p, reed::seal) < .24f, "Unable to approach the seal");
                for (int j = 0; j < team.alliesCount(); j++)
                    check(dist(team.party[j].p, reed::seal) < 6.4f,
                          format("Companion {} unable to reach the altar ({:.2f},{:.2f})", j,
                                 team.party[j].p.x, team.party[j].p.z));
                team.interact();
                check(team.dialog, "Seal interaction");
                team.interact();
                check(team.hero.quest == 9 && team.saved, "Seal completion");
                team.hero = Profile{};
                team.openEastWatch(record, true);
                check(team.hero.quest == 9 && team.alliesCount() == 3 && dist(team.hero.p, reed::seal) < .24f,
                      "Seal persistence");
                report << "PASS · Watch handover, three followers, seal activation and profile reload"
                       << endl;
            }
            g.hero.quest = 2;
            g.hero.whale = true;
            for (int j = 0; j <= 144; j++) {
                float z = 72 + .25f * j;
                for (float x : {-5.f, -4.f, -3.f})
                    check(!g.world.blocked(land(x, z)), "Castle walk blocked");
            }
            check(g.world.blocked(land(-2, 75)) && g.world.blocked(land(-6, 75)) &&
                      g.world.blocked(V{-4, 14.6f, 75}) && !g.world.blocked(V{-4, 12, 75}),
                  "Round gate edge clearance");
            report << "PASS · Gate, central lane and market collision clearance" << endl;
        }
        struct Shot {
            float x, z, yaw, pitch, zoom;
        };
        static constexpr Shot shots[] = {{-3.77f, 92.21f, 0, .108f, 6.15f},
                                         {-4, 85, -.87f, -.08f, 4.81f},
                                         {-4, 63, 0, -.18f, 6.71f},
                                         {-4, 94, 0, .13f, 5.71f},
                                         {42, 42, -.48f, .012f, 6.3f},
                                         {0, 8, -.46f, .091f, 6.22f},
                                         {-4, 62, 0, .16f, 7.71f},
                                         {-4, 103, pi, .072f, 4.7f},
                                         {-4, 74.8f, 0, .094f, 5.11f},
                                         {15, 32, pi * .47f, .102f, 5.77f},
                                         {-4, 99, 0, -.12f, 5.3f},
                                         {23, 21, .35f, .02f, 5.9f},
                                         {12, 31.8f, pi * .5f, .027f, 5.72f},
                                         {-4, 91, 0, -.09f, 5.3f},
                                         {-4, 60, 0, -.267f, 6.4f},
                                         {-6.82f, 12.36f, -1.23f, -.025f, 5.36f},
                                         {-4, 68, -.65f, -.089f, 4.17f},
                                         {-4, 68, .61f, -.081f, 4.71f},
                                         {-4, 89, .17f, .042f, 5.93f},
                                         {-3.8f, 87, .83f, .017f, 4.72f},
                                         {.7f, 13.3f, -.225f, .099f, 4.36f},
                                         {38, 34, -.59f, .135f, 5.4f},
                                         {8, 46, pi / 2, -.065f, 4.45f},
                                         {11.24f, 46, pi / 2, -.098f, 4.69f},
                                         {16.5f, 46, .792f, -.095f, 3.16f},
                                         {18.08f, 47.45f, .674f, .014f, 3.52f},
                                         {28, 32, -.655f, .021f, 5.4f},
                                         {33, 32, -.876f, -.016f, 4.78f},
                                         {11.23f, 46, pi / 2, -.04f, 4.25f},
                                         {16.42f, 46, 2.416f, .113f, 3.28f},
                                         {17.18f, 46, 1.57f, .1f, 4.12f},
                                         {8.5f, 46, pi / 2, .07f, 5.46f},
                                         {23.7f, 42.3f, -1.09f, .13f, 5.8f},
                                         {23.74f, 43.15f, -1.16f, .026f, 5.11f},
                                         {24.11f, 47.2f, -1.79f, .066f, 6.38f},
                                         {17.42f, 47.6f, .913f, -.046f, 3.79f},
                                         {quay::x, quay::z, .58f, .246f, 6.44f},
                                         {quay::x, quay::z, 2.39f, .29f, 5.8f},
                                         {35.37f, 32, pi / 2, -.093f, 6.18f},
                                         {41.94f, 32.92f, 1.46f, -.081f, 4.86f},
                                         {45.69f, 32, pi / 2, -.14f, 4.78f},
                                         {47.18f, 32, 2.78f, -.07f, 5.2f},
                                         {45.61f, 34.25f, -.07f, .055f, 5.09f},
                                         {45.01f, 40.57f, -.44f, .038f, 5.41f},
                                         {44.94f, 44.12f, -.79f, .03f, 4.75f},
                                         {44.62f, 45.46f, -.95f, .087f, 4.7f},
                                         {44.62f, 45.46f, -.95f, .087f, 4.7f},
                                         {44.62f, 45.46f, -.95f, .087f, 4.7f},
                                         {44.62f, 45.46f, -.95f, .087f, 4.7f},
                                         {50, 32, -pi / 2, .019f, 5.2f},
                                         {37.4f, 32, pi / 2, -.149f, 6.14f},
                                         {47.42f, 40.25f, -.48f, .41f, 6.06f},
                                         {56.81f, 32, -pi / 2, -.084f, 6.5f},
                                         {45, 34, 0, .14f, 5.42f},
                                         {37.4f, 32, pi / 2, -.149f, 6.14f},
                                         {37.4f, 32, pi / 2, -.149f, 6.14f}};
        if (i >= 84) {
            ui.mode = Mode::Game;
            ui.hidden = true;
            g.solar = 0;
            v.boom = -1;
            if (i < 94) {
                g.dialog = true;
                g.merchant = i >= 91;
                g.hero.delivery = g.merchant ? i - 91 : 0;
                g.hero.quest = g.merchant ? 2 : array<int, 7>{0, 2, 3, 6, 7, 14, 15}[i - 84];
                V feet = g.speakerPos();
                g.hero.p = land(feet.x, feet.z - 2.2f);
                g.talkTime = .58f;
                ui.hidden = i != 88;
                return;
            }
            g.dismiss();
            g.hero.quest = 9;
            g.hero.p = land(36, 32);
            g.yaw = pi * .5f;
            g.face = -g.yaw + .18f;
            g.pitch = .055f;
            g.zoom = 4.19f;
            g.resetParty();
            if (i >= 104) {
                g.town.people.clear();
                g.solar = i == 104 ? pi : 0;
            }
            if (i >= 105) {
                // Standard party combat against a live pack on the trail past the seal.
                g.hero.p = land(46.54f, 42.12f);
                g.yaw = g.face = pi * .5f;
                g.pitch = .16f;
                g.zoom = 5.2f;
                g.resetParty();
                g.target = 1;
                g.rest = 6;
                for (int k = 0; k < 3; k++) {
                    auto &f = g.party[k];
                    f.p = land(k == 0 ? 48.f : 46.7f, 42 + array<float, 3>{.83f, 2.27f, -1.77f}[k]);
                    f.yaw = g.yaw;
                }
                for (int n = 0; n < (i == 105 ? 10 : 22); n++)
                    g.tick(1.f / 60, {});
                ui.hidden = i != 105;
                return;
            }
            g.riding = i == 97;
            if (i >= 98 && i <= 103) {
                g.hero.quest = 0;
                g.town.people.resize(4);
                for (int j = 0; j < 4; j++) {
                    auto &w = g.town.people[j];
                    w.look.model = 3 + ((i - 98) * 4 + j) % 22;
                    w.p = land(36.86f, 32 + (j < 2 ? j - 2.34f : j - .66f));
                    w.yaw = -g.yaw;
                    w.pace = 1.02f + j;
                    w.blend = 0;
                }
                g.zoom = 6.54f;
            } else {
                for (int k = 0; k < 3; k++) {
                    auto &f = g.party[k];
                    f.p = land(36.f + (k == 2 ? .47f : 0), 32 + array<float, 3>{2.18f, 1.04f, -1.32f}[k]);
                    f.yaw = -g.yaw;
                    f.mounted = g.riding;
                    f.stride = i == 95 ? 1.f : 0;
                    f.pace = k * 1.64f + .41f;
                    f.atk = i == 96 ? .29f : 0;
                }
                if (g.riding) {
                    g.zoom = 6.9f;
                    g.pitch = .237f;
                }
            }
            return;
        }
        auto shot = shots[i - 28];
        g.hero.p = land(shot.x, shot.z);
        if (i == 64 || i == 65)
            g.hero.p.y = quay::roof.at(g.hero.p).top;
        if (i >= 66)
            g.hero.quest = i == 67                                                 ? 7
                           : (i == 72 || i == 74 || i == 75 || i == 81 || i == 82) ? 8
                           : (i == 76 || i == 83)                                  ? 9
                                                                                   : 2;
        g.hero.whale = i <= 31;
        g.glide = i == 34 || (i >= 60 && i <= 62) || i == 79;
        g.grounded = !g.glide;
        if (g.glide)
            g.hero.p.y += i == 34 ? 12 : i == 79 ? 7.5f : i == 60 ? 6.28f : 4.12f;
        g.face = g.yaw = shot.yaw;
        g.pitch = shot.pitch;
        g.zoom = shot.zoom;
        g.solar =
            (i == 31 || i == 46 || i == 55 || i == 56 || i == 61 || i == 75 || i == 78 || i == 82 || i == 83)
                ? pi
                : 0;
        g.resetParty();
        v.boom = -1;
        ui.hidden = i != 28 && i != 58 && i != 59 && i != 67 && i != 72 && i != 81;
        ui.mode = (i == 59 || i == 81) ? Mode::Map : Mode::Game;
        return;
    }
    if (i < 7) {
        if (i == 0)
            v.inspectPlayer();
        v.displayTime = i == 1 ? 1.34f : i == 2 ? 2.63f : 0;
        v.displayTurn = i == 3 ? pi : i == 4 ? pi / 2 : i == 6 ? -.32f : 0;
        v.displayDistance = i == 5 ? .79f : i == 6 ? 1.48f : 3.25f;
        return;
    }
    if (i == 7) {
        v.fitting = false;
        ui.mode = Mode::Create;
        report << "PASS · Portrait turntable and close-ups" << endl;
        return;
    }
    if (i == 20) {
        g.leaveRange();
        ui.mode = Mode::Create;
        report << "PASS · Continental player, mounted, flying, dodging and three weapons" << endl;
    }
    if (i >= 20) {
        update(ui, 1.f / 60);
        if (i == 21)
            check(v.fitting && v.yangyang, "Y opens character inspection");
        if (i == 23) {
            check(!v.fitting && g.trial.active && ui.mode == Mode::Game, "H starts practice");
            report << "PASS · Y opens inspection and H starts combat practice" << endl;
        }
        return;
    }
    if (i == 8 || i == 18) {
        if (i == 18)
            g.leaveRange();
        g.openRange({});
    }
    auto &r = g.trek;
    g.glide = g.riding = g.running = false;
    g.grounded = true;
    g.hero.p = g.continent.sites[0].p + V{0, 0, 23};
    g.hero.p = g.continent.ground(g.hero.p.x, g.hero.p.z);
    r.hidden = i != 8;
    r.notice = r.regionTime = 0;
    g.yaw = 0;
    g.face = pi + .33f;
    g.pitch = .13f;
    g.zoom = i == 8 ? 6.3f : 3.23f;
    g.attack = g.evade = g.strideBlend = 0;
    g.hero.job = 0;
    if (i == 9)
        g.face = 0;
    if (i == 10 || i == 11) {
        g.strideBlend = 1;
        g.pace = 1.46f;
        g.running = true;
        g.speed = i == 11 ? 10.6f : 6.3f;
        g.face = pi - .78f;
    }
    if (i == 12) {
        g.riding = true;
        g.zoom = 5.68f;
        g.face = pi - .65f;
    }
    if (i == 13) {
        g.glide = true;
        g.grounded = false;
        g.hero.p.y += 48;
        g.face = .33f;
        g.zoom = 4.7f;
    }
    if (i == 14 || i == 15) {
        g.stance = i - 13;
        g.attack = .29f;
        g.zoom = 4.46f;
    }
    if (i == 16) {
        g.evade = .23f;
        g.zoom = 4.2f;
    }
    if (i == 18 || i == 19) {
        g.hero.job = i - 17;
        g.attack = .28f;
        g.zoom = 4.46f;
        g.face = pi - .58f;
    }
    if (i == 17) {
        g.goHeart();
        upland::Input c;
        c.interact = true;
        g.rangeTick(.016f, c);
        r.hidden = false;
        g.zoom = 7;
        g.pitch = .18f;
        g.face = 0;
    }
}
