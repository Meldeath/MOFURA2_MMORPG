#pragma once
#include "Skiff.h"
#include "StormRecord.h"

namespace storm {
struct Input {
    V move{};
    bool fire = false, burst = false, dash = false;
};

struct Raid {
    static constexpr float edge = 11, bottom = -8, top = 4, capture = 1.85f;
    static constexpr int hz = 120, dashWait = 252, shotWait = 36, maxCharge = 10;
    static constexpr V origin{0, 0, 10};
    enum State { Ready, Battle, Paused, Won, Lost } state = Ready;
    enum Pattern { Quiet, Lightning, Volley, Surge } warning = Quiet;
    struct Bolt {
        V p, v;
    };
    struct Shot {
        V from;
        int age;
        bool burst;
    };
    struct Strike {
        V p;
        int age;
        float radius;
    };
    struct Wave {
        float z, gap;
        bool passed = false;
    };
    struct Pulse {
        V p;
        int age;
        unsigned tint;
    };
    vector<Bolt> bolts;
    vector<Shot> shots;
    vector<Strike> strikes;
    vector<Wave> waves;
    vector<Pulse> flashes;
    bool active = false, returning = false, hard = false, record = false, timeout = false;
    bool dashQueued = false, burstQueued = false, perfect = false;
    int phase = 0, ticks = 0, hull = 6, hp = 54, charge = 0, seals = 0, hits = 0, evades = 0, bursts = 0;
    int attack = 0, upcoming = 0, tell = 0, safe = 0, roll = 0, cooldown = 0, reload = 0, kick = 0, flash = 0;
    int breakTime = 0, evadeText = 0, repair = 0;
    int beacons = 0, guardText = 0;
    bool guard = false, repaired = false;
    int gear = 0, repairText = 0;
    bool charged = false, angler = false;
    float gap = 0, aim = 0, clock = 0, victory = 0;
    double carry = 0;
    V velocity{}, slide{};
    water::Skiff boat;
    int capacity() const { return hard ? 68 : 54; }
    int dashDelay() const { return dashWait - (beacons >= 2 ? 48 : 0); }
    bool canSail() const { return !returning && (state == Ready || finished()); }
    int lives() const { return hard ? 5 : 6; }
    int limit() const { return (hard ? 100 : 120) * hz; }
    int elapsed() const { return (ticks * 1000 + hz / 2) / hz; }
    float opening() const { return hard ? 1.75f : 2.36f; }
    int sealCount() const { return hard ? 3 : 2; }
    V seal(int k) const {
        if (k == 2)
            return {0, 0, 2.2f};
        bool north = (k == 1) == (phase == 1);
        return {k == 0 ? -8.f : 8.f, 0, north ? 1.8f : -5.6f};
    }
    V heart() const { return origin + V{0, 3.44f + .21f * sin(clock * 1.74f), 0}; }
    bool finished() const { return state == Won || state == Lost; }
    int gapIndex() const { return (attack + phase) % 3; }
    void open(bool back, bool difficult = false, int lit = 0, int equipment = 0,
              bool headStart = false, bool completeBook = false) {
        *this = {};
        active = true;
        returning = back;
        gear = equipment;
        beacons = lit;
        guard = beacons == 3;
        charged = headStart;
        angler = completeBook;
        charge = (beacons ? 5 : 0) + (charged ? 3 : 0) + (angler ? 2 : 0);
        hard = difficult;
        hp = capacity();
        hull = lives();
        boat.depart();
        boat.x = 0;
        boat.z = .35f;
        boat.yaw = 0;
    }
    void start() {
        open(returning, hard, beacons, gear, charged, angler);
        state = Battle;
        boat.z = -5;
        upcoming = hz;
    }
    void pause() {
        if (state == Battle)
            state = Paused;
        else if (state == Paused)
            state = Battle;
        dashQueued = burstQueued = false;
    }
    void calm() {
        bolts.clear();
        strikes.clear();
        waves.clear();
        warning = Quiet;
        tell = 0;
    }
    void pulse(V p, unsigned color) { flashes.push_back({p, 0, color}); }
    void gain(int n) { charge = min(maxCharge, charge + n); }
    template <class Emit> void hurt(Emit &emit) {
        if (roll > 0) {
            if (!perfect) {
                perfect = true;
                ++evades;
                gain(5);
                // A clean dodge also covers the trailing pellets of the same volley.
                safe = max(safe, 87);
                cooldown = max(0, cooldown - hz);
                evadeText = 85;
                pulse(boat.pos(), 0x66ffff);
                emit("perfect", .48f, 1.02f);
            }
            return;
        }
        if (safe > 0 || state != Battle)
            return;
        safe = 150;
        if (guard) {
            guard = false;
            guardText = 112;
            pulse(boat.pos(), 0xffdf8a);
            emit("unfold", .55f, 1.31f);
            return;
        }
        --hull;
        ++hits;
        kick = 36;
        pulse(boat.pos(), 0xff6b42);
        emit("impact", .51f, .71f);
        if (gear == 3 && hull == 1 && !repaired) {
            repaired = true;
            hull += 2;
            repairText = 128;
            pulse(boat.pos(), 0x72ffab);
            emit("mend", .56f, 1.25f);
        }
        if (!hull)
            state = Lost;
    }
    template <class Emit> void impact(bool burst, Emit &emit) {
        if (seals || hp <= 0)
            return;
        int amount = burst ? (gear == 2 ? 12 : 9) : 1;
        hp = max(0, hp - amount);
        flash = burst ? 27 : 8;
        if (!burst)
            gain(1);
        pulse(heart(), burst ? 0x59ecff : 0xffbe49);
        if (!hp && phase == 2) {
            state = Won;
            calm();
            emit("resonance", .75f, 1.f);
        } else if (!hp) {
            ++phase;
            hp = capacity();
            seals = (1 << sealCount()) - 1;
            calm();
            breakTime = 116;
            upcoming = ticks + hz;
            emit("sluice", .5f, 1.09f);
        }
    }
    template <class Emit> void pattern(Emit &emit) {
        if (ticks >= upcoming) {
            const int kind = array<int, 6>{0, 1, 2, 0, 2, 1}[(attack + phase) % 6];
            warning = kind == 0 ? Lightning : kind == 1 ? Volley : Surge;
            int interval = (hard ? 305 : 382) - phase * 32;
            upcoming = ticks + interval;
            tell = hard ? 105 : 143;
            gap = array<float, 3>{-6.f, 5.7f, 0.f}[gapIndex()];
            aim = heading(boat.pos() - origin);
            auto target = [&](V p, int delay) {
                p.x = clamp(p.x, -edge, edge);
                p.z = clamp(p.z, bottom, top);
                strikes.push_back({p, -delay, hard ? 2.77f : 2.54f});
            };
            if (warning == Lightning) {
                target(boat.pos(), tell);
                if (phase || hard) {
                    float side = boat.x > 0 ? -1.f : 1.f;
                    target(boat.pos() + V{side * 4.4f, 0, 1.1f}, tell + 29);
                    if (hard || phase == 2)
                        target(boat.pos() + V{side * 8.8f, 0, -1.1f}, tell + 60);
                }
            } else if (hard && phase == 2)
                target(boat.pos(), tell + 42);
            ++attack;
            emit(warning == Surge ? "rumble" : "comet", .34f, warning == Lightning ? 1.2f : .87f);
        }
        if (tell > 0 && !--tell) {
            if (warning == Volley) {
                int side = 2 + phase + int(hard);
                for (int k = -side; k <= side; ++k) {
                    auto v = dir(aim + k * (hard ? .211f : .259f));
                    if (v.z < -.12f)
                        bolts.push_back({origin, v * (hard ? 9.1f : 7.3f)});
                }
                emit("fire", .48f, .88f);
            } else if (warning == Surge) {
                waves.push_back({7.f, gap});
                emit("sluice", .64f, .74f);
            }
            warning = Quiet;
        }
        for (auto &s : strikes) {
            if (++s.age == 0) {
                if (dist(boat.pos(), s.p) <= s.radius)
                    hurt(emit);
                emit("thunder", .55f, 1.16f);
            }
        }
        for (auto &v : bolts) {
            v.p += v.v * (1.f / hz);
            if (dist(boat.pos(), v.p) < .91f) {
                hurt(emit);
                v.p.z = -22;
            }
        }
        for (auto &wave : waves) {
            wave.z -= (hard ? 10.f : 8.f) / hz;
            if (!wave.passed && wave.z <= boat.z + .45f) {
                if (abs(boat.x - wave.gap) > opening())
                    hurt(emit);
                wave.passed = true;
            }
        }
        erase_if(strikes, [](auto &s) { return s.age > 49; });
        erase_if(bolts, [](auto &v) { return v.p.z < -11 || abs(v.p.x) > 14; });
        erase_if(waves, [](auto &v) { return v.z < -11; });
    }
    template <class Emit> void step(Input in, Emit &emit) {
        ++ticks;
        clock = boat.time = ticks / float(hz);
        for (int *k : {&safe, &kick, &cooldown, &reload, &roll, &flash, &breakTime, &evadeText, &guardText,
                       &repairText, &repair})
            if (*k > 0)
                --*k;
        for (auto &p : flashes)
            ++p.age;
        erase_if(flashes, [](auto &p) { return p.age > 51; });
        V move = in.move.unit();
        if (dashQueued && !cooldown) {
            slide = move.length() > .1f ? move : V{boat.x > 0 ? -1.f : 1.f, 0, 0};
            cooldown = dashDelay();
            roll = 39;
            perfect = false;
            emit("glide", .44f, 1.37f);
        }
        dashQueued = false;
        velocity = roll > 0 ? slide * (roll > 12 ? 19.2f : 7.f) : mix(velocity, move * 7.65f, .156f);
        boat.x = clamp(boat.x + velocity.x / hz, -edge, edge);
        boat.z = clamp(boat.z + velocity.z / hz, bottom, top);
        boat.speed = velocity.length();
        boat.yaw = lerp(boat.yaw, heading(origin - boat.pos()) + .02f * velocity.x, .075f);
        boat.bank = lerp(boat.bank, -velocity.x * .014f, .086f);
        boat.wheel = remainderf(boat.wheel + boat.speed * .014f, tau);
        boat.trace();
        if (seals) {
            for (int j = 0; j < sealCount(); ++j) {
                if ((seals & (1 << j)) && dist(boat.pos(), seal(j)) <= capture) {
                    seals &= ~(1 << j);
                    pulse(seal(j), 0x4bffe1);
                    gain(3);
                    emit("align", .57f, .92f + j * .16f);
                    if (!seals) {
                        hull = min(lives(), hull + 1);
                        repair = 134;
                        safe = max(safe, 84);
                        emit("unfold", .62f, 1.22f);
                    }
                }
            }
        }
        // Salvos take time to reach the core. Never carry a surplus hit across a shield.
        if (!seals && (burstQueued && charge == maxCharge || in.fire && !reload)) {
            bool big = burstQueued && charge == maxCharge;
            if (big) {
                charge = 0;
                ++bursts;
            }
            shots.push_back({boat.pos() + V{0, 1.06f, .54f}, 0, big});
            reload = big ? 46 : gear == 1 ? 30 : shotWait;
            emit(big ? "nova" : "bolt", big ? .55f : .25f, big ? .81f : 1.25f);
        }
        burstQueued = false;
        for (auto &s : shots) {
            if (++s.age == 27)
                impact(s.burst, emit);
        }
        erase_if(shots, [&](auto &s) { return s.age >= 27 || seals || finished(); });
        if (state == Battle)
            pattern(emit);
        if (state == Battle && ticks >= limit()) {
            state = Lost;
            timeout = true;
        }
        if (state == Lost)
            emit("rumble", .57f, .64f);
    }
    template <class Emit> void tick(float dt, Input in, Emit emit) {
        if (state == Ready || state == Won) {
            clock += dt;
            boat.time = clock;
            if (state == Won) {
                victory += dt;
                flash = max(0, int(27 - 60 * victory));
                flashes.clear();
                safe = roll = kick = 0;
            }
            return;
        }
        if (state != Battle)
            return;
        dashQueued |= in.dash;
        burstQueued |= in.burst;
        carry += double(dt) * hz;
        while (carry >= 1 && state == Battle) {
            carry -= 1;
            step(in, emit);
        }
    }
    // A separate skiff and a stationary camera keep the whole combat surface in view.
    void render(Meshes &m, Scene &scene, float w, float h) const {
        m.start();
        float t = clock;
        float intro = state == Ready ? 1.f : 0.f;
        V eye = mix({0, 19, -20}, {0, 8.1f, -17.5f}, intro);
        V aimAt = mix({0, 1.45f, 0}, {0, 2.25f, 1}, intro);
        float zoom = max(1.f, 1.41f * h / w);
        eye = aimAt + (eye - aimAt) * zoom;
        scene.camera(eye, aimAt, {}, t, .55f, 1.52f, 52, w, h);
        scene.dawn = {1.25f, state == Won ? 1.f : .04f, float(phase), float(flash) / 27};
        scene.tracks[0] = {edge, bottom, top, opening()};
        auto &band = scene.tracks[1];
        band = {0, 0, 0, 0};
        if (!waves.empty())
            band = {waves[0].z, waves[0].gap, 1, 0};
        else if (warning == Surge)
            band = {top, gap, 2, sat(tell / 143.f)};
        for (int k = 0; k < 3; ++k) {
            scene.tracks[2 + k] = {};
            if (k < int(strikes.size())) {
                auto &s = strikes[k];
                scene.tracks[2 + k] = {s.p.x, s.p.z, s.radius, float(s.age) / hz};
            }
            V b = seal(k);
            scene.tracks[5 + k] = {b.x, b.z, (seals & (1 << k)) ? capture : 0, 0};
            scene.lights[k] = {b.x, 1, b.z, (seals & (1 << k)) ? 1.f : 0};
        }
        scene.tracks[8] = {boat.x, boat.z, roll > 0 ? 1.f : 0.f, float(kick) / 36};
        m.draw("vaultWater", S({14, 1, 7}));
        // The flooded arcade is outside the marked field. Canted pillars frame the bow.
        for (int j = 0; j < 26; j++) {
            float a = j * 2.39996f;
            V p = dir(a) * (55 + 12 * sq(cos(j * 2.12f)));
            if (p.z < 0)
                continue;
            m.draw("dawnReef", S({9, 17 + 8 * cos(2.1f * j), 9}) * Y(a) * T(p));
        }
        for (float sign : {-1.f, 1.f}) {
            for (int j = 0; j < 4; ++j) {
                V post{sign * (16.25f + j * 1.9f), 0, -6.f + 8.6f * j};
                m.draw("dawnBeacon", S(j == 1 ? .86f : .59f) * Y(sign * .4f) * T(post));
                m.draw("dawnStandard", S(.55f) * Y(sign * .55f) * T(post + V{-sign * 1.6f, 4.2f, 0}));
                m.draw("fxmist", S(2.14f) * T(post + V{0, 6.42f, 0}), rgb(0x44caff), .34f);
            }
            dawn::garden(m, {sign * 21, 4.5f, 32}, 1.23f, int(sign + 2));
            m.draw("dawnSpire", S(.88f) * T({sign * 13, 0, 18}));
            for (int j = 0; j < 3; ++j) {
                m.draw("dawnArcade", S(.79f) * T({sign * (4.4f + 8.85f * j), -.85f, 24.f}));
                m.draw("dawnFalls", S({2.66f, 6.7f, 8.4f}) * Y(pi) * T({sign * (5.6f + j * 3.2f), 6, 24.7f}));
            }
        }
        V center = heart(), hue = rgb(state == Won ? 0xffd46c
                                      : seals      ? 0x42efff
                                      : phase == 0 ? 0xff633b
                                      : phase == 1 ? 0xff3488
                                                   : 0xff240f);
        scene.lights[4] = {center.x, center.y, center.z, 2.f};
        m.draw("astralBase", S(.88f) * T(origin));
        float rot = t * (.28f + .11f * phase);
        float lean = state == Ready ? -.17f : .26f;
        for (int j = 0; j < 3; j++) {
            Mat axis = Z((j % 2 ? -1.f : 1.f) * rot * (1 + j * .48f)) * Y(.18f * cos(t * .84f + j * 1.8f)) *
                       X(lean) * T(center);
            m.draw("skyWheel" + to_string(j), axis, hue);
        }
        for (int i = 0; i < 12; ++i) {
            float a = rot + i * tau / 12;
            V p = point({cos(a) * 4.28f, sin(a) * 4.28f, 0}, X(lean) * T(center));
            m.draw("starPoint", S(i % 3 ? .19f : .33f) * Z(a) * T(p), hue);
        }
        V orb = center + V{0, .06f, -.6f};
        m.draw("heartStar", S(1.03f + .09f * sin(t * 3)) * Y(t * 1.55f) * Z(.2f) * T(orb));
        m.draw("fxmist", S(2.35f + flash * .059f) * T(orb), hue, .43f + flash * .02f);
        m.draw("fxring", S(4.66f) * T(origin + V{0, .046f, 0}), hue, .62f);
        if (state == Won && victory < 2.4f) {
            // Expand a gold wave and let the fragments fall back into the sea.
            float f = 1 - sq(1 - victory / 2.4f);
            m.draw("fxring", S(3 + 19 * f) * T(origin + V{0, .09f, 0}), hue, 1 - f);
            for (int j = 0; j < 92; ++j) {
                float age = victory - .14f * (j % 4);
                if (age <= 0)
                    continue;
                V p = center + dir(j * 2.39996f) * (age * (4.f + 4.f * sq(cos(j * 2.27f))));
                p.y += age * (4.5f + 4.f * sin(j * 1.83f) - 5.7f * age);
                if (p.y <= 0)
                    continue;
                V glow = j % 4 ? hue : rgb(0x87ffed);
                m.draw("starPoint", S(.19f * (1 - f)) * Z(age * 4 + j) * T(p), glow);
                m.draw("fxmist", S(.56f) * T(p), glow, .7f * (1 - f));
            }
        }
        if (seals) {
            m.draw("fxball", S(4.13f) * T(center), hue, .23f + .12f * breakTime / 116);
            for (int j = 0; j < sealCount(); ++j)
                if (seals & (1 << j)) {
                    V p = seal(j) + V{0, 1.32f + .22f * sin(3.56f * t + j), 0};
                    m.draw("lockSigil" + to_string(j), S(.74f) * Y(.63f * sin(t)) * X(.64f) * T(p), hue);
                    m.draw("fxmist", S(1.98f) * T(p), hue, .44f);
                    m.draw("fxring", S(capture) * T(seal(j) + V{0, .06f, 0}), hue, .96f);
                    for (int k = 0; k < 13; ++k) {
                        float f = fmodf(k / 13.f + t * .37f, 1.f);
                        m.draw("starPoint",
                               S(.11f * sin(f * pi)) *
                                   T(seal(j) + dir(k * 1.56f) * 1.42f + V{0, 2.8f * f, 0}),
                               hue);
                    }
                }
        }
        for (int j = 0; j < 52; j++) {
            float f = fmodf(.058f * t + j * .17f, 1.f);
            V p = origin + dir(j * 2.399f + t * .23f) * (5.65f + f * 2);
            p.y = f * 9;
            m.draw("starPoint", S(.083f * sin(pi * f)) * Z(j + t) * T(p), hue);
        }
        if (warning == Volley) {
            int n = 2 + phase + int(hard);
            for (int j = -n; j <= n; ++j) {
                auto v = dir(aim + j * (hard ? .211f : .259f));
                if (v.z >= -.12f)
                    continue;
                for (int k = 0; k < 17; ++k) {
                    V p = origin + v * (2.f + k * 1.1f) + V{0, .13f, 0};
                    if (abs(p.x) > edge || p.z < bottom)
                        continue;
                    orrery::line(m, p, p + v * .61f, .034f, rgb(0xff7131));
                }
            }
        }
        for (auto &v : bolts) {
            V p = v.p + V{0, .55f, 0};
            m.draw("starPoint", S(.43f) * Z(6 * t) * T(p), rgb(0xff6a23));
            m.draw("fxmist", S(1.17f) * T(p), rgb(0xff2710), .87f);
            m.draw("fxring", S(.66f) * T(v.p + V{0, .06f, 0}), rgb(0xff5621), .84f);
            orrery::line(m, p, p - v.v * .17f, .116f, rgb(0xff3c13));
        }
        for (auto &s : strikes)
            if (s.age >= 0 && s.age < 31) {
                V last = s.p;
                float amp = 1.f - s.age / 31.f;
                for (int k = 1; k <= 16; ++k) {
                    V p = s.p + V{.58f * sin(k * 4.1f + floor(s.age / 5.f)), .71f * k, .37f * cos(k * 4.8f)};
                    orrery::line(m, last, p, .15f * amp, rgb(0xff9c66));
                    last = p;
                }
                m.draw("fxmist", S(3.35f) * T(s.p + V{0, .93f, 0}), rgb(0xff5825), amp);
            }
        for (auto &wave : waves)
            for (int j = -39; j <= 39; j++) {
                float x = j * .29f;
                if (abs(x - wave.gap) < opening())
                    continue;
                V p{x, .48f + .29f * sin(7.26f * j + 9 * t), wave.z + .26f * cos(4.48f * j + t * 5)};
                m.draw("fxmist", S(.85f) * T(p), rgb(0xff5d2c), .68f);
                m.draw("fxball", S(.23f) * T(p), rgb(0xff8f4a), .8f);
            }
        for (auto &s : shots) {
            float f = s.age / 27.f;
            V p = mix(s.from, orb, f) + V{0, 2.37f * sin(f * pi), 0};
            V tint = rgb(s.burst ? 0x30ffef : 0xffde83);
            float r = s.burst ? .65f : .27f;
            m.draw("starPoint", S(r) * Z(t * 6) * T(p), tint);
            m.draw("fxmist", S(3.6f * r) * T(p), tint, .77f);
            for (int j = 1; j <= 10; ++j) {
                float a = max(0.f, f - j * .023f);
                V q = mix(s.from, orb, a) + V{0, 2.37f * sin(a * pi), 0};
                m.draw("fxball", S(r * (1 - j * .078f)) * T(q), tint, .75f);
            }
        }
        for (auto &p : flashes) {
            float f = p.age / 52.f;
            m.draw("fxring", S(.25f + f * 2.54f) * X(p.p.y > 2 ? 1.12f : 0.f) * T(p.p + V{0, .15f, 0}),
                   rgb(p.tint), 1 - f);
            for (int k = 0; k < 16; k++) {
                V pos =
                    p.p + dir(k * 2.39996f) * (f * 2.6f) + V{0, (1 + .5f * sin(k * 3.46f)) * sin(f * pi), 0};
                m.draw("fxball", S(.139f * (1 - f)) * T(pos), rgb(p.tint), 1 - f);
            }
        }
        boat.draw(m, scene);
        if (guard && state != Won) {
            for (int j = 0; j < 3; ++j) {
                float angle = t * 1.84f + j * tau / 3;
                auto p = boat.pos() + dir(angle) * 1.44f + V{0, .83f + .18f * sin(angle * 2), 0};
                m.draw("starPoint", S(.17f) * Z(angle) * T(p), rgb(0xffd273));
                m.draw("fxmist", S(.47f) * T(p), rgb(0xffcd67), .58f);
            }
        }
        if (roll || safe) {
            m.draw("fxball", S(1.95f) * T(boat.pos() + V{0, .32f, 0}), rgb(roll ? 0x53ffff : 0xffc984), .19f);
            m.draw("fxring", S(1.94f) * T(boat.pos() + V{0, .1f, 0}), rgb(roll ? 0x53ffff : 0xffc984), .77f);
        }
    }
};
} // namespace storm
