// The field is suspended, including pending attacks, enemy health, party and cooldowns.
eclipse::Archive &raidBook() {
    return raid.frost.on ? belfry : sanctum;
}
void enterSanctum(bool field, bool hard = false, bool lobby = true, bool tower = false) {
    using R = eclipse::Run;
    if (!suspended)
        suspended = make_unique<JourneyState>(static_cast<JourneyState &>(*this));
    int job = hero.job;
    static_cast<JourneyState &>(*this) = *suspended;
    setTrial(true);
    raid = {};
    raid.active = true;
    raid.field = field;
    raid.lobby = lobby;
    raid.frost.on = tower;
    raid.hard = hard && raidBook().earned(0);
    hero.job = job;
    hero.formation = 1;
    hero.potions = raid.hard ? 2 : 3;
    hero.p = R::center + V{0, 0, -8.8f};
    hero.seeking = hero.whale = false;
    pitch = .485f;
    zoom = lobby ? 10.72f : 12.45f;
    solar = 2.03f;
    health = float(maxHP());
    enemies.clear();
    for (int k = 0; k < R::hounds; ++k) {
        V p = R::center + V{(k - 1.5f) * 2.97f, 0, k == 0 || k == 3 ? -1.4f : 1.7f};
        auto &e = enemies.emplace_back(p, 1);
        e.hp = e.maxhp = raid.hard ? 318.f : 211.f;
        e.cd = .27f * k;
    }
    for (int k = 0; k < 3; ++k)
        enemies.emplace_back(R::center, 3).hp = 0;
    auto &boss = enemies.emplace_back(R::center, 2);
    boss.hp = boss.maxhp = raid.hard ? 7850.f : 5175.f;
    target = 1;
    resetParty();
    rest = 4;
    if (tower) {
        raid.phase = R::Guardian;
        raid.gap = 1.73f;
        for (int k = 0; k < R::hounds; ++k)
            enemies[k].hp = 0;
        boss.hp = boss.maxhp = raid.hard ? 11400.f : 8160.f;
        target = R::boss;
        solar = 1.63f;
    }
    if (!lobby)
        sound.play(tower ? "frostGale" : "riftCall", .52f, .88f);
}
void leaveSanctum() {
    if (!suspended)
        return;
    static_cast<JourneyState &>(*this) = move(*suspended);
    suspended.reset();
    raid = {};
    sound.update(hero.p);
}
int sanctumAdds() const {
    int count = 0;
    for (int i = 0; i < eclipse::Run::boss; ++i)
        if (enemies[i].hp > 0)
            ++count;
    return count;
}
int linkedParty() const {
    int others = 0;
    for (const auto &a : party)
        if (a.hp > 0 && dist(a.p, raid.aim) < raid.radius())
            ++others;
    return others;
}
void finishSanctum(bool win, string reason) {
    if (trial.result)
        return;
    trial.result = win ? 1 : -1;
    raid.reason = move(reason);
    if (win) {
        raid.first = !raidBook().earned(raid.hard);
        raid.record = raidBook().clear(raid.hard, clamp(int(trial.time * 1000), 1, 180000));
    }
    sound.play(win ? "resonance" : "rumble", .65f, win ? 1.14f : .77f);
}
void dropShield() {
    using R = eclipse::Run;
    raid.phase = R::Shards;
    raid.pattern = R::None;
    raid.stun = raid.wind = 0;
    raid.ttl = raid.deadline();
    ++raid.seals;
    int n = raid.hard ? 3 : 2;
    for (int j = 0; j < n; ++j) {
        float angle = (raid.seals == 1 ? .5f : .26f) * pi + j * tau / n;
        V p = R::center + dir(angle) * 7.65f;
        auto &e = enemies[R::hounds + j];
        e = Enemy(p, 3);
        e.hp = e.maxhp = raid.hard ? 240.f : 175.f;
        effects.push_back({p, {}, rgb(0xff50bc), 0, .76f, 1});
    }
    target = closest(28);
    raid.say("결계 생성  ·  수정부터 파괴하세요", 2.1f);
    sound.play("riftCall", .6f, 1.16f);
}
void castSanctum() {
    using R = eclipse::Run;
    constexpr R::Pattern normal[] = {R::Crush, R::Chant, R::Halo, R::Share, R::Cross, R::Starfall};
    constexpr R::Pattern hard[] = {R::Cross, R::Chant, R::Share, R::Starfall, R::Halo, R::Crush};
    auto &r = raid;
    r.pattern = (r.hard ? hard : normal)[r.cycle++ % 6];
    r.angle = pi * .125f * (1 + (r.serial % 4));
    ++r.serial;
    r.aim = r.pattern == R::Starfall || r.pattern == R::Share ? land(hero.p.x, hero.p.z) : R::center;
    float duration = r.pattern == R::Share   ? 3.2f
                     : r.pattern == R::Halo  ? 2.64f
                     : r.pattern == R::Chant ? 2.15f
                     : r.pattern == R::Cross ? 2.01f
                                             : 1.66f;
    r.wind = r.total = duration * (r.hard ? .81f : 1.f);
    sound.play(r.pattern == R::Chant   ? "riftCall"
               : r.pattern == R::Share ? "belfry"
                                       : "comet",
               .49f, r.hard ? 1.21f : .9f);
    enemies.back().counterWindow = false;
}
void sanctumImpact() {
    using R = eclipse::Run;
    auto &r = raid;
    auto &b = enemies.back();
    bool chant = r.pattern == R::Chant, stack = r.pattern == R::Share;
    bool safe = dist(hero.p, r.aim) < r.radius();
    int count = linkedParty() + (safe ? 1 : 0);
    float power = chant                   ? 150.f
                  : stack                 ? (safe ? 184.f / max(1, count) : 170.f)
                  : r.pattern == R::Cross ? 84.f
                                          : 74.f;
    if (r.hard)
        power *= 1.32f;
    if (stack && safe && count >= 3) {
        ++r.links;
        r.say(format("{}인 결속   ·   피해 분담", count));
    }
    if (chant)
        r.say("차단 실패   ·   파티 전체 피해");
    if (b.counterWindow && evade > 0) {
        perfectDodge();
    } else if (chant || stack || (r.unsafe(hero.p) && evade <= 0)) {
        ++r.hits;
        health = max(0.f, health - power);
        flinch = .43f;
        shake = .33f;
        numbers.push_back({hero.p + V{0, 2.1f, 0}, format("-{}", int(ceil(power))), 0xff8476});
    }
    for (auto &a : party) {
        bool inside = dist(a.p, r.aim) < r.radius();
        if (chant || (stack ? inside : r.unsafe(a.p)))
            a.hp = max(0.f, a.hp - (chant ? 52.f : stack ? 46.f / max(1, count) : r.hard ? 48.f : 34.f));
    }
    effects.push_back({r.aim, {}, rgb(stack ? 0xffda6a : 0xff462d), 0, .61f, 1});
    sound.play(stack ? "align" : "nova", .5f, .74f);
    b.counterWindow = false;
    b.recoil = .46f;
    r.pattern = R::None;
    r.wind = 0;
    r.gap = r.hard ? .98f : 1.34f;
}
void sanctumStep(float dt, bool interrupt) {
    using R = eclipse::Run;
    auto &r = raid;
    auto &b = enemies.back();
    if (trial.result)
        return;
    if (trial.time >= r.limit()) {
        finishSanctum(false, "광폭화  ·  제한 시간 초과");
        return;
    }
    if (target < 0)
        target = closest(27);
    r.rupture = max(0.f, r.rupture - dt);
    r.noticeTime = max(0.f, r.noticeTime - dt);
    if (r.binds()) {
        if (!sanctumAdds()) {
            bool broken = r.phase == R::Shards;
            r.phase = R::Guardian;
            r.stun = broken ? 4.f : 0;
            r.gap = broken ? .18f : 1.24f;
            target = R::boss;
            sound.play("riftBreak", .55f);
            r.say(broken ? "결계 해제   ·   4초간 피해 +40%" : "수호자가 깨어났습니다", 1.6f);
        } else if (r.phase == R::Shards && (r.ttl -= dt) <= 0) {
            finishSanctum(false, "결계 폭발  ·  수정 파괴 시간 초과");
        }
        return;
    }
    b.yaw = heading(hero.p - b.p);
    b.hit = max(0.f, b.hit - dt);
    b.recoil = max(0.f, b.recoil - dt);
    if (r.seals < 2 && b.hp <= b.maxhp * (r.seals == 0 ? .66f : .33f) + .01f) {
        b.counterWindow = false;
        dropShield();
        return;
    }
    if (r.stun > 0) {
        r.stun = max(0.f, r.stun - dt);
        return;
    }
    if (r.wind <= 0) {
        if ((r.gap -= dt) <= 0)
            castSanctum();
        return;
    }
    if (r.pattern == R::Chant && interrupt && r.rupture <= 0) {
        ++r.interrupts;
        r.rupture = 8.f;
        r.stun = 3.f;
        r.wind = 0;
        r.gap = .25f;
        r.pattern = R::None;
        mana = min(100.f, mana + 27);
        b.recoil = .45f;
        r.say("시전 차단   ·   3초간 피해 +40%");
        sound.play("riftBreak", .66f, 1.18f);
        effects.push_back({hero.p + V{0, 1.2f, 0}, b.p + V{0, 2.66f, 0}, rgb(0x7dffe9), 0, .55f, 12});
        return;
    }
    if ((r.wind -= dt) <= 0)
        sanctumImpact();
}
void evadeSanctum(Companion &a, int k, V &goal) {
    using R = eclipse::Run;
    auto &r = raid;
    if (r.frost.on) {
        evadeBelfry(a, k, goal);
        return;
    }
    if (r.wind <= 0 || r.pattern == R::Chant)
        return;
    auto valid = [&](V p) { return flat(p - R::center).length() < 12.3f && world.clearWalk(a.p, p, .28f); };
    if (r.pattern == R::Share || r.pattern == R::Halo) {
        goal = r.aim + dir(k * tau / 3) * 2.75f;
        V delta = flat(goal - R::center);
        if (delta.length() > 12)
            goal = R::center + delta.unit() * 12;
    } else {
        if (!r.unsafe(a.p) && !r.unsafe(goal))
            return;
        float best = FLT_MAX;
        for (int j = 0; j < 24; ++j) {
            V q = R::center + dir(tau * j / 24 + r.angle) * 7.35f;
            float cost = dist(a.p, q) + .31f * dist(q, goal);
            if (cost < best && !r.unsafe(q) && valid(q)) {
                goal = q;
                best = cost;
            }
        }
    }
    a.fleeing = dist(goal, a.p) > .42f;
}
