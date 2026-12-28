// Raid actions are resolved on the same clock as attacks, movement, hit confirmation and companion casts.
V belfryPoint(int i) const {
    return i == 0 ? hero.p : party[i - 1].p;
}
bool belfryHeal() {
    auto &caster = party[frost::Chimes::healer];
    int low = 0;
    float fraction = health / maxHP();
    for (int k = 0; k < 3; ++k) {
        auto &a = party[k];
        if (a.hp > 0 && a.hp * .01f < fraction) {
            fraction = a.hp * .01f;
            low = k + 1;
        }
    }
    if (fraction > .82f)
        return false;
    V p = belfryPoint(low);
    if (low)
        party[low - 1].hp = min(100.f, party[low - 1].hp + 32);
    else
        health = min(float(maxHP()), health + 58);
    caster.cd = 3.8f;
    caster.atk = .47f;
    raid.frost.raise(2, 124);
    effects.push_back({p, {}, rgb(0x59ffd7), 0, .68f, 2});
    sound.play("mend", .24f, 1.14f);
    return true;
}
void frostCage() {
    using R = eclipse::Run;
    using C = frost::Chimes;
    auto &r = raid;
    auto &f = r.frost;
    r.phase = R::Shards;
    r.stun = r.wind = 0;
    r.pattern = R::None;
    f.locked = -1;
    f.forced = 0;
    ++r.seals;
    r.ttl = r.deadline();
    auto &a = party[C::healer];
    V pos = R::center + dir((r.seals == 1 ? .38f : -.33f) * pi) * 7.2f;
    a.p = pos;
    a.running = false;
    a.fleeing = false;
    a.walk = {};
    a.stride = 0;
    a.atk = 0;
    support[C::healer] = {};
    auto &e = enemies[C::cage];
    e = Enemy(pos, 3);
    e.hp = e.maxhp = r.hard ? 593.f : 428.f;
    enemies.back().counterWindow = false;
    target = C::cage;
    effects.push_back({pos, {}, rgb(0x99edff), 0, .8f, 1});
    sound.play("frostGale", .72f, .78f);
}
void castBelfry() {
    using R = eclipse::Run;
    auto &r = raid;
    auto &f = r.frost;
    constexpr R::Pattern normal[] = {R::Hunt, R::Blade, R::Spear, R::Gale, R::Spear, R::Blade};
    constexpr R::Pattern heroic[] = {R::Hunt, R::Gale, R::Blade, R::Spear, R::Blade, R::Spear};
    r.pattern = (r.hard ? heroic : normal)[r.cycle++ % 6];
    f.locked = -1;
    r.aim = R::center;
    r.angle = heading(hero.p - R::center);
    if (r.pattern == R::Gale) {
        r.aim = R::center + dir((r.serial % 4 + .5f) * pi * .5f) * 6.63f;
        ++r.serial;
    }
    if (r.lance())
        f.locked = f.forced > 0 ? 0 : r.pattern == R::Hunt && party[1].hp > 0 ? 2 : f.leader();
    float t = r.pattern == R::Gale    ? 4.2f
              : r.pattern == R::Hunt  ? 2.88f
              : r.pattern == R::Spear ? 2.34f
                                      : 2.36f;
    r.total = r.wind = t * (r.hard ? .82f : 1.f);
    enemies.back().counterWindow = false;
    sound.play(r.lance() ? "belfry" : "frostGale", .55f, r.pattern == R::Hunt ? 1.37f : .93f);
}
void hitBelfry(int index, float value) {
    if (index == 0) {
        health = max(0.f, health - value);
        ++raid.hits;
        flinch = .37f;
        shake = .28f;
    } else {
        auto &a = party[index - 1];
        a.hp = max(0.f, a.hp - value);
        if (a.hp <= 0)
            raid.frost.threat[index] = 0;
    }
    numbers.push_back({belfryPoint(index) + V{0, 2.23f, 0}, format("-{}", int(ceil(value))), 0xff866d});
}
void belfryImpact() {
    using R = eclipse::Run;
    auto &r = raid;
    auto &f = r.frost;
    auto &boss = enemies.back();
    V core = R::center + V{0, 3.35f, 0};
    if (r.lance()) {
        int j = f.locked;
        bool reflected = j == 0 && f.brace > 0;
        f.from = core;
        f.to = belfryPoint(j) + V{0, 1.13f, 0};
        f.pulse = .46f;
        f.reflected = reflected;
        if (reflected)
            swap(f.from, f.to);
        effects.push_back({f.from, f.to, rgb(reflected ? 0xffde72 : 0x61dfff), 0, .47f, 12});
        if (reflected) {
            ++f.parries;
            mana = min(100.f, mana + 24);
            int dmg = r.hard ? 194 : 161;
            float hp = boss.hp;
            damage(R::boss, float(dmg), true);
            trial.damage += int(round(hp - boss.hp));
            if (f.parries % 2 == 0) {
                r.stun = 4;
                r.say("빙갑 파괴   ·   4초간 피해 +40%", 2);
            } else
                r.say("빙창 반사   ·   마력 +24");
            sound.play("frostParry", .77f);
        } else {
            float power = j == 0 ? 127.f : j == 1 ? 54.f : 104.f;
            if (j == 1 && party[0].hp > 0)
                r.say("루엔이 빙창을 받아냈습니다");
            hitBelfry(j, power * (r.hard ? 1.23f : 1.f));
            sound.play("impact", .61f, .74f);
        }
        f.threat[j] *= .28f;
        f.forced = 0;
        f.locked = -1;
    } else {
        bool blizzard = r.pattern == R::Gale;
        if (blizzard) {
            if (!r.unsafe(hero.p)) {
                ++f.fires;
                mana = min(100.f, mana + 21);
                health = min(float(maxHP()), health + 43);
                r.say("온기   ·   생명력 +43   마력 +21");
                effects.push_back({hero.p, {}, rgb(0xffc974), 0, .72f, 2});
            } else
                hitBelfry(0, r.hard ? 173.f : 128.f);
        } else if (boss.counterWindow && evade > 0)
            perfectDodge();
        else if (evade <= 0 && r.unsafe(hero.p))
            hitBelfry(0, r.hard ? 122.f : 84.f);
        for (int j = 1; j <= 3; ++j)
            if (party[j - 1].hp > 0 && r.unsafe(party[j - 1].p))
                hitBelfry(j, r.hard ? 54.f : 37.f);
        effects.push_back({r.aim, {}, rgb(blizzard ? 0xffbe5b : 0x60d8ff), 0, .43f, 1});
        sound.play("frost", .48f, .73f);
    }
    boss.counterWindow = false;
    r.pattern = R::None;
    r.wind = 0;
    r.gap = r.hard ? 1.06f : 1.33f;
}
void belfryStep(float dt, bool taunt, bool guard) {
    using R = eclipse::Run;
    using C = frost::Chimes;
    if (trial.result)
        return;
    auto &r = raid;
    auto &f = r.frost;
    auto &b = enemies.back();
    if (trial.time >= r.limit()) {
        finishSanctum(false, "빙결   ·   제한 시간 초과");
        return;
    }
    if (target < 0)
        target = closest(27);
    for (float *v : {&f.provoke, &f.forced, &f.brace, &f.shieldCD, &f.pulse, &r.noticeTime, &b.hit})
        *v = max(0.f, *v - dt);
    f.frostClock += dt;
    for (auto &threat : f.threat)
        threat *= exp(-dt * .11f);
    if (party[0].hp > 0 && hero.formation != 2)
        f.raise(1, dt * 4.45f);
    if (party[1].hp <= 0) {
        f.rescue += dt;
        if (f.rescue >= 7) {
            finishSanctum(false, "이솔 부활 시간 초과");
            return;
        }
    } else if (f.rescue > 0) {
        f.rescue = 0;
        ++f.healerSaves;
    }
    if (r.binds()) {
        if (enemies[C::cage].hp <= 0) {
            ++f.rescues;
            r.phase = R::Guardian;
            target = R::boss;
            r.stun = 3;
            r.gap = .4f;
            f.provoke = f.shieldCD = 0;
            r.say("이솔 구출   ·   3초간 피해 +40%");
            sound.play("frostParry", .56f, 1.23f);
        } else if ((r.ttl -= dt) <= 0)
            finishSanctum(false, "얼음 감옥 파괴 실패");
        return;
    }
    if (r.seals < 2 && b.hp <= b.maxhp * (r.seals == 0 ? .66f : .33f) + .01f) {
        frostCage();
        return;
    }
    if (r.stun > 0) {
        r.stun = max(0.f, r.stun - dt);
        return;
    }
    if (r.wind <= 0 && (r.gap -= dt) <= 0)
        castBelfry();
    if (taunt && f.provoke <= 0) {
        f.provoke = 5.4f;
        f.forced = 3.6f;
        f.threat[0] = f.peak() + 60;
        if (r.lance()) {
            if (f.locked > 0)
                ++f.redirected;
            f.locked = 0;
        }
        sound.play("rumble", .49f, 1.22f);
        effects.push_back({hero.p, {}, rgb(0xffaa3a), 0, .47f, 1});
    }
    if (guard && f.shieldCD <= 0) {
        f.brace = C::guardTime;
        f.shieldCD = 4.45f;
        effects.push_back({hero.p, {}, rgb(0x8aeaff), 0, .51f, 11});
        sound.play("convoyWard", .39f, 1.24f);
    }
    if (r.wind <= 0)
        return;
    if (r.lance()) {
        if (f.locked > 0 && party[f.locked - 1].hp <= 0)
            f.locked = f.leader();
        r.aim = belfryPoint(f.locked);
    }
    if ((r.wind -= dt) <= 0)
        belfryImpact();
}
void evadeBelfry(Companion &a, int k, V &goal) {
    using R = eclipse::Run;
    if (raid.pattern == R::Gale) {
        goal = raid.aim + dir(k * tau / 3) * 2.15f;
        a.fleeing = dist(goal, a.p) > .52f;
    } else if (raid.pattern == R::Blade && (raid.unsafe(a.p) || raid.unsafe(goal))) {
        float s = dot(dir(raid.angle + pi * .5f), flat(a.p - R::center)) < 0 ? -1.f : 1.f;
        goal = R::center + dir(raid.angle + s * pi * .5f) * (2.8f + 2.f * k);
        a.fleeing = dist(goal, a.p) > .52f;
    }
    V d = flat(goal - R::center);
    if (d.length() > 12.f)
        goal = R::center + d.unit() * 12.f;
}
