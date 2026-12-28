void goHeart() {
    auto &r = trek;
    r.map = r.pause = r.help = r.autorun = r.log.marked = false;
    r.lane = r.approach = 0;
    r.enemy = r.nearSite = r.selected = -1;
    r.notice = r.boost = r.boostCd = r.hitTime = 0;
    r.region = 19;
    r.regionTime = 2.3f;
    r.heart = {};
    r.fleet = {};
    r.siege = {};
    health = 300;
    grounded = true;
    glide = riding = running = false;
    attack = vertical = evade = counter = dodge = flinch = 0;
    hero.p = upland::altar - V{0, 0, 19};
    face = yaw = 0;
    zoom = 11.2f;
    pitch = .065f;
    sound.play("resonance", .45f);
    rangeSave();
}
void finishHeart(bool won, bool retreat = false) {
    auto &r = trek;
    auto &a = r.heart;
    a.active = false;
    a.cast = a.burst = upland::Heart::Rest;
    a.impact = a.flash = 0;
    r.autorun = false;
    r.regionTime = 0;
    attack = vertical = evade = dodge = counter = 0;
    health = 300;
    grounded = true;
    if (won) {
        int ms = max(1, int(roundf(a.elapsed * 1000)));
        int &best = r.log.bestMs[a.heroic ? 1 : 0];
        bool first = best == 0, record = first || ms < best;
        if (record)
            best = ms;
        a.finish = 5;
        sound.play("finisher", .67f);
        r.say(first    ? (a.heroic ? "영웅 격파   ·   두 대륙에서 회피 대기시간 단축"
                                   : "첫 격파   ·   비행 가속 대기시간 1초 단축   ·   영웅 개방")
              : record ? "최단 시간 경신"
                       : "토벌 성공   ·   다시 도전할 수 있습니다",
              5);
    } else {
        hero.p = upland::altar - V{0, 0, 19};
        face = yaw = 0;
        pitch = .2f;
        zoom = 11.2f;
        r.say(retreat                  ? "전투 종료   ·   제단에서 F로 재도전"
              : a.elapsed >= a.limit() ? "제한 시간 초과   ·   F로 재도전"
                                       : "전투 불능   ·   F로 재도전",
              3);
        sound.play("rumble", .52f, .72f);
    }
    rangeSave();
}
bool heartKnockout() {
    if (health > 0)
        return false;
    auto &r = trek;
    if (r.log.vanguard[2] && !r.heart.revived) {
        r.heart.revived = true;
        health = 180;
        evade = 0;
        flinch = 0;
        if (r.heart.cast != upland::Heart::Seal)
            r.heart.set(upland::Heart::Rest, 2.3f);
        sound.play("siegeWard", .63f);
        r.say("황혼 용광로   ·   생명력 180으로 부활", 2.3f);
    } else
        finishHeart(false);
    return true;
}
void heartTick(float dt, const upland::Input &c) {
    using H = upland::Heart;
    using namespace upland;
    auto &r = trek;
    auto &a = r.heart;
    float gap = dist(hero.p, altar);
    if (!a.active) {
        if (!atAltar(hero.p) || !grounded || riding || !c.interact || a.finish > 0)
            return;
        bool heroic = a.heroic && r.log.bestMs[0] > 0;
        a = {};
        a.active = true;
        a.heroic = heroic;
        a.hp = a.life();
        a.set(H::Rest, 1.4f);
        r.autorun = false;
        r.log.marked = false;
        r.regionTime = r.hitTime = r.notice = 0;
        r.enemy = r.nearSite = -1;
        health = 300;
        dodge = attack = evade = counter = cd[1] = cd[3] = 0;
        pitch = .49f;
        zoom = 20;
        if (gap > 1)
            yaw = face = heading(altar - hero.p);
        sound.play("riftCall", .53f, .74f);
        return;
    }
    a.elapsed += dt;
    a.impact = max(0.f, a.impact - dt);
    a.flash = max(0.f, a.flash - dt);
    if (gap > rim + 1.4f) {
        finishHeart(false, true);
        return;
    }
    if (a.elapsed >= a.limit()) {
        finishHeart(false);
        return;
    }
    if (c.heal && cd[3] <= 0 && health < 300) {
        health = min(300.f, health + 106);
        cd[3] = 9;
        sound.play("mend", .5f);
    }
    a.remain -= dt;
    if (a.cast == H::Seal) {
        if (c.interact && dist(hero.p, a.rune) <= 3.6f) {
            if (--a.seals > 0) {
                a.seal(r.log.vanguard[1] ? 2.f : 0.f);
                sound.play("facet", .5f);
            } else {
                a.set(H::Rest, 3.3f);
                counter = 4.5f;
                r.say("봉인 파괴   ·   다음 공격 피해 2배", 1.7f);
                sound.play("emberCrack", .59f);
            }
        } else if (a.remain <= 0) {
            health -= a.heroic ? 162.f : 111.f;
            sound.play("impact", .53f);
            a.seal(r.log.vanguard[1] ? 2.f : 0.f);
            if (!heartKnockout())
                r.say("봉인 폭발   ·   푸른 결정에서 F", 1.7f);
        }
        return;
    }
    if (a.remain <= 0) {
        if (a.cast == H::Rest) {
            a.castNext(hero.p);
            sound.play("emberWind", .46f, .79f + a.phase * .13f);
        } else {
            a.burst = a.cast;
            a.impact = .49f;
            if (a.exposed(hero.p)) {
                if (evade > 0) {
                    counter = 3.8f;
                    sound.play("riposte", .44f);
                    r.say("회피 성공   ·   다음 공격 피해 2배", 1.25f);
                } else {
                    health -= (a.heroic ? 111.f : 81.f) + 9 * a.phase;
                    flinch = .29f;
                    sound.play("impact", .59f);
                    if (heartKnockout())
                        return;
                }
            }
            a.set(H::Rest, a.heroic ? .91f : 1.38f);
            sound.play("rumble", .44f, 1.23f);
        }
    }
    bool heavy = c.skill && cd[1] <= 0;
    if ((c.hit || heavy) && attack <= .022f && grounded) {
        float reach = hero.job ? 24.f : heavy ? 13.f : 7.6f;
        if (gap > reach) {
            if (r.notice < .12f)
                r.say(format("동력핵 {:.0f} m 안으로 접근하세요", reach), 1);
            return;
        }
        stance = stance % 3 + 1;
        a.damage = (heavy ? 198 : (hero.job ? 63 : 72) + (stance == 3 ? 21 : 0)) + 2 * r.log.total(3);
        if (r.log.vanguard[0])
            a.damage = (a.damage * 115 + 50) / 100;
        if (counter > 0) {
            a.damage *= 2;
            counter = 0;
        }
        face = heading(altar - hero.p);
        attack = .45f;
        if (heavy)
            cd[1] = 3.6f;
        sound.play(heavy ? "nova" : hero.job ? "bolt" : "slash", .38f);
        a.flash = .32f;
        r.hitTime = .22f;
        r.aim = altar + V{0, 5, 0};
        int threshold = (2 - a.phase) * int(a.life() / 3);
        a.damage = min(a.damage, int(a.hp) - threshold);
        a.hp -= a.damage;
        if (a.hp <= 0) {
            finishHeart(true);
            return;
        }
        if (a.hp <= threshold) {
            ++a.phase;
            a.seals = a.heroic ? 2 : 1;
            a.seal(r.log.vanguard[1] ? 2.f : 0.f);
            a.impact = 0;
            r.notice = 0;
            sound.play("riftCall", .58f, 1.15f);
        }
    }
}