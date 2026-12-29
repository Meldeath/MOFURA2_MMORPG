upland::Land continent;
upland::Range trek;
#include "RedmoonTravel.inl"
#include "EmberPlay.inl"
#include "VanguardPlay.inl"
#include "FlotillaPlay.inl"
void openRange(fs::path path) {
    continent.load();
    suspended = make_unique<JourneyState>(static_cast<JourneyState &>(*this));
    trek = {};
    trek.active = true;
    trek.log.load(path, continent);
    auto &l = trek.log;
    hero.p = l.where;
    face = yaw = l.yaw;
    pitch = .076f;
    zoom = 5.92f;
    clock = 1;
    riding = glide = running = false;
    grounded = true;
    pace = attack = step = vertical = rest = strideBlend = evade = dodge = 0;
    health = 300;
    mana = 100;
    for (float &c : cd)
        c = 0;
    enemies.clear();
    resetCombat();
    target = -1;
    for (auto s : continent.sites)
        if (s.type == 3) {
            Enemy e(s.p, 2);
            e.hp = e.maxhp = 620 + 51.f * s.region;
            enemies.push_back(e);
        }
    trek.region = dist(hero.p, upland::altar) < 115 ? 19 : continent.nearby(hero.p).zone;
    if (int i = upland::fortNear(hero.p, 93); i >= 0)
        trek.region = 20 + i;
    trek.regionTime = 4;
    if (l.fresh) {
        l.pin = continent.sites[3].p;
        l.marked = true;
        trek.say("금빛 표식에서 F로 유물 획득   ·   M 지도에서 적월로 이동", 6);
    }
    sound.play("glide", .38f);
}
// An optional starting point. Activation, travel and rewards still use normal site rules.
void approachCapital() {
    V hub = continent.sites[10].p;
    hero.p = continent.ground(hub.x, hub.z - 51);
    face = yaw = 0;
    pitch = -.236f;
    zoom = 6.19f;
    trek.region = 1;
    trek.sky.set(1);
    trek.regionTime = 2;
    if (trek.log.fresh)
        trek.log.marked = false;
    trek.say(trek.log.found[10] ? "연무 왕도   ·   남문" : "남문을 지나 하늘탑 가까이에서 F로 거점을 여세요",
             5);
}
void rangeSave() {
    if (!trek.active)
        return;
    auto &log = trek.log;
    log.where = hero.p;
    log.yaw = yaw;
    // A flight ring is temporary. Re-entry is always on the surface.
    bool marked = log.marked;
    if (trek.lane)
        log.marked = false;
    log.save();
    log.marked = marked;
    trek.autosave = 0;
}
void leaveRange() {
    if (!trek.active)
        return;
    rangeSave();
    static_cast<JourneyState &>(*this) = move(*suspended);
    suspended.reset();
    trek = {};
    sound.update(hero.p);
}
int closestSite(bool unseen = false) const {
    float best = 1e9;
    int selected = -1;
    for (int i = 0; i < upland::count; ++i) {
        if (unseen && trek.log.found[i])
            continue;
        auto p = continent.sites[i].p;
        float d = dist(hero.p, p);
        if (d < best) {
            selected = i;
            best = d;
        }
    }
    return selected;
}
void markRange(V p) {
    auto &a = trek.log;
    a.pin = p;
    a.marked = true;
    trek.say(format("목적지 지정   ·   {:.0f} m", dist(hero.p, p)), 1.9f);
}
bool rangeWarp(int i) {
    if (i < 0 || i >= upland::count || !trek.log.found[i] || continent.sites[i].type > 1)
        return false;
    auto p = continent.sites[i].p;
    hero.p = p + V{0, 0, 10};
    trek.heart = {};
    if (trek.fleet.aboard)
        zoom = 8.15f;
    trek.fleet = {};
    trek.siege = {};
    trek.log.home = i;
    trek.lane = trek.approach = 0;
    trek.map = trek.pause = glide = riding = trek.autorun = false;
    grounded = true;
    face = yaw = vertical = attack = evade = rest = trek.boost = 0;
    trek.enemy = trek.nearSite = -1;
    trek.region = continent.nearby(hero.p).zone;
    if (trek.log.marked && dist(trek.log.pin, p) < 18)
        trek.log.marked = false;
    trek.regionTime = 2;
    health = 300;
    pitch = .16f;
    trek.say(string(upland::regions[continent.sites[i].region]) + "   ·   이동 완료");
    sound.play("ratchet", .42f);
    rangeSave();
    return true;
}
void claimRange(int n) {
    auto &s = continent.sites[n];
    auto &l = trek.log;
    if (l.marked && dist(s.p, l.pin) < 18)
        l.marked = false;
    bool first = !l.found[n];
    l.found[n] = true;
    if (s.type < 2) {
        health = 300;
        l.home = n;
        trek.say(first ? "거점 개방   ·   지도에서 빠른 이동 가능" : "귀환 거점 설정   ·   생명력 회복");
    } else if (s.type == 2) {
        trek.say(format("유물 상자   {}/54   ·   날개 최고 속도 +1 m/s", l.total(2)));
    } else if (s.type == 3) {
        health = 300;
        trek.say(format("수호자 격파   {}/36   ·   공격력 +4", l.total(3)), 3);
    } else {
        glide = true;
        grounded = riding = false;
        vertical = 48;
        trek.boost = 3.4f;
        trek.boostCd = 0;
        trek.say("상승 기류   ·   비행 가속");
    }
    if (first && l.total() == upland::count)
        trek.say("두 대륙 답사 완료   ·   모든 탐험 지점 180곳 발견", 7);
    sound.play(s.type == 4 ? "glide" : "resonance", .46f);
    rangeSave();
}
void rangeBattle(float dt, const upland::Input &c) {
    auto &r = trek;
    r.enemy = -1;
    for (int k = 0; k < int(enemies.size()); k++) {
        int key = k / 2 * 10 + 6 + k % 2;
        if (r.log.found[key])
            continue;
        auto &e = enemies[k];
        float d = dist(hero.p, e.home);
        if (d > 40 || abs(hero.p.y - e.home.y) > 14) {
            e.p = e.home;
            e.hp = e.maxhp;
            e.cd = .6f;
            e.wind = e.hit = 0;
            continue;
        }
        r.enemy = k;
        float gap = dist(e.p, hero.p);
        e.yaw = heading(hero.p - e.p);
        e.hit = max(0.f, e.hit - dt);
        e.motion = 0;
        if (c.heal && cd[3] <= 0 && health < 300) {
            health = min(300.f, health + 98);
            cd[3] = 8;
            sound.play("mend", .43f);
        }
        bool heavy = c.skill && cd[1] <= 0;
        if ((heavy || c.hit) && attack <= .024f && !glide && !riding) {
            float reach = hero.job ? 30.f : heavy ? 11.f : 5.4f;
            if (gap < reach && abs(hero.p.y - e.p.y) < 5) {
                stance = stance % 3 + 1;
                face = heading(e.p - hero.p);
                int damage =
                    (heavy ? 139 : (hero.job == 0 ? 59 : 46) + (stance == 3 ? 20 : 0)) + 4 * r.log.total(3);
                if (counter > 0) {
                    damage = damage * 3 / 2;
                    counter = 0;
                }
                attack = .45f;
                e.hit = .2f;
                e.hp = max(0.f, e.hp - damage);
                r.hitTime = .28f;
                if (heavy)
                    cd[1] = 3.6f;
                sound.play(heavy ? "nova" : hero.job ? "bolt" : "slash", .41f);
                r.aim = e.p + V{0, 2.9f, 0};
                if (e.hp == 0) {
                    r.enemy = -1;
                    claimRange(key);
                    return;
                }
            } else if (r.notice < .1f)
                r.say(format("공격 사거리   ·   {:.0f} m 안으로 접근", reach), 1.3f);
        }
        if (e.wind > 0) {
            if ((e.wind = max(0.f, e.wind - dt)) <= 0) {
                if (dist(hero.p, e.strike) < e.blast() && hero.p.y - e.strike.y < 5) {
                    if (evade <= 0) {
                        health -= e.enraged() ? 104 : 76;
                        flinch = .29f;
                        sound.play("impact", .44f);
                    } else {
                        counter = 3;
                        r.say("회피 성공   ·   다음 공격 +50%", 1.5f);
                    }
                }
                e.cd = e.enraged() ? .82f : 1.41f;
                if (health <= 0) {
                    rangeWarp(r.log.home);
                    r.say("전투 불능   ·   마지막 거점에서 부활");
                    return;
                }
            }
        } else if ((e.cd -= dt) <= 0 && d < 27) {
            e.comet = gap > 6 || (++e.strikes % 3) == 0;
            e.strike = e.comet ? continent.ground(hero.p.x, hero.p.z) : e.p;
            e.wind = e.enraged() ? .94f : 1.26f;
            sound.play("rumble", .37f);
        } else if (gap > 3.7f && d < 27) {
            V q = e.p + dir(e.yaw) * (dt * 4.3f);
            e.p = continent.ground(q.x, q.z);
            e.motion = 1;
            e.pace += dt * 6;
        }
    }
    if (r.enemy < 0 && !glide)
        health = min(300.f, health + dt * 6);
}
void rangeTick(float dt, upland::Input c) {
    auto &r = trek;
    if (r.pause || r.map || r.help)
        return;
    clock += dt;
    r.sky.tick(dt);
    if (r.fleet.aboard) {
        fleetTick(dt, c);
        return;
    }
    r.heart.finish = max(0.f, r.heart.finish - dt);
    r.siege.finish = max(0.f, r.siege.finish - dt);
    if (r.inCombat()) {
        c.wing = c.ride = c.jump = false;
        r.autorun = false;
    }
    for (float *t : {&evade, &dodge, &r.boost, &r.boostCd, &r.notice, &attack, &r.regionTime, &r.hitTime,
                     &counter, &flinch, &cd[1], &cd[3]})
        *t = max(0.f, *t - dt);
    yaw = remainderf(yaw + c.turn, tau);
    pitch = clamp(pitch + c.tilt, -.74f, 1.22f);
    zoom = clamp(zoom + c.zoom, 3.2f, 24.f);
    if (c.ride && grounded) {
        riding = !riding;
        sound.play("hoof", .4f);
    }
    if (c.wing || (c.jump && !grounded)) {
        glide = !glide;
        riding = false;
        if (glide) {
            vertical = max(11.f, vertical);
            grounded = false;
            sound.play("glide", .56f);
        } else
            r.boost = 0;
    } else if (c.jump) {
        vertical = 10;
        grounded = false;
    }
    if (c.dash && glide && r.boostCd <= 0) {
        r.boost = 2.7f;
        r.boostCd = r.log.bestMs[0] ? 4.f : 5.f;
        vertical = 31;
        sound.play("glide", .58f, 1.27f);
    }
    V motion = dir(yaw) * (r.autorun ? 1.f : c.up) + dir(yaw + pi / 2) * c.side;
    if (motion.length() > 1)
        motion = motion.unit();
    if (c.dash && !glide && dodge <= 0) {
        evade = .38f;
        dodge = r.log.bestMs[1] ? 1.45f : 1.84f;
        dashDir = motion.length() > .01f ? motion : dir(yaw) * -1.f;
        sound.play("step", .38f);
    }
    bool lake = continent.height(hero.p.x, hero.p.z) < 0;
    speed = glide    ? (c.run ? 49.f + r.log.total(2) : 31.f) + (r.boost > 0 ? 34 : 0)
            : riding ? (c.run ? 32.f : 18.f)
            : lake   ? 13.f
            : c.run  ? 10.6f
                     : 6.3f;
    auto previous = hero.p;
    V delta = (evade > 0 ? dashDir * 22.f : motion * speed) * dt;
    V q = previous + delta;
    float bound = upland::edge - .5f;
    q.x = clamp(q.x, -bound, bound + upland::span);
    q.z = clamp(q.z, -bound, bound);
    if (grounded || !glide || q.y - continent.height(q.x, q.z) < 165)
        q = r.siege.slide(continent.slide(q));
    V stepPoint = continent.ground(q.x, q.z);
    float dh = stepPoint.y - hero.p.y;
    if (grounded && abs(dh) > delta.length() * .55f && delta.length() > .001f) {
        q = mix(previous, q, max(.16f, delta.length() / sqrt(dot(delta, delta) + dh * dh)));
        stepPoint = continent.ground(q.x, q.z);
    }
    if (!grounded) {
        if (glide) {
            float targetSpeed = c.dive        ? -45.f
                                : c.rise      ? 28.f
                                : r.lane      ? clamp((upland::laneHeight - hero.p.y) * 4, -15.f, 15.f)
                                : r.boost > 0 ? 18.f
                                              : -3.45f;
            vertical = lerp(vertical, targetSpeed, 1 - exp(-dt * 4));
        } else
            vertical = max(-61.f, vertical - dt * 26.f);
        q.y = min(1580.f, q.y + vertical * dt);
        if (q.y <= stepPoint.y) {
            if (glide && c.rise && !c.dive)
                q.y = stepPoint.y + .18f;
            else {
                grounded = true;
                vertical = 0;
                glide = false;
                r.boost = 0;
            }
        }
    }
    hero.p = grounded ? stepPoint : q;
    passage(previous);
    float travelDistance = dist(previous, hero.p);
    running = travelDistance > dt * .25f;
    if (running) {
        face += remainderf(heading(motion) - face, tau) * min(1.f, dt * 12);
        pace += travelDistance * (riding ? .63f : 1.74f);
        if (grounded && (r.step -= travelDistance) <= 0) {
            sound.play(lake ? "harborFoam" : riding ? "hoof" : "step", .20f, 1.04f);
            r.step = riding ? 5.4f : lake ? 6 : 2.05f;
        }
    }
    strideBlend = lerp(strideBlend, running ? 1.f : 0.f, 1 - exp(-dt * 11));
    int area = hero.p.x > 3816 && hero.p.x < 5084 ? 18 : continent.nearby(hero.p).zone;
    if (dist(hero.p, upland::altar) < 115)
        area = 19;
    if (int i = upland::fortNear(hero.p, 93); i >= 0)
        area = 20 + i;
    if (area != r.region) {
        r.regionTime = 2.5f;
        r.region = area;
    }
    int k = closestSite();
    auto &site = continent.sites[k];
    r.nearSite = (hero.p - site.p).length() < (site.type == 0 ? 15.f : 9.f) ? k : -1;
    if (c.interact && r.nearSite >= 0 && site.type != 3 && (site.type != 2 || !r.log.found[k]))
        claimRange(k);
    if (r.log.marked && (hero.p - r.log.pin).length() < 4 && r.nearSite < 0) {
        r.log.marked = false;
        r.say("목적지 도착");
    }
    if ((hero.p.x < -4093 || hero.p.x > 12285 || abs(hero.p.z) > 4093) && running == false &&
        motion.length() > .01f && r.notice <= 0)
        r.say("대륙 경계   ·   방향을 돌려주세요");
    if (r.siege.active || upland::fortFloor(hero.p) >= 0)
        siegeTick(dt, c);
    else if (r.heart.active || upland::atAltar(hero.p))
        heartTick(dt, c);
    else
        rangeBattle(dt, c);
    if ((r.autosave += dt) > 16)
        rangeSave();
    sound.update(hero.p, Hall::Outside, 0, lake, false, glide ? .81f : lake ? -1.f : .12f);
}
