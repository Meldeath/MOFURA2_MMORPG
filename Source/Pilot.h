#pragma once
#include "Director.h"

namespace aerie {
// Elevation limits for the vessel and the chase camera. Only built on entering the helm.
struct Airspace {
    static constexpr int edge = 124;
    vector<float> heights;
    void build(const Valley &world) {
        if (!heights.empty())
            return;
        heights.resize(edge * edge, 21.f);
        auto slope = [&](V p, float reach, float top) {
            if (top <= 21)
                return;
            int r = int(ceil((reach + (top - 21) / .68f) * .5f)) + 1;
            int cx = int(p.x * .5f) + 55, cz = int(p.z * .5f) + 43;
            for (int j = max(0, cz - r); j <= min(edge - 1, cz + r); j++)
                for (int i = max(0, cx - r); i <= min(edge - 1, cx + r); i++) {
                    float d = sqrt(sq(2.f * (i - 55) - p.x) + sq(2.f * (j - 43) - p.z));
                    float &h = heights[i + j * edge];
                    h = max(h, top - max(0.f, d - reach) * .68f);
                }
        };
        for (auto &o : world.props) {
            float size = o.size.y;
            if (o.key == "tower1" || o.key == "tower0")
                slope(o.pos, 13.5f + 3.1f * size, o.pos.y + size * (o.key == "tower1" ? 37 : 23) + 3.8f);
            else if (o.key == "pine" || o.key == "oak")
                slope(o.pos, 14, o.pos.y + size * 8.9f + 3.6f);
            else if (o.key.starts_with("inn"))
                slope(o.pos, 16, o.pos.y + size * 10.35f + 3.7f);
            else if (o.key == "mill")
                slope(o.pos, 17, o.pos.y + 21);
            else if (o.key == "aeroTower")
                slope(o.pos, 15, o.pos.y + 23.2f);
            else if (o.key == "rock")
                slope(o.pos, 12 + max(o.size.x, o.size.z), o.pos.y + 1.33f * size + 3.4f);
            else if (o.key == "block")
                slope(o.pos, 12 + .5f * max(o.size.x, o.size.z), o.pos.y + size * .5f + 3.5f);
        }
        slope(lunar::center, 21, 26);
        slope({32, 0, 64}, 19, 30);
        for (auto &s : world.solids)
            slope(s.p, 13 + max(s.w, s.d), s.p.y + s.high + 3.4f);
    }
    float floor(V p) const {
        float x = clamp(p.x * .5f + 55, 0.f, edge - 1.01f), z = clamp(p.z * .5f + 43, 0.f, edge - 1.01f);
        int i = int(x), j = int(z), k = i + j * edge;
        return lerp(lerp(heights[k], heights[k + 1], x - i), lerp(heights[k + edge], heights[k + edge + 1], x - i),
                    z - j);
    }
};
constexpr int checkpoints = 6;
constexpr array<const char *, checkpoints + 1> ports{"동쪽 초소",   "폭포 물안개", "성문 너머",    "풍차 언덕",
                                                     "해오름 마을", "달물 강",     "별바람 비행항"};
struct Controls {
    float thrust = 0, yaw = 0, lift = 0;
    bool boost = false, guide = false;
};
struct TrialTimes {
    array<float, 2> best{};
    fs::path path;
    bool locked = false;
    void open(bool testing) {
        if (!path.empty())
            return;
        path = testing ? "Saved/Validation/PilotRecords.json" : "Saved/PilotRecords.json";
        if (testing)
            return;
        error_code ec;
        if (!fs::exists(path, ec))
            return;
        try {
            check(fs::file_size(path) < 2048, "Flight records size");
            auto j = json::parse(ifstream(path));
            check(j.at("version") == 1, "Records version");
            float a = j.at("manual").get<float>(), b = j.at("guided").get<float>();
            check(a >= 0 && b >= 0 && a < 86400 && b < 86400, "Records range");
            best = {a, b};
        } catch (...) {
            locked = true;
        }
    }
    bool record(float t, bool assisted) {
        if (locked || path.empty() || !(t > 0 && t < 86400))
            return false;
        int k = assisted ? 1 : 0;
        if (best[k] > 0 && t >= best[k])
            return false;
        auto next = best;
        next[k] = t;
        auto tmp = path;
        tmp += L".tmp";
        ofstream f(tmp);
        f << json{{"version", 1}, {"manual", next[0]}, {"guided", next[1]}}.dump(2);
        f.close();
        if (!f.good() ||
            !MoveFileExW(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
            locked = true;
            return false;
        }
        best = next;
        return true;
    }
};
struct Pilot {
    enum Stage { Moored, Rising, Roaming, Returning, Settling, Complete };
    Stage stage = Moored;
    Airspace air;
    TrialTimes records;
    Flight ship = at(0), approach{};
    bool active = false, frozen = false, assisted = false, steering = false, improved = false, bound = false;
    int passed = 0, view = 0, light = 0;
    float time = 0, phase = 0, run = 0, rotor = 0, velocity = 0, climb = 0, turn = 0, orbit = 0, range = 0,
          azimuth = 0;
    float lastHit = -5, recallTime = 0, rot = 0;
    array<V, checkpoints> gates{
        {{76, 26, 39}, {46, 32, 53}, {3, 36, 49}, {-39, 29, 28}, {-11, 27, -4}, {34, 25, -12}}};
    float cruiseHeight() const { return max(27.f, air.floor(dock) + .7f); }
    V goal() const { return passed < checkpoints ? gates[passed] : V{dock.x, cruiseHeight(), dock.z}; }
    float distance() const { return dist(ship.p, goal()); }
    float error() const { return remainder(heading(goal() - ship.p) - ship.yaw, tau); }
    bool done() const { return passed == checkpoints; }
    void start(const Valley &world, bool testing) {
        air.build(world);
        records.open(testing);
        for (auto &p : gates)
            p.y = max(p.y, air.floor(p) + 1.72f);
        reset();
        active = true;
    }
    void reset() {
        ship = at(0);
        frozen = assisted = steering = improved = bound = false;
        stage = Moored;
        passed = view = light = 0;
        time = phase = run = rotor = velocity = climb = turn = orbit = range = 0;
        azimuth = 0;
        lastHit = -5;
    }
    void castOff() {
        if (stage == Complete)
            reset();
        if (stage != Moored || frozen)
            return;
        phase = 0;
        stage = Rising;
    }
    void landNow() {
        if (stage != Roaming || frozen)
            return;
        stage = Returning;
        steering = false;
        approach = ship;
        recallTime = 1.88f + dist(ship.p, dock) / 16;
        phase = 0;
        orbit = 0;
        rot = dist(ship.p, dock) > 3 ? remainder(heading(dock - ship.p) - ship.yaw, tau) : 0;
        view = 0;
    }
    void step(float dt, Controls keys, bool write) {
        time += dt;
        phase += dt;
        if (stage == Roaming && !done())
            run += dt;
        if (stage == Moored || stage == Complete) {
            ship = at(fmodf(time, 3.f));
        } else if (stage == Rising) {
            float u = smooth(phase / 2.85f);
            ship.p.y = lerp(9.88f, cruiseHeight(), u) + .123f * sin(time * tau / 3);
            ship.pitch = -.072f * sin(pi * u);
            if (u >= 1) {
                stage = Roaming;
                phase = 0;
            }
        } else if (stage == Returning) {
            float u = smooth(phase / recallTime);
            V q = mix(approach.p, {dock.x, cruiseHeight(), dock.z}, u);
            ship.p = {q.x, max(q.y + sin(u * pi) * 5.8f, air.floor(q) + .25f), q.z};
            float course = approach.yaw + rot;
            ship.yaw = approach.yaw + rot * smooth(phase / .96f) +
                       remainder(-course, tau) * smooth((phase - recallTime + 1.1f) / 1.1f);
            ship.pitch = approach.pitch * (1 - u);
            ship.roll = approach.roll * (1 - u);
            velocity =
                dist(approach.p, dock) * 6 * sat(phase / recallTime) * (1 - sat(phase / recallTime)) / recallTime;
            if (u >= 1) {
                stage = Settling;
                phase = 0;
                ship.yaw = velocity = 0;
            }
        } else if (stage == Settling) {
            float u = smooth(phase / 3.23f);
            ship.p.y = lerp(cruiseHeight(), 9.88f, u) + .123f * sin(time * tau / 3);
            if (u >= 1) {
                stage = Complete;
                phase = 0;
            }
        } else {
            steering = keys.guide;
            if (steering && !done())
                assisted = true;
            float diff = error();
            float steer = steering ? clamp(diff * 2.55f, -1.75f, 1.75f) : keys.yaw * 1.38f;
            turn = lerp(turn, steer, 1 - exp(-dt * (steering ? 8.5f : 5.3f)));
            ship.yaw = remainder(ship.yaw + dt * turn, tau);
            float lift = steering ? clamp((goal().y - ship.p.y) * 2.56f, -9.f, 9.f) : keys.lift * 7.5f;
            climb = lerp(climb, lift, 1 - exp(-dt * 6));
            float desired = max(0.f, keys.thrust) * (keys.boost ? 19.75f : 12.f);
            float d = distance();
            if (steering) {
                desired *= smooth((1.6f - abs(diff)) / 1.29f);
                if (abs(goal().y - ship.p.y) > 4)
                    desired *= sat((d - 3) / 14);
                if (done())
                    desired *= smooth((d - 4) / 14);
            }
            velocity = lerp(velocity, desired, 1 - exp(-dt * (keys.thrust < 0 ? 6.f : steering ? 3.75f : 2.05f)));
            V q = ship.p + dir(ship.yaw) * (velocity * dt);
            float x = clamp(q.x, -57.f, 85.f), z = clamp(q.z, -27.f, 93.f);
            bound = x != q.x || z != q.z;
            if (bound)
                velocity *= exp(-dt * 8);
            q.x = x;
            q.z = z;
            q.y = clamp(q.y + climb * dt, air.floor(q), 90.f);
            ship.p = q;
            ship.pitch = lerp(ship.pitch, -climb * .015f - .026f * sin(time * 1.64f), 1 - exp(-dt * 2.88f));
            ship.roll = lerp(ship.roll, -turn * (.045f + .129f * sat(velocity / 14)), 1 - exp(-dt * 4.3f));
            if (!done() && sq(distance() / 6.f) + sq((q.y - goal().y) / 6.55f) < 1) {
                passed++;
                lastHit = time;
                if (done() && write)
                    improved = records.record(run, assisted);
            }
        }
        ship.speed = sat(velocity / 19.75f);
        rotor = remainder(rotor + dt * (5.4f + 18.76f * ship.speed + (stage == Rising ? 7 : 0)), tau);
        float desiredAz = ship.yaw;
        azimuth += remainder(desiredAz - azimuth, tau) * (1 - exp(-dt * 6.5f));
    }
    void advance(float dt, Controls keys, bool write = true) {
        if (frozen || dt <= 0)
            return;
        int steps = clamp(int(ceil(dt * 90)), 1, 12);
        for (int i = 0; i < steps; i++)
            step(dt / steps, keys, write);
    }

