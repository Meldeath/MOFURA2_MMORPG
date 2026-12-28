bool canSail(V p) const {
    if (p.x < -4084 || p.x > 12276 || abs(p.z) > 4084 || continent.height(p.x, p.z) > -1.5f)
        return false;
    for (int k = 0; k < 8; k++) {
        auto v = p + dir(k * tau / 8) * 8;
        if (continent.height(v.x, v.z) > -1)
            return false;
    }
    return true;
}
void goFleet(bool local = false) {
    using namespace upland;
    auto &r = trek;
    if (local && !canSail(hero.p)) {
        r.say("선박을 띄울 수 있는 깊은 바다로 이동하세요");
        return;
    }
    r.map = r.pause = r.help = r.hidden = r.autorun = false;
    r.lane = r.approach = 0;
    r.enemy = r.nearSite = r.selected = -1;
    r.notice = r.boost = r.hitTime = r.regionTime = 0;
    r.heart = {};
    r.siege = {};
    r.fleet = {};
    auto &s = r.fleet;
    s.aboard = true;
    s.course = local ? yaw : s.bearing();
    if (!local)
        hero.p = alongChannel(-22) + dir(s.course + pi / 2) * 12;
    hero.p.y = 0;
    r.region = local ? continent.nearby(hero.p).zone : 23;
    grounded = true;
    glide = riding = running = false;
    face = yaw = s.course;
    attack = vertical = evade = counter = dodge = flinch = pace = 0;
    zoom = 39;
    pitch = .31f;
    sound.play("harborGate", .41f, 1.16f);
}
void leaveFleet() {
    auto &r = trek;
    if (r.fleet.active) {
        r.say("호위 중 하선 불가   ·   Esc → B 거점 귀환", 2);
        return;
    }
    int port = upland::fortNear(hero.p, 185);
    if (port >= 0) {
        goFort(port);
        return;
    }
    r.fleet = {};
    r.region = continent.nearby(hero.p).zone;
    face = yaw;
    zoom = 8.15f;
    pitch = .18f;
    r.say("수면 이동   ·   L 승선    E 비행");
    sound.play("lakeSplash", .44f);
}
void ambushFleet() {
    using namespace upland;
    auto &s = trek.fleet;
    s.foes = {};
    int count = s.stage == 3 ? 5 : 2 + s.stage;
    // Keep a lane through the centre of the formation and check the whole approach against the coast.
    float angle = heading(channel[blockades[s.stage]] - channel[blockades[s.stage] - 1]);
    for (int j = 0; j < count; j++) {
        bool chief = s.stage == 3 && j == 2;
        float offset = (j - (count - 1) * .5f) * .59f;
        float life = chief ? 1720.f : 330 + 55.f * s.stage;
        for (int k = 0; k < 32; k++) {
            V v = dir(angle + offset + k * .19f);
            V p = s.tender + v * (chief ? 69.f : 57.f);
            bool clear = true;
            for (float d = 20; d < 65; d += 6)
                clear &= canSail(s.tender + v * d);
            for (auto &e : s.foes)
                if (e.hp > 0 && dist(e.p, p) < 25)
                    clear = false;
            if (clear) {
                s.foes[j] = {p, life, life, 0, chief};
                break;
            }
        }
    }
    s.alarm = 3.95f;
    sound.play("riftCall", .53f, .89f);
}
void fleetTick(float dt, upland::Input c) {
    using namespace upland;
    auto &r = trek;
    auto &s = r.fleet;
    if (c.wing) {
        leaveFleet();
        return;
    }
    if (c.interact && !s.active) {
        goFleet();
        s.active = s.follow = true;
        sound.play("unfold", .44f);
        return;
    }
    for (auto timer : {&r.notice, &s.gun, &s.salvo, &s.ward, &s.shield, &s.repair, &s.hurt, &s.tracer,
                       &s.blast, &s.burst, &s.foam})
        *timer = max(0.f, *timer - dt);
    pitch = clamp(pitch + c.tilt, .09f, 1.23f);
    zoom = clamp(zoom + 2 * c.zoom, 18.f, 79.f);
    s.swing = remainderf(s.swing + c.turn, tau);
    s.salvageTime = max(0.f, s.salvageTime - dt);
    // Start widening the camera before contact, then ease back into sailing view.
    float wide = s.active && s.stage < 4 ? sat(1 - (channelLength(blockades[s.stage]) - s.sailed) / 63) : 0;
    s.panorama += clamp(wide - s.panorama, -dt * .65f, dt * .91f);
    if (s.finished()) {
        if (s.lost)
            s.sink = min(1.f, s.sink + dt * .29f);
        yaw = remainderf(s.course + s.swing, tau);
        return;
    }
    if (s.active) {
        s.elapsed += dt;
        float gap = dist(hero.p, s.tender);
        s.waiting = gap > (s.waiting ? 66.f : 110.f);
        if (!s.enemies() && !s.waiting) {
            float end = channelLength(s.stage < 4 ? blockades[s.stage] : lastBuoy);
            s.sailed = min(end, s.sailed + dt * 24);
            s.tender = alongChannel(s.sailed);
            if (s.sailed >= end) {
                if (s.stage < 4)
                    ambushFleet();
                else {
                    s.active = s.follow = false;
                    s.won = true;
                    s.throttle = 0;
                    auto &log = r.log;
                    int ms = clamp(int(roundf(min(s.elapsed, 1800.f) * 1000)), 1, 1800000);
                    if (!log.fleetMs || ms < log.fleetMs)
                        log.fleetMs = ms;
                    log.fleetCargo = max(log.fleetCargo, max(1, int(s.cargo)));
                    rangeSave();
                    sound.play("finisher", .61f);
                    return;
                }
            }
        }
    }
    if (c.up || c.side || c.rise)
        s.follow = false;
    float turn = c.side * 1.65f, demand = c.rise ? 0.f : c.up * (c.up < 0 ? 14.f : c.run ? 57.f : 31.f);
    V delta{};
    if (s.follow) {
        // Track a station on the wake instead of cutting across the island on bends.
        float a = channelCourse(s.sailed - 23);
        V station = alongChannel(s.sailed - 23) + dir(a + pi * .5f) * 12;
        V d = station - hero.p;
        delta = d * min(1.f, dt * min(5.5f, 47.f / max(.01f, d.length())));
        demand = delta.length() / max(dt, .0001f);
        float desired = s.enemies() ? heading(s.tender - hero.p) + .30f : a;
        turn = clamp(remainderf(desired - s.course, tau) * 3.5f, -2.35f, 2.35f);
    }
    s.steer += (turn - s.steer) * min(1.f, dt * 6);
    s.course = remainderf(s.course + turn * dt, tau);
    s.throttle += (demand - s.throttle) * min(1.f, dt * (c.rise ? 11.f : 2.83f));
    if (!s.follow)
        delta = dir(s.course) * s.throttle * dt;
    V next = hero.p + delta;
    // Slide along the waterline of other ships instead of driving through the deck.
    auto avoid = [&](V other, float radius) {
        V d = next - other;
        if (d.length() >= radius)
            return;
        V outward = d.length() > .001f ? d.unit() : dir(s.course + pi / 2);
        next = other + outward * radius;
    };
    avoid(s.tender, 15.2f);
    for (auto &e : s.foes)
        if (e.hp > 0)
            avoid(e.p, e.flagship ? 18.f : 13.f);
    if (!canSail(next)) {
        if (s.follow || abs(s.throttle) > 1)
            r.say("얕은 물   ·   배를 돌려 깊은 곳으로 이동하세요", 1.8f);
        s.follow = false;
        s.throttle = 0;
    } else
        hero.p = next;
    face = s.course;
    yaw = remainderf(face + s.swing, tau);
    if (abs(s.throttle) > 4 && !s.foam) {
        sound.play("harborFoam", .10f + .13f * sat(abs(s.throttle) / 39), 1.05f);
        s.foam = .53f;
    }
    sound.update(hero.p, Hall::Outside, 0, true, false, -1.f);
    if (!s.active) {
        r.region = continent.nearby(hero.p).zone;
        r.autosave += dt;
        if (r.autosave > 16)
            rangeSave();
        return;
    }
    int box = s.supplyTarget(hero.p);
    if (box >= 0 && dist(hero.p, supplyCrate(box)) <= (c.salvage ? 35.f : 7.f)) {
        s.taken[box] = true;
        s.lastCrate = box;
        s.salvageTime = .58f;
        s.plating += 4;
        ++s.recovered;
        r.say(format("장갑판 인양   ·   보급선 추가 방어 +4     ({} / 10)", s.recovered), 2.2f);
        sound.play("bayHook", .44f, 1.1f);
    }
    if (c.dash && !s.ward) {
        s.ward = 8;
        s.shield = 2.2f;
        sound.play("convoyWard", .53f);
    }
    if (c.heal && !s.repair && s.cargo < 100) {
        s.cargo = min(100.f, s.cargo + 26);
        s.repair = 26;
        sound.play("mend", .56f);
    }
    if (!s.enemies())
        return;
    for (auto &e : s.foes) {
        if (e.hp <= 0)
            continue;
        e.flash = max(0.f, e.flash - dt);
        V v = s.tender - e.p;
        if (v.length() > (e.flagship ? 44.f : 29.f))
            e.p += v.unit() * (dt * (e.flagship ? 2.9f : 5.7f));
    }
    auto strike = [&](Corsair &e, float power) {
        e.flash = .18f;
        e.hp = max(0.f, e.hp - power);
        if (!e.hp) {
            ++s.sunk;
            s.blast = .91f;
            s.wreck = e.p;
            sound.play("emberCrack", .48f, .87f);
        }
    };
    int id = s.target(hero.p);
    if (id >= 0 && c.skill && !s.salvo) {
        s.salvo = 7;
        s.burst = .83f;
        for (auto &e : s.foes)
            if (e.hp > 0 && dist(e.p, hero.p) <= 104)
                strike(e, 192);
        sound.play("comet", .61f, .94f);
    }
    id = s.target(hero.p);
    if (id >= 0 && c.hit && !s.gun) {
        auto &e = s.foes[id];
        s.impact = e.p + V{0, e.flagship ? 5.f : 2.6f, 0};
        s.muzzle = hero.p + dir(face) * 4.08f + V{0, 3.12f, 0};
        s.tracer = .26f;
        s.gun = .43f;
        strike(e, 94);
        sound.play("convoyGun", .39f, 1.12f);
    }
    if (!s.enemies()) {
        ++s.stage;
        s.alarm = 0;
        if (s.stage == 2)
            s.cargo = min(100.f, s.cargo + 15);
        r.say(s.stage == 2 ? "해류 수문 확보   ·   보급선 내구도 +15" : "봉쇄 돌파   ·   보급선 출항", 2.3f);
        sound.play("perfect", .36f);
        return;
    }
    if (s.alarm > 1.38f && s.alarm - dt <= 1.38f)
        sound.play("bayPing", .56f, .79f);
    s.alarm -= dt;
    if (s.alarm <= 0) {
        ++s.volley;
        if (s.shield > 0) {
            ++s.blocks;
            sound.play("siegeWard", .58f);
            r.say("일제 사격 차단", 1.35f);
        } else {
            s.cargo = max(0.f, s.cargo - s.incoming());
            s.plating = max(0, s.plating - s.damage());
            s.hurt = .81f;
            sound.play("impact", .58f, .79f);
        }
        s.alarm = s.stage == 3 ? 3.29f : 3.88f;
        if (s.cargo <= 0) {
            s.active = s.follow = false;
            s.lost = true;
            s.throttle = 0;
            sound.play("rumble", .65f, .84f);
        }
    }
}
