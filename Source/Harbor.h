#pragma once
#include "Skiff.h"
#include "StormRecord.h"
namespace harbor {
inline constexpr const char *places[] = {"별비늘 낚시터", "달빛만의 보물", "노을 해협 호위전", "폭풍의 심장",
                                         "별등대 항구"};
inline constexpr const char *tasks[] = {"물고기 한 마리 잡기", "화물 한 개 회수", "수송선 호위 성공",
                                        "폭풍의 심장 격파"};
inline constexpr const char *relics[] = {"연꽃 등불", "달빛 등불", "노을 등불", "폭풍 등불"};
inline constexpr unsigned colors[] = {0x82ffca, 0x78deff, 0xff9a68, 0xd4aaff, 0xffdb8e};
struct Input {
    float throttle = 0, helm = 0;
    bool boost = false, shield = false;
};
struct Voyage {
    static constexpr int hz = 120, lap = 4, shieldWait = 504;
    static constexpr float coast = 84.f, radius = 105.f, post = 4.65f, dockRange = 6.3f;
    static constexpr V tower = {-14, 0, 15}, market = {14, 0, 15};
    enum Mode { Explore, Course, Result } mode = Explore;
    bool active = false, inRaid = false, chart = false, dirty = false, queued = false, newBest = false,
         raised = false;
    Log log;
    water::Skiff boat;
    V velocity{}, burstAt{};
    int earned = 0, target = 0, run = -1, gate = 0, age = 0, ticks = 0, perfect = 0, fouls = 0;
    int ward = 0, cooldown = 0, kick = 0, announce = 0, glow = 0, wake = 0;
    enum Event { None, Good, Bullseye, Vortex, Deflect, Coast, Need } event = None;
    float fuel = 100, clock = 0;
    double carry = 0;
    array<int, 3> safety{};
    static V axis(int k) {
        return k == 0 ? V{0, 0, 1} : k == 1 ? V{1, 0, 0} : k == 2 ? V{0, 0, -1} : V{-1, 0, 0};
    }
    static V side(int k) {
        V n = axis(k);
        return {n.z, 0, -n.x};
    }
    static V pier(int k) { return k == 4 ? V{} : axis(k) * coast; }
    static V outpost(int k) { return axis(k) * (coast + 12.6f); }
    static V rock(int k) { return dir(pi * .25f + k * pi * .5f) * 38.6f; }
    static float gap(V p) {
        float d = min(dist(p, tower) - 6.5f, dist(p, market) - 5.68f);
        for (int j = 0; j < 4; ++j)
            d = min(d, min(dist(p, outpost(j)) - 8.7f, dist(p, rock(j)) - 6.4f));
        return d;
    }
    int port() const {
        for (int i = 0; i <= 4; ++i)
            if (dist(boat.pos(), pier(i)) <= dockRange)
                return i;
        return -1;
    }
    int lights() const { return log.lights(); }
    bool ready(int i) const { return i >= 0 && i < 4 && (earned & (1 << i)); }
    int count() const { return run == lap ? 14 : 5; }
    int hazards() const { return mode != Course ? 0 : run == lap ? 3 : 2; }
    int elapsed() const { return min(86400000, int(min(ticks, 10000000) * 1000LL / hz) + fouls * 2000); }
    static int goalTime(int which) { return which == 4 ? 36500 : 9400 + which * 460; }
    static string timeText(int ms) {
        return format("{:02}:{:02}.{:02}", ms / 60000, ms / 1000 % 60, ms / 10 % 100);
    }
    V mark(int index) const {
        if (index < 0)
            return pier(run);
        if (index >= count())
            return {};
        if (run == lap) {
            if (index == 0 || index == 13)
                return {0, 0, 26};
            return dir((index - .5f) * tau / 12) * (index % 2 ? 55.f : 61.f);
        }
        static constexpr float along[] = {68, 54, 40, 26, 14};
        static constexpr float bend[] = {0, 1, 0, -1, 0};
        float offset = (4.6f + run * 1.5f) * (run % 2 ? -1.f : 1.f);
        return axis(run) * along[index] + side(run) * (bend[index] * offset);
    }
    V goal() const { return mode == Course ? mark(gate) : pier(target); }
    V facing(int k) const { return (mark(k + 1) - mark(k - 1)).unit(); }
    V edge(int k) const {
        V f = facing(k);
        return {f.z, 0, -f.x};
    }
    V eddy(int j) const {
        int k = run == lap ? 3 + j * 4 : 2 + j * 2;
        V p = mix(mark(k - 1), mark(k), .49f);
        return p + edge(k) * (3.72f * sin(ticks * .012f + .78f * run + 2.68f * j));
    }
    float bearing() const { return remainderf(heading(goal() - boat.pos()) - boat.yaw, tau); }
    void say(Event code, int n = 121) {
        event = code;
        announce = n;
    }
    void moor(int i, bool inward) {
        boat.depart();
        V p = pier(i);
        boat.x = p.x;
        boat.z = p.z;
        boat.yaw = i == 4 ? heading(pier(target)) : heading(axis(i)) + (inward ? pi : 0);
        boat.yaw = remainderf(boat.yaw, tau);
        boat.time = clock;
        boat.wash.clear();
        velocity = {};
        ward = cooldown = kick = glow = announce = wake = 0;
        queued = false;
        carry = 0;
        fuel = 100;
        safety = {};
    }
    void selectIsland(int which) {
        target = which;
        if (which != 4 && port() == 4 && boat.speed < .25f)
            boat.yaw = heading(pier(which) - boat.pos());
        map(false);
    }
    bool approachingHazard() const {
        for (int j = 0; j < hazards(); ++j) {
            V delta = eddy(j) - boat.pos();
            if (!safety[j] && !ward && delta.length() < 14.f &&
                dot(delta, dir(boat.yaw)) > .68f * delta.length())
                return true;
        }
        return false;
    }
    void headHome() {
        target = 0;
        while (target < 4 && log.best[target])
            ++target;
        if (target == 4)
            target = 0;
        mode = Explore;
        run = -1;
        gate = perfect = ticks = fouls = 0;
        age = 0;
        chart = false;
        inRaid = false;
        moor(4, false);
    }
    void reset() {
        mode = Course;
        chart = false;
        gate = perfect = ticks = age = fouls = 0;
        raised = newBest = false;
        target = 0;
        moor(run, true);
    }
    void again() {
        if (mode == Explore)
            return;
        if (mode == Result && run != lap) {
            log.cargo = run;
            dirty = true;
        }
        reset();
    }
    bool depart(int which) {
        if (mode != Explore || which < 0 || which > 4 || port() != which)
            return false;
        if (which != lap && !ready(which)) {
            say(Need);
            return false;
        }
        run = which;
        log.cargo = which == lap ? -1 : which;
        dirty = which != lap;
        reset();
        return true;
    }
    void open(const storm::Record &book) {
        *this = {};
        log = book.port;
        earned = book.earned();
        active = true;
        if (log.cargo >= 0) {
            run = log.cargo;
            reset();
        } else
            headHome();
    }
    void cancel() {
        if (log.cargo != -1) {
            log.cargo = -1;
            dirty = true;
        }
        headHome();
    }
    void resume(int k, const storm::Record &book) {
        earned = book.earned();
        inRaid = false;
        target = k;
        age = 0;
        moor(k, true);
    }
    void save(storm::Record &book) {
        if (!dirty)
            return;
        book.port = log;
        book.save();
        dirty = false;
    }
    void map(bool value) {
        chart = value;
        queued = false;
    }
    template <class Emit> void step(Input in, Emit &emit) {
        ++age;
        clock += 1.f / hz;
        if (mode == Result)
            return;
        for (int *counter :
             {&cooldown, &ward, &kick, &glow, &announce, &wake, &safety[0], &safety[1], &safety[2]})
            if (*counter > 0)
                --*counter;
        if (mode == Course) {
            // Reading the route at the starting line is free.
            if (!ticks && in.throttle == 0) {
                queued = false;
                boat.time = clock;
                boat.yaw = remainderf(boat.yaw + in.helm * 2.39f / hz, tau);
                return;
            }
            ++ticks;
        }
        if (queued && !cooldown) {
            cooldown = shieldWait;
            ward = 146;
            emit("convoyWard", .39f, 1.28f);
        }
        queued = false;
        bool boosting = in.boost && in.throttle > 0 && fuel > 0;
        if (boosting)
            fuel = max(0.f, fuel - 24.f / hz);
        else if (!in.boost || in.throttle <= 0)
            fuel = min(100.f, fuel + 12.f / hz);
        float steering = lerp(2.63f, 1.61f, sat(boat.speed / 18.f));
        boat.yaw = remainderf(boat.yaw + in.helm * steering / hz, tau);
        float rate = in.throttle < 0 ? 5.1f : boosting ? 17.7f : 10.3f;
        if (kick)
            rate *= .32f;
        V desired = dir(boat.yaw) * (rate * in.throttle);
        velocity = mix(velocity, desired, in.throttle == 0 ? .083f : .048f);
        V p = boat.pos() + velocity * (1.f / hz);
        auto block = [&](V center, float distance, bool inside = false) {
            V toward = p - center;
            float r = toward.length();
            if (inside ? r <= distance : r >= distance)
                return;
            V n = toward.unit();
            p = center + n * distance;
            if (inside)
                n = n * (-1.f);
            velocity += n * (-min(0.f, dot(n, velocity)));
            if (!announce)
                say(Coast);
        };
        block({}, radius, true);
        block(tower, 6.5f);
        block(market, 5.68f);
        for (int i = 0; i < 4; ++i) {
            block(outpost(i), 8.7f);
            block(rock(i), 6.4f);
        }
        boat.x = p.x;
        boat.z = p.z;
        boat.speed = velocity.length();
        boat.bank = lerp(boat.bank, -in.helm * .21f * sat(boat.speed / 8), .069f);
        boat.time = clock;
        boat.wheel = remainderf(boat.wheel + boat.speed * .012f, tau);
        boat.trace();
        if (boat.speed > 1 && !wake) {
            emit("harborFoam", .075f + .17f * sat(boat.speed / 18), boosting ? 1.22f : .97f);
            wake = boosting ? 73 : 92;
        }
        if (mode != Course)
            return;
        for (int i = 0; i < hazards(); ++i) {
            if (!safety[i] && dist(p, eddy(i)) < 3.35f) {
                safety[i] = 167;
                if (ward) {
                    say(Deflect);
                    emit("perfect", .48f, 1.37f);
                } else {
                    velocity = velocity * .45f;
                    kick = 71;
                    ++fouls;
                    say(Vortex, 159);
                    emit("lakeSplash", .57f, .68f);
                }
            }
        }
        if (gate < count()) {
            V delta = p - mark(gate);
            float offset = abs(dot(delta, edge(gate)));
            if (abs(dot(delta, facing(gate))) <= 1.2f && offset <= post) {
                bool center = offset <= 1.85f;
                burstAt = mark(gate++);
                if (center)
                    ++perfect;
                fuel = min(100.f, fuel + (center ? 31.f : 16.f));
                glow = 69;
                if (!kick)
                    say(center ? Bullseye : Good, 77);
                emit("harborGate", .41f, center ? 1.15f : .87f);
            }
        } else if (dist(p, {}) < dockRange) {
            raised = run != lap && !log.best[run];
            newBest = log.finish(run, max(1, elapsed()));
            mode = Result;
            dirty = true;
            age = 0;
            boat.speed = 0;
            boat.bank = 0;
            boat.wash.clear();
            emit(raised ? "resonance" : "accept", .65f, .96f);
        }
    }
    template <class Emit> void tick(float dt, Input in, Emit emit) {
        if (chart || inRaid)
            return;
        queued |= in.shield;
        carry += double(dt) * hz;
        while (carry >= 1) {
            carry -= 1;
            step(in, emit);
        }
    }
    void render(Meshes &m, Scene &scene, float w, float h) const;
};
} // namespace harbor
#include "HarborWorld.inl"
