#pragma once
#include "Skiff.h"
#include "StormRecord.h"
namespace convoy {
struct Input {
    V move{};
    bool fire = false, salvo = false, shield = false;
};
struct Run {
    enum State { Ready, Sailing, Paused, Refit, Won, Lost } state = Ready;
    enum Kind { Ram, Mine, Gun, Crown };
    struct Foe {
        Kind kind;
        V p;
        int hp, maxhp, life = 0, flash = 0;
        float yaw = pi;
        int gunId = 0;
        float drift = 0;
    };
    struct Torpedo {
        V p, velocity;
        int source = 0;
        bool reflected = false;
    };
    struct Blast {
        V p;
        int delay;
    };
    struct Spark {
        V p;
        unsigned color;
        float radius;
        int age = 0;
    };
    struct Ray {
        V p, q;
        bool big;
        int age = 0;
    };
    static constexpr int hz = 120, shieldWait = 804, maxCharge = 8, parryWindow = 42;
    static constexpr float width = 15.5f, low = -9, high = 14, range = 11.7f, blastRadius = 3.3f;
    static constexpr V center{0, 0, -1.4f};
    static constexpr const char *areas[] = {"붉은 여울", "등불 수로", "왕관의 문"};
    bool active = false, hard = false, angler = false, record = false, repaired = false, timeout = false;
    int gear = 0, stage = 0, age = 0, ticks = 0, caravan = 12, hull = 6, charge = 0;
    int ward = 0, cooldown = 0, reload = 0, stun = 0, grace = 0, rattle = 0, hit = 0, notice = 0;
    int kills = 0, guards = 0, bursts = 0, wounds = 0, crates = 0;
    int reflections = 0, counterText = 0, launcher = 0;
    float aftermath = 0;
    bool sinking() const { return state == Won && aftermath < 1.08f; }
    int power = 0, field = 0, service = 0;
    int nextRam = 0, nextGun = 0, nextMine = 0, nextBlast = 0, serial = 0;
    Input pending{};
    V velocity{}, bubble{}, supply{};
    bool offered = false;
    float clock = 0;
    double carry = 0;
    water::Skiff boat;
    vector<Foe> foes;
    vector<Torpedo> missiles;
    vector<Blast> blasts;
    vector<Spark> sparks;
    vector<Ray> rays;
    bool finished() const { return state == Won || state == Lost; }
    int lives() const { return hard ? 5 : 6; }
    int cargo() const { return hard ? 10 : 12; }
    int limit() const { return hz * (stage == 0 ? 21 : stage == 1 ? 24 : hard ? 38 : 45); }
    int reloadTime() const { return gear == 1 ? 25 : 30; }
    int duration() const { return 288 + field * 108; }
    float radius() const { return 6.0f + field * .9f; }
    float speed() const { return hard ? 5.1f : 4.27f; }
    int flagship() const { return hard ? 196 : 144; }
    int interval(Kind kind) const { return hard ? (kind == Crown ? 218 : 301) : (kind == Crown ? 276 : 359); }
    int points() const {
        return kills * 100 + guards * 65 + reflections * 150 + crates * 175 + caravan * 240 + hull * 80 +
               stage * 650 + (state == Won ? 1500 + max(0, limit() - age) / 6 : 0);
    }
    int elapsed() const { return ticks * 1000 / hz; }
    void open(bool tough = false, int module = 0, bool explored = false) {
        *this = {};
        active = true;
        hard = tough;
        gear = module;
        angler = explored;
        charge = angler ? 2 : 0;
        hull = lives();
        caravan = cargo();
        boat.depart();
        boat.x = -4.2f;
        boat.z = -2.2f;
        boat.yaw = 0;
    }
    void beginLeg() {
        state = Sailing;
        age = serial = counterText = launcher = 0;
        cooldown = ward = reload = stun = hit = grace = notice = rattle = 0;
        nextRam = hz;
        nextGun = stage == 0 ? hz * 6 : hz;
        nextMine = hz * 3;
        nextBlast = hz * 3;
        offered = false;
        pending = {};
        carry = 0;
        velocity = {};
        boat.x = -4.2f;
        boat.z = -2.2f;
        boat.speed = boat.bank = boat.yaw = 0;
        boat.wash.clear();
        foes.clear();
        missiles.clear();
        blasts.clear();
        sparks.clear();
        rays.clear();
        if (stage == 2) {
            foes.push_back({Crown, {0, 0, 12.4f}, flagship(), flagship()});
            foes.back().gunId = ++launcher;
        }
    }
    void start() {
        open(hard, gear, angler);
        beginLeg();
    }
    bool choose(int k) {
        if (state != Refit || k < 1 || k > 3)
            return false;
        if (k == 1)
            ++power;
        if (k == 2)
            ++field;
        if (k == 3) {
            ++service;
            hull = min(lives(), hull + 3);
            caravan = min(cargo(), caravan + 4);
        }
        ++stage;
        beginLeg();
        return true;
    }
    void pause() {
        if (state == Sailing)
            state = Paused;
        else if (state == Paused)
            state = Sailing;
        pending = {};
    }
    void spark(V p, unsigned c, float r) { sparks.push_back({p, c, r}); }
    void gain(int n) { charge = min(maxCharge, charge + n); }
    bool protects(V p) const { return ward > 0 && dist(p, bubble) <= radius(); }
    static bool docked(V p, float padding = 0) {
        V d = p - center;
        return sq(d.x / (1.42f + padding)) + sq(d.z / (2.76f + padding)) <= 1;
    }
    // Auto-lock gives priority to an imminent collision with the convoy.
    int aim() const {
        int best = -1;
        float cost = 1e5f;
        for (int i = 0; i < int(foes.size()); ++i) {
            auto &e = foes[i];
            float d = dist(e.p, boat.pos());
            if (e.hp <= 0 || d > range)
                continue;
            float value = d + .39f * dist(e.p, center);
            if ((e.kind == Ram || e.kind == Mine) && dist(e.p, center) < 7.1f)
                value -= 10;
            if (value < cost) {
                cost = value;
                best = i;
            }
        }
        return best;
    }
    template <class Emit> void block(V p, Emit &emit) {
        ++guards;
        gain(2);
        spark(p, 0x5fffe7, 1.81f);
        emit("perfect", .33f, 1.31f);
    }
    template <class Emit> void hurt(bool transport, Emit &emit) {
        if (transport) {
            if (grace || caravan <= 0)
                return;
            --caravan;
            ++wounds;
            grace = 72;
            rattle = 35;
            spark(center, 0xff673c, 2.17f);
        } else {
            if (stun || hull <= 0)
                return;
            --hull;
            stun = 119;
            hit = 34;
            spark(boat.pos(), 0xff9b3c, 1.57f);
            if (gear == 3 && hull == 1 && !repaired) {
                hull += 2;
                repaired = true;
                notice = 156;
                emit("mend", .53f, 1.27f);
            }
        }
        emit("impact", .51f, .74f);
        if (!hull || !caravan)
            state = Lost;
    }
    template <class Emit> void launch(Emit &emit) {
        auto add = [&](Kind kind, float sign, float z, int hp) {
            float x =
                kind == Mine ? sign * (.88f + 1.16f * (serial % 2)) : sign * (kind == Gun ? 13.6f : 11.8f);
            // Keep the center lane clear for the flagship. Mines ride a diagonal current from its far side.
            if (stage == 2) {
                if (kind == Ram) {
                    x = sign * width;
                    z = 6.35f;
                } else if (kind == Mine) {
                    x = sin((age + 102) * .0074f) > 0 ? -11.8f : 11.8f;
                    z = 13.7f;
                }
            }
            foes.push_back({kind, {x, 0, z}, hp, hp});
            if (stage == 2 && kind == Mine)
                foes.back().drift = x < 0 ? .79f : -.79f;
            if (kind == Gun)
                foes.back().gunId = ++launcher;
        };
        if (age >= nextRam && (stage == 2 || age < limit() - hz * 3)) {
            ++serial;
            float sign = serial % 2 ? 1.f : -1.f;
            add(Ram, sign, serial % 3 == 0 ? 4.5f : 14.2f, hard ? 10 : 7);
            if (stage >= 1 && serial % 3 == 0)
                add(Ram, -sign, 13.8f, hard ? 8 : 6);
            nextRam += stage == 0 ? (hard ? 366 : 431) : stage == 1 ? (hard ? 352 : 408) : (hard ? 438 : 572);
            emit("comet", .22f, 1.16f);
        }
        if (age >= nextMine && (stage == 2 || age < limit() - 4 * hz)) {
            add(Mine, serial % 2 ? -1.f : 1.f, 15, hard ? 5 : 4);
            if (stage == 1 && serial % 2 == 0)
                add(Mine, serial % 2 ? 1.f : -1.f, 17, 4);
            nextMine += stage == 0 ? 633 : stage == 1 ? 478 : 671;
        }
        if (stage < 2 && age >= nextGun && age < limit() - 4 * hz) {
            add(Gun, (stage == 0 ? serial : serial + 1) % 2 ? -1.f : 1.f, 14.6f, hard ? 17 : 13);
            nextGun += stage == 0 ? 1106 : hard ? 625 : 740;
            emit("belfry", .25f, .79f);
        }
        if (stage == 2 && age >= nextBlast) {
            blasts.push_back({boat.pos(), hard ? 118 : 159});
            if (hard && age > hz * 6)
                blasts.push_back({center, 195});
            nextBlast += hard ? 538 : 619;
            emit("rumble", .38f, 1.1f);
        }
        if (age == hz * 9 || (stage == 2 && age == hz * 21)) {
            supply = {stage % 2 ? 7.8f : -7.8f, 0, 14};
            offered = true;
            emit("facet", .42f, 1.3f);
        }
    }
    template <class Emit> void strike(Foe &e, int damage, Emit &emit) {
        e.hp = max(0, e.hp - damage);
        e.flash = 14;
        if (!e.hp) {
            ++kills;
            spark(e.p, 0xff8841, e.kind == Crown ? 6.1f : 2.31f);
            emit("fire", .38f, e.kind == Crown ? .61f : 1.1f);
            if (e.kind == Crown) {
                state = Won;
                emit("resonance", .73f, 1.f);
            }
        }
    }
    template <class Emit> void fire(bool big, Emit &emit) {
        int at = aim();
        if (at < 0)
            return;
        V target = foes[at].p;
        reload = big ? 42 : reloadTime();
        if (big) {
            charge = 0;
            ++bursts;
            spark(target, 0xffd05f, 4.52f);
        } else
            gain(1);
        int damage = big ? (gear == 2 ? 12 : 9) : 2 + power;
        rays.push_back({boat.pos() + V{0, 1.03f, .34f}, target + V{0, .89f, 0}, big});
        emit(big ? "nova" : "bolt", big ? .57f : .26f, big ? .81f : 1.27f);
        for (int k = 0; k < int(foes.size()); ++k) {
            auto &e = foes[k];
            if (e.hp <= 0 || (k != at && (!big || dist(e.p, target) > 4.55f)))
                continue;
            strike(e, damage, emit);
        }
    }
    template <class Emit> void enemies(Emit &emit) {
        for (auto &e : foes) {
            if (e.hp <= 0)
                continue;
            ++e.life;
            if (e.flash > 0)
                --e.flash;
            if (e.kind == Ram || e.kind == Mine) {
                if (e.kind == Ram) {
                    V n = (center - e.p).unit();
                    e.yaw = heading(n);
                    e.p += n * (speed() / hz);
                } else {
                    float advance = (hard ? 4.41f : 3.74f) / hz;
                    e.p.z -= advance;
                    e.p.x += e.drift * advance;
                }
                bool collision = dist(e.p, boat.pos()) < (e.kind == Ram ? 1.81f : 1.45f);
                if (protects(e.p)) {
                    e.hp = 0;
                    block(e.p, emit);
                } else if (collision || docked(e.p, .93f)) {
                    e.hp = 0;
                    hurt(!collision, emit);
                } else if (e.p.z < low - 2)
                    e.hp = 0;
            } else {
                bool boss = e.kind == Crown;
                int cadence = interval(e.kind);
                if (boss) {
                    e.p.x = 7.1f * sin(age * .0074f);
                    e.p.z = 11.71f + .66f * cos(age * .0052f);
                } else {
                    e.p.x = copysignf(13.6f - 3.69f * smooth(e.life / 182.f), e.p.x);
                    e.p.z = 14.6f - min(7.f, e.life * .034f) + 1.87f * sin(e.life * .011f);
                    if (e.life > hz * 12) {
                        e.hp = 0;
                        continue;
                    }
                }
                e.yaw = heading(center - e.p);
                if (e.life % cadence == cadence - 64)
                    emit("ratchet", .31f, 1.04f);
                if (e.life % cadence == 0) {
                    auto shoot = [&](V to, float dx) {
                        V from = e.p + V{dx, 0, -.63f};
                        missiles.push_back({from, (to - from).unit() * (hard ? 9.66f : 8.19f), e.gunId});
                    };
                    shoot(center, boss ? -1.36f : 0);
                    if (boss)
                        shoot(boat.pos(), 1.36f);
                    emit("convoyGun", .62f, boss ? .76f : 1.f);
                }
            }
            if (state == Lost)
                return;
        }
        erase_if(foes, [](auto &v) { return v.hp <= 0; });
        for (auto &b : missiles) {
            // Gun IDs outlive vector reordering. A return round cannot hit a replacement ship.
            auto source = find_if(foes.begin(), foes.end(),
                                  [&](const Foe &e) { return b.source && e.hp > 0 && b.source == e.gunId; });
            if (b.reflected) {
                if (source == foes.end()) {
                    b.p.z = -40;
                    continue;
                }
                b.velocity = (source->p - b.p).unit() * 24;
                b.p += b.velocity * (1.f / hz);
                if (dist(b.p, source->p) < 1.37f) {
                    b.p.z = -40;
                    spark(source->p, 0x42ffda, 2.53f);
                    strike(*source, 7, emit);
                    if (state == Won)
                        return;
                }
                continue;
            }
            b.p += b.velocity * (1.f / hz);
            bool collision = dist(boat.pos(), b.p) < 1.03f;
            if (protects(b.p)) {
                block(b.p, emit);
                if (ward > duration() - parryWindow && source != foes.end()) {
                    b.reflected = true;
                    b.velocity = (source->p - b.p).unit() * 24;
                    ++reflections;
                    counterText = 132;
                    emit("riposte", .59f, 1.21f);
                } else
                    b.p.z = -40;
            } else if (collision || docked(b.p, .27f)) {
                hurt(!collision, emit);
                b.p.z = -40;
            }
            if (state == Lost)
                return;
        }
        erase_if(foes, [](auto &v) { return v.hp <= 0; });
        erase_if(missiles,
                 [](auto &b) { return b.p.z < low - 2 || b.p.z > high + 5 || abs(b.p.x) > width + 3; });
        for (auto &b : blasts)
            if (!--b.delay) {
                spark(b.p, 0xff5c44, blastRadius);
                emit("thunder", .56f, 1.31f);
                if (protects(b.p))
                    block(b.p, emit);
                else {
                    if (dist(b.p, boat.pos()) < blastRadius && !protects(boat.pos()))
                        hurt(false, emit);
                    if (dist(b.p, center) < blastRadius && !protects(center))
                        hurt(true, emit);
                }
            }
        erase_if(blasts, [](auto &b) { return b.delay <= 0; });
    }
    template <class Emit> void step(Input in, Emit &emit) {
        ++age;
        ++ticks;
        clock = boat.time = float(ticks) / hz;
        for (auto timer : {&ward, &cooldown, &reload, &stun, &grace, &rattle, &hit, &notice, &counterText})
            if (*timer > 0)
                --*timer;
        erase_if(sparks, [](auto &v) { return ++v.age > 56; });
        erase_if(rays, [](auto &v) { return ++v.age > 21; });
        velocity = mix(velocity, in.move.unit() * 10.6f, .092f);
        auto p = boat.pos() + velocity * (1.f / hz);
        p.x = clamp(p.x, -width, width);
        p.z = clamp(p.z, low, high);
        if (docked(p, .95f)) {
            V rel = p - center;
            rel = rel * (1 / sqrt(max(.001f, sq(rel.x / 2.37f) + sq(rel.z / 3.71f))));
            p = center + rel;
            V n = V{rel.x / sq(2.37f), 0, rel.z / sq(3.71f)}.unit();
            velocity += n * (-min(0.f, dot(n, velocity)));
        }
        for (auto &e : foes)
            if (e.kind == Gun || e.kind == Crown) {
                float distance = dist(p, e.p), limit = e.kind == Crown ? 4.36f : 2.45f;
                if (distance < limit) {
                    V axis = distance < .001f ? V{0, 0, -1} : (p - e.p).unit();
                    p = e.p + axis * limit;
                    p.z = min(p.z, high);
                    p.x = clamp(p.x, -width, width);
                    velocity += axis * (-min(0.f, dot(velocity, axis)));
                }
            }
        boat.x = p.x;
        boat.z = p.z;
        boat.speed = velocity.length();
        boat.bank = lerp(boat.bank, -velocity.x * .017f, .13f);
        boat.wheel = remainderf(boat.wheel + boat.speed * .012f, tau);
        boat.trace();
        if (pending.shield && !cooldown) {
            bubble = p;
            ward = duration();
            cooldown = shieldWait;
            emit("convoyWard", .61f, 1.f);
        }
        launch(emit);
        int lock = aim();
        float angle = lock < 0 ? velocity.x * .051f : heading(foes[lock].p - p);
        boat.yaw = remainderf(boat.yaw + remainderf(angle - boat.yaw, tau) * .16f, tau);
        if (pending.salvo && charge == maxCharge)
            fire(true, emit);
        else if (in.fire && !reload)
            fire(false, emit);
        pending = {};
        if (state != Sailing)
            return;
        if (offered) {
            supply.z -= 2.62f / hz;
            if (dist(supply, p) < 2.14f) {
                ++crates;
                offered = false;
                hull = min(lives(), hull + 1);
                caravan = min(cargo(), caravan + 2);
                gain(3);
                notice = 144;
                spark(p, 0x62ffe3, 2.f);
                emit("mend", .48f, 1.1f);
            } else if (supply.z < low - 1)
                offered = false;
        }
        enemies(emit);
        if (state == Sailing && age >= limit()) {
            if (stage == 2) {
                timeout = true;
                state = Lost;
            } else {
                state = Refit;
                emit("unfold", .54f, 1.f);
            }
        }
        if (state == Lost)
            emit("rumble", .6f, .62f);
    }
    template <class Emit> void tick(float dt, Input in, Emit emit) {
        if (state == Ready || state == Won) {
            clock += dt;
            if (state == Won)
                aftermath += dt;
            boat.time = clock;
            return;
        }
        if (state != Sailing)
            return;
        pending.shield |= in.shield;
        pending.salvo |= in.salvo;
        carry += double(dt) * hz;
        while (carry >= 1 && state == Sailing) {
            carry -= 1;
            step(in, emit);
        }
    }
    void render(Meshes &m, Scene &scene, float w, float h) const;
};
} // namespace convoy
#include "ConvoyWorld.inl"