    float groundView() const {
        if (stage == Moored || stage == Complete)
            return 1;
        if (stage == Rising)
            return 1 - smooth(phase / 2.85f);
        if (stage == Settling)
            return smooth(phase / 3.23f);
        return 0;
    }
    cinema::Pose camera(float sun, const Weather &weather) const {
        cinema::Pose q;
        float low = groundView();
        V target;
        if (view == 1) {
            q.p = point({.06f, 2.69f, 5.18f}, ship.matrix());
            target = ship.p + dir(ship.yaw + clamp(orbit, -.95f, .95f)) * 28 + V{0, -4.25f, 0};
            q.lens = 78;
        } else {
            float bearing = azimuth + orbit + (view == 2 ? 1.38f : .35f) + low * .65f;
            V back = dir(bearing) * (-30 - range - 2 * ship.speed);
            q.p = ship.p + back + V{0, lerp(view == 2 ? 10.7f : 16.f, 3.25f, low), 0};
            q.p.y = max(q.p.y, lerp(air.floor(q.p) + 1.5f, max(0.f, field(q.p.x, q.p.z)) + 3.75f, low));
            target = ship.p + V{0, lerp(view == 2 ? 4.07f : 4.36f, 4.28f, low), 0};
            if (view == 0)
                target += dir(azimuth + orbit) * (4.75f * (1 - low));
            q.lens = view == 0 ? lerp(60.f + 6.f * ship.speed, 49.f, low) : 53;
        }
        V axis = (target - q.p).unit();
        q.yaw = heading(axis);
        q.tilt = asinf(axis.y);
        q.sun = sun;
        q.sky = weather.level;
        q.snow = weather.winter;
        return q;
    }
    void gate(Meshes &m, V p, float spin, float fade, bool home) const {
        float yaw = heading(p - ship.p);
        auto frame = X(pi * .5f) * Y(yaw) * T(p + V{0, 4.18f, 0});
        V ice = rgb(0x69faff), amber = rgb(0xffb831), lit = home ? ice : amber;
        float radius = 10.37f + sin(time * 2.81f) * .11f;
        for (float x : {1.f, 1.078f}) {
            m.draw("fxring", S(radius * x) * frame, lit, (x == 1 ? .33f : .13f) * fade);
        }
        for (int i = 0; i < 64; i++) {
            float a = tau * i / 64 + spin;
            V ring = dir(a) * radius;
            if (i % 4 == 0) {
                m.draw("fxbar",
                       S({i % 16 == 0 ? .94f : .48f, .14f, i % 16 == 0 ? .94f : .48f}) * Y(pi / 4 + a) * T(ring) *
                           frame,
                       i % 16 == 0 ? ice : lit, .92f * fade);
                m.draw("fxmist", S(i % 16 == 0 ? 3.9f : 2.45f) * T(ring) * frame, lit, .56f * fade);
            } else {
                m.draw("fxbar", S({.065f, .076f, .46f}) * Y(a) * T(ring) * frame, lit, .93f * fade);
            }
        }
        for (int i = 0; i < 34; i++) {
            float a = i * 2.3999f - spin * .61f;
            float b = fmodf(time * .42f + i * .153f, 1.f);
            V spark = dir(a) * (radius + 1.6f * b) + V{0, b * 4, 0};
            m.draw("fxball", S(.084f) * T(spark) * frame, ice, (1 - b) * fade);
        }
    }
    void draw(Meshes &m) const {
        if (stage == Rising || stage == Roaming)
            gate(m, goal(), time * .39f, (done() ? .67f : 1.f) * (1 - groundView()), done());
        float t = time - lastHit;
        if (passed && t < 1.92f) {
            V p = gates[passed - 1] + V{0, 4.18f, 0};
            for (int i = 0; i < 133; i++) {
                float a = i * 2.39996f;
                V v = dir(a) * (6.f + 10 * sin(i * 26.53f));
                v.y = 12.66f * cos(i * 2.1f);
                V q = p + v * (.36f + t * .67f) - V{0, 2 * t * t, 0};
                float f = sat(1 - t / 1.92f);
                V col = rgb(i % 2 ? 0xffcb58 : 0x48f6ff);
                m.draw("fxball", S(.15f * f) * T(q), col, .89f * f);
                if (i % 4 == 0)
                    m.draw("fxmist", S(f * 1.58f) * T(q), col, .56f * f);
            }
        }
        if (ship.speed > .25f) {
            auto model = ship.matrix();
            for (float side : {-1, 1})
                for (int i = 0; i < 26; i++) {
                    float life = fmodf(time * 1.5f + i / 26.f, 1.f);
                    V q = point({side * 3.36f + .32f * sin(life * 16), .62f + .32f * cos(life * 16),
                                 -4.8f - life * (3 + 7 * ship.speed)},
                                model);
                    m.draw("fxmist", S(.63f + life) * T(q), rgb(0x7ffaff), .099f * (1 - life) * ship.speed);
                }
        }
    }
    // A repeatable input run for the gameplay clip and simulation tests.
    void example(float dt) {
        if (stage == Moored && time >= 1.2f)
            castOff();
        if (stage == Roaming && done() && distance() < 13)
            landNow();
        view = stage == Roaming && passed == 2 ? 1 : 0;
        advance(dt, {1, 0, 0, false, true}, false);
    }
};
} // namespace aerie
