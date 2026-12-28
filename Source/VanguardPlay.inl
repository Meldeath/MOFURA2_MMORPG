void goFort(int n) {
    if (n < 0 || n > 2)
        return;
    auto &r = trek;
    r.map = r.pause = r.help = r.autorun = r.log.marked = false;
    r.lane = r.approach = 0;
    r.enemy = r.nearSite = r.selected = -1;
    r.notice = r.boost = r.boostCd = r.hitTime = r.regionTime = 0;
    r.region = 20 + n;
    r.heart = {};
    r.fleet = {};
    r.siege = {};
    health = 300;
    grounded = true;
    glide = riding = running = false;
    attack = vertical = evade = counter = dodge = flinch = 0;
    hero.p = upland::forts[n] - V{0, 0, 18};
    face = yaw = 0;
    zoom = 12.f;
    pitch = .157f;
    sound.play("unfold", .4f);
    rangeSave();
}
void endSiege(bool won, const char *why = "") {
    auto &r = trek;
    auto &s = r.siege;
    s.active = false;
    s.impact = s.parry = r.hitTime = 0;
    r.autorun = false;
    attack = vertical = evade = dodge = counter = 0;
    health = 300;
    grounded = true;
    if (won) {
        int ms = max(1, int(roundf(s.elapsed * 1000)));
        int &best = r.log.vanguard[s.site];
        bool first = !best, better = first || ms < best;
        if (better)
            best = ms;
        s.finish = 4.6f;
        sound.play("finisher", .57f, 1.16f);
        r.say(first    ? format("적월의 심장   ·   {}", upland::aids[s.site])
              : better ? "최단 기록 경신"
                       : "거점 방어선 돌파",
              4.5f);
        if (r.log.heldForts() == 3)
            r.log.pin = upland::altar;
        else
            r.log.pin = upland::forts[r.log.nextFort()];
        r.log.marked = true;
    } else {
        hero.p = upland::forts[s.site] - V{0, 0, 18};
        yaw = face = 0;
        pitch = .16f;
        zoom = 12;
        sound.play("rumble", .46f);
        r.say(format("{}   ·   F로 재도전", why), 2.6f);
    }
    rangeSave();
}
void siegeTick(float dt, const upland::Input &c) {
    using namespace upland;
    auto &r = trek;
    auto &s = r.siege;
    if (!s.active) {
        int n = fortFloor(hero.p);
        if (n < 0 || !grounded || riding || !c.interact || s.finish > 0)
            return;
        s = {};
        s.site = n;
        s.active = true;
        r.autorun = r.log.marked = false;
        r.regionTime = r.notice = r.hitTime = 0;
        r.enemy = r.nearSite = -1;
        health = 300;
        attack = evade = dodge = counter = cd[1] = cd[3] = 0;
        zoom = 21;
        pitch = .59f;
        yaw = face = 0;
        if (n == 0) {
            for (int i = 0; i < 3; i++)
                s.units[i] = {s.turret(i), 875};
            s.countdown(2.48f);
            s.strike = hero.p;
        } else if (n == 1)
            s.countdown(4.9f);
        else
            s.launch(0);
        sound.play("ratchet", .52f);
        return;
    }
    int n = s.site;
    V base = forts[n];
    s.elapsed += dt;
    for (auto t : {&s.impact, &s.lock, &s.parry, &s.flash})
        *t = max(0.f, *t - dt);
    for (auto &u : s.units)
        u.flash = max(0.f, u.flash - dt);
    if (dist(hero.p, base) > 26.4f) {
        endSiege(false, "거점 이탈");
        return;
    }
    if (s.elapsed >= deadlines[n]) {
        endSiege(false, "시간 초과");
        return;
    }
    if (c.heal && cd[3] <= 0 && health < 300) {
        health = min(300.f, health + 93);
        cd[3] = r.log.fleetMs ? 7 : 9;
        sound.play("mend", .47f);
    }
    if (n == 1) {
        if (s.wind > .68f && s.wind - dt <= .68f)
            sound.play("bayPing", .45f, 1.25f);
        s.wind -= dt;
        if (c.interact && s.lock <= 0 && s.wind > 0) {
            if (s.canReflect(hero.p)) {
                s.blast = s.pad();
                s.parry = .53f;
                sound.play("siegeWard", .56f);
                if (++s.progress == 4) {
                    endSiege(true);
                    return;
                }
                ++s.round;
                s.countdown(4.7f - .34f * s.progress);
                r.notice = 0;
            } else {
                s.lock = .8f;
                r.say(dist(hero.p, s.pad()) > 4.2f ? "원 안으로 이동하세요" : "푸른 신호를 기다리세요", .72f);
            }
        }
        if (s.wind <= 0) {
            s.blast = s.pad();
            s.impact = .49f;
            health -= 97;
            sound.play("impact", .6f);
            if (health <= 0) {
                endSiege(false, "수문 방어 실패");
                return;
            }
            ++s.round;
            s.countdown(4.7f - .34f * s.progress);
            r.say("반사 실패   ·   다음 원으로 이동", 1.1f);
        }
        return;
    }
    if (n == 0) {
        s.wind -= dt;
        if (s.wind <= 0) {
            s.blast = s.strike;
            s.impact = .5f;
            if (dist(hero.p, s.strike) <= 6.4f) {
                if (evade > 0) {
                    counter = 3.6f;
                    sound.play("riposte", .45f);
                } else {
                    health -= 88;
                    flinch = .29f;
                }
            }
            s.strike = hero.p;
            s.countdown(2.45f - .17f * s.progress);
            sound.play("convoyGun", .51f);
            if (health <= 0) {
                endSiege(false, "포격에 피격");
                return;
            }
        } else if (s.wind <= 1.16f && s.wind + dt > 1.16f)
            sound.play("siegeDive", .47f);
    } else {
        for (auto &u : s.units)
            if (u.hp > 0) {
                u.p += flat(base - u.p).unit() * (dt * (1.52f + .28f * s.wave));
                if (dist(base, u.p) <= 2.9f) {
                    s.blast = u.p;
                    s.impact = .5f;
                    u.hp = 0;
                    --s.hull;
                    sound.play("convoyGun", .51f);
                    if (!s.hull) {
                        endSiege(false, "용광로 파괴");
                        return;
                    }
                }
            }
    }
    int target = s.nearest(hero.p);
    s.target = target;
    bool heavy = c.skill && cd[1] <= 0;
    if (target >= 0 && (heavy || c.hit) && attack <= .022f) {
        auto &u = s.units[target];
        float reach = hero.job ? 24.f : heavy ? 14.f : 8.f;
        if (dist(hero.p, u.p) <= reach) {
            stance = stance % 3 + 1;
            s.damage = min(u.hp, ((heavy ? 201 : 83 + (stance == 3 ? 18 : 0)) + r.log.total(3)) *
                                     (counter > 0 ? 2 : 1));
            u.hp -= s.damage;
            u.flash = .28f;
            s.flash = .28f;
            attack = .44f;
            counter = 0;
            if (heavy)
                cd[1] = 3.6f;
            face = heading(u.p - hero.p);
            r.aim = u.p + V{0, n == 0 ? 2.6f : 1.7f, 0};
            r.hitTime = .21f;
            sound.play(heavy ? "nova" : hero.job ? "bolt" : "slash", .42f);
            if (!u.hp) {
                ++s.progress;
                s.blast = u.p;
                s.impact = .48f;
                sound.play("emberCrack", .48f);
                s.target = s.nearest(hero.p);
            }
        } else if (r.notice <= 0)
            r.say(format("표적 {:.0f} m 이내로 접근", reach), .87f);
    }
    if (s.nearest(hero.p) < 0) {
        if (n == 0 || s.wave == 2) {
            endSiege(true);
            return;
        }
        s.launch(s.wave + 1);
        s.target = s.nearest(hero.p);
        sound.play("riftCall", .42f);
    }
}