#pragma once
#include "Skiff.h"
#include "StormRecord.h"

namespace bay {
struct Input {
    V move{};
    bool boost = false, scan = false, hook = false, ward = false;
    int select = 0;
};

struct Voyage {
    enum State { Briefing, Sailing, Paused, Won, Lost } state = Briefing;
    enum Message { None, Echo, Empty, Found, Nearer, Attached, Torn, Hit, Saved, Protected, Search, Shield };
    static constexpr int hz = 120, scanWait = 360, wardWait = 840, fuelMax = 480;
    static constexpr float radius = 43, port = 5.3f, range = 19, link = 5.8f, swirl = 8.6f;
    static constexpr unsigned hue[3] = {0x72fff1, 0xffbb51, 0xff91ce};
    struct Cargo {
        V p, speed;
        bool seen = false;
        int rise = 0;
        float yaw = 0;
    };
    array<Cargo, 3> boxes{};
    water::Skiff boat;
    V velocity{}, sonar{}, pulse{};
    bool active = false, hard = false, record = false, gas = false;
    int ticks = 0, layout = 0, hull = 4, mask = 0, tow = -1, target = 0, impacts = 0;
    int cooldown = 0, ping = 0, ward = 0, wait = 0, safe = 0, fuel = fuelMax, regen = 0, flash = 0;
    int notice = 0, last = -1, arrival = 0;
    Message message = None;
    float clock = 0;
    double carry = 0;
    Input pending;
    bool done() const { return state == Won || state == Lost; }
    bool reinforced = false;
    int lives() const { return (hard ? 3 : 4) + int(reinforced); }
    int limit() const { return (hard ? 85 : 120) * hz; }
    int elapsed() const { return (ticks * 1000 + 60) / hz; }
    int count() const { return (mask & 1) + ((mask >> 1) & 1) + ((mask >> 2) & 1); }
    int hazards() const { return hard ? 4 : 3; }
    bool banked(int k) const { return (mask & (1 << k)) != 0; }
    float danger() const { return hard ? 3.3f : 2.92f; }
    float sweep() const { return range * (1 - ping / 156.f); }
    float headingTo(int k) const { return k * tau / 3 + layout * .41f; }
    V wreck(int k) const { return dir(headingTo(k)) * 51.f; }
    V vortex(int j) const {
        float time = ticks / float(hz);
        if (j == 3)
            return dir(-.28f * time + 1.1f) * 26.2f;
        float a = headingTo(j) +
                  (.36f + .12f * hard) * sin(time * (hard ? .76f : .53f) + j * 2.19f + layout * 1.72f);
        return dir(a) * (17.6f + 2.1f * cos(time * .52f + j * 3.74f));
    }
    int nearest(bool surfaced, float maxDistance = 999.f) const {
        int idx = -1;
        for (int k = 0; k < 3; ++k)
            if (!banked(k) && (!surfaced || boxes[k].seen)) {
                float d = dist(boat.pos(), boxes[k].p);
                if (d <= maxDistance) {
                    maxDistance = d;
                    idx = k;
                }
            }
        return idx;
    }
    float distanceToAim() const { return dist(boat.pos(), tow >= 0 ? V{} : boxes[target].p); }
    void open(bool difficult = false, int route = 0, bool upgrade = false) {
        *this = {};
        active = true;
        hard = difficult;
        reinforced = upgrade;
        layout = route % 15;
        hull = lives();
        boat.depart();
        boat.x = boat.z = boat.yaw = 0;
        for (int k = 0; k < 3; ++k) {
            float a = headingTo(k) + .116f * sin(layout * 3.6f + k * 4.72f);
            boxes[k].p = dir(a) * (33 + 2.4f * sin(layout * 2.4f + k * 3.67f));
        }
    }
    void start() {
        open(hard, layout, reinforced);
        state = Sailing;
    }
    void pause() {
        if (state == Sailing)
            state = Paused;
        else if (state == Paused)
            state = Sailing;
        pending = {};
    }
    void say(Message m, int duration = 151) {
        message = m;
        notice = duration;
    }
    void bank(storm::Record &book, int previous) {
        if (previous != mask)
            record = book.recover(mask, state == Won, hard, elapsed(), !impacts);
    }
    // Local current combines angular flow and a weak pull toward each vortex.
    V flow(V p) const {
        V result;
        for (int j = 0; j < hazards(); ++j) {
            V d = vortex(j) - p;
            float a = smooth(1 - d.length() / swirl);
            if (a > 0)
                result += (d.unit() * 4.7f + cross({0, 1, 0}, d.unit()) * (j % 2 ? 6.7f : -6.7f)) * a;
        }
        return result;
    }
    static V contain(V p, float r) { return p.length() > r ? p.unit() * r : p; }
    template <class Emit> void step(Input in, Emit &emit) {
        constexpr float dt = 1.f / hz;
        ++ticks;
        clock = boat.time = ticks * dt;
        for (auto t : {&cooldown, &wait, &ward, &safe, &flash, &notice, &arrival, &regen})
            if (*t > 0)
                --*t;
        V p = boat.pos();
        if (pending.select && tow < 0 && !banked(pending.select - 1))
            target = pending.select - 1;
        if (pending.scan && !cooldown) {
            sonar = p;
            ping = 156;
            cooldown = scanWait;
            say(Echo, 156);
            emit("bayPing", .58f, 1.f);
        }
        if (ping) {
            --ping;
            for (int k = 0; k < 3; ++k)
                if (!banked(k) && !boxes[k].seen && dist(sonar, boxes[k].p) <= sweep()) {
                    boxes[k].seen = true;
                    boxes[k].rise = 106;
                    if (tow < 0)
                        target = k;
                    say(Found);
                    emit("align", .55f, 1.f + k * .13f);
                }
            if (!ping && message == Echo)
                say(Empty, 110);
        }
        if (pending.hook && tow < 0) {
            int k = nearest(true, link);
            if (k >= 0) {
                target = tow = k;
                boxes[k].rise = 0;
                say(Attached);
                emit("bayHook", .67f, 1.f);
            } else
                say(nearest(false, link) < 0 ? Nearer : Search, 114);
        }
        if (pending.ward && !wait) {
            ward = 264;
            wait = wardWait;
            say(Shield, 96);
            emit("perfect", .47f, .82f);
        }
        pending = {};
        V wish = in.move.unit();
        gas = in.boost && wish.length() > .5f && fuel > 0 && (fuel >= 60 || gas);
        if (gas) {
            --fuel;
            regen = 88;
        } else if (!regen)
            fuel = min(fuelMax, fuel + 1);
        float speed = (tow >= 0 ? 6.4f : 8.7f) * (gas ? 1.61f : 1.f);
        bool immune = ward || safe;
        V tide = immune ? V{} : flow(p);
        velocity = mix(velocity, wish * speed + tide, .051f);
        // Tension is unilateral. A slack line does not push floating cargo away from the boat.
        if (tow >= 0) {
            auto &c = boxes[tow];
            V delta = p - c.p;
            float length = delta.length();
            V n = delta.unit();
            float pull = length <= 3.88f
                             ? 0
                             : clamp(54 * (length - 3.88f) + 8.6f * dot(velocity - c.speed, n), 0.f, 110.f);
            c.speed += ((immune ? V{} : flow(c.p)) - c.speed) * (dt * 1.71f) + n * (pull * dt);
            velocity += n * (-.153f * pull * dt);
            c.p = contain(c.p + c.speed * dt, radius);
            if (c.speed.length() > .4f)
                c.yaw += remainderf(heading(c.speed) - c.yaw, tau) * .058f;
        }
        p = contain(p + velocity * dt, radius);
        if (p.length() >= radius - .002f)
            velocity += p.unit() * (-max(0.f, dot(velocity, p.unit())));
        if (tow >= 0) {
            auto &c = boxes[tow];
            V d = c.p - p;
            if (d.length() > 5.95f)
                c.p = contain(p + d.unit() * 5.95f, radius);
            if (d.length() < 2.78f) {
                V away = d.length() > .001f ? d.unit() : dir(boat.yaw + pi);
                // A crate caught ahead of the bow slides to the nearer side instead of being pushed forever.
                V right = cross({0, 1, 0}, away);
                if (dot(velocity, away) > 1.f) {
                    float sign = dot(right, velocity) > 0 ? -1.f : 1.f;
                    away = (away + right * (sign * .07f)).unit();
                }
                c.p = contain(p + away * 2.78f, radius);
                c.speed += away * max(0.f, dot(velocity - c.speed, away));
            }
        }
        for (int k = 0; k < 3; ++k) {
            auto &box = boxes[k];
            if (!box.seen || banked(k) || tow == k || dist(p, box.p) >= 2.43f)
                continue;
            auto n = dir(boat.yaw);
            auto side = cross({0, 1, 0}, n);
            auto offset = box.p - p;
            float sign = dot(side, offset) < 0 ? -1.f : 1.f;
            // The bow wave parts loose floats. Keep the box in reach of the hook.
            V away = (offset + side * (sign * .37f)).unit();
            box.p = contain(p + away * 2.43f, radius);
        }
        if (!safe)
            for (int j = 0; j < hazards(); ++j) {
                V center = vortex(j);
                if (dist(p, center) > danger() && (tow < 0 || dist(boxes[tow].p, center) > danger()))
                    continue;
                if (ward) {
                    if (message != Protected) {
                        say(Protected, 112);
                        emit("facet", .35f, 1.42f);
                    }
                    continue;
                }
                ++impacts;
                --hull;
                flash = 38;
                safe = 215;
                say(tow >= 0 ? Torn : Hit, 168);
                if (tow >= 0) {
                    auto &c = boxes[tow];
                    c.speed = {};
                    V d = (c.p - center).unit();
                    c.p = center + (d.length() > .5f ? d : dir(headingTo(tow))) * (danger() + 2.2f);
                    tow = -1;
                }
                velocity = (p - center).unit() * 12.f;
                emit("impact", .59f, .8f);
                if (!hull)
                    state = Lost;
                break;
            }
        boat.x = p.x;
        boat.z = p.z;
        boat.speed = velocity.length();
        float turn = boat.speed > .21f ? remainderf(heading(velocity) - boat.yaw, tau) : 0;
        boat.yaw = remainderf(boat.yaw + clamp(turn * .084f, -.067f, .067f), tau);
        boat.bank = lerp(boat.bank, clamp(-turn * .26f, -.23f, .23f), .067f);
        boat.wheel = remainderf(boat.wheel + boat.speed * .015f, tau);
        boat.trace();
        if (tow >= 0 && p.length() <= port && state == Sailing) {
            last = tow;
            mask |= 1 << tow;
            arrival = 183;
            pulse = boxes[tow].p;
            tow = -1;
            if (mask == 7) {
                state = Won;
                emit("resonance", .76f, 1.08f);
            } else {
                target = nearest(false);
                emit("unfold", .65f, 1.1f);
            }
            say(Saved, 202);
        }
        for (auto &c : boxes)
            if (c.rise > 0)
                --c.rise;
        if (ticks >= limit() && state == Sailing)
            state = Lost;
        if (state == Lost)
            emit("rumble", .68f, .86f);
    }
    template <class Emit> void tick(float dt, Input input, Emit emit) {
        if (state == Briefing || state == Won) {
            clock += dt;
            boat.time = clock;
            return;
        }
        if (state != Sailing)
            return;
        pending.scan |= input.scan;
        pending.hook |= input.hook;
        pending.ward |= input.ward;
        if (input.select)
            pending.select = input.select;
        carry += double(dt) * hz;
        while (carry >= 1 && state == Sailing) {
            carry -= 1;
            step(input, emit);
        }
    }
    void render(Meshes &m, Scene &scene, float w, float h) const;
};
} // namespace bay
#include "MoonbayWorld.inl"
