#pragma once
#include "Director.h"
#include "Grotto.h"
#include "Dawn.h"
#include "Canopy.h"
#include <deque>

namespace water {
constexpr int flowers = 6;
constexpr float start = -16, finish = 53.3f;
inline bool nearLanding(V p) {
    return p.z >= -17 && p.z <= 44 && abs(p.x - river(p.z)) < 10.5f;
}
inline float arch(float z) {
    return smooth((11 - abs(z - 32)) / 6);
}
inline float channel(float z) {
    float x = lerp(river(z), 29.f, arch(z));
    return lerp(x, 31.7f, smooth((z - 43) / 11));
}
inline float margin(float z) {
    return lerp(3.49f, .47f, arch(z)) - 1.19f * smooth((z - 39) / 5);
}
inline float slope(float z) {
    return (channel(z + .1f) - channel(z - .1f)) * 5;
}
inline V bloom(int k) {
    constexpr float marks[flowers] = {-6, 5, 16, 24, 41, 52};
    constexpr float dx[flowers] = {-1.79f, 1.94f, -2.09f, 1.23f, -1.59f, .47f};
    float z = marks[k];
    return {channel(z) + dx[k], 0, z};
}
struct Sample {
    float time = 0, z = start, x = 0, yaw = atan(slope(start)), speed = 0, bank = 0, wheel = 0, hit = -6;
    int caught = 0;
    bool cavern = false;
    orrery::Chart chart;
    dawn::Sea sea;
    palace::Walk walk;
    canopy::Trail trail;
    V pos() const {
        if (sea.active)
            return {x, 0, z};
        return {(cavern ? vault::center(z) : channel(z)) + x, 0, z};
    }
    bool done() const {
        if (trail.active) return trail.done();
        return walk.active ? walk.done() : caught == (sea.active ? 3 : cavern ? 4 : flowers);
    }
    float power() const { return sat(abs(speed) / 4); }
};
template <class Emit> void effects(const Sample &a, const Sample &b, Emit emit) {
    if (b.trail.active) {
        canopy::cues(a.trail, b.trail, a.time, b.time, emit);
        return;
    }
    if (b.walk.active) {
        palace::cues(a.walk, b.walk, a.time, b.time, emit);
        return;
    }
    if (b.chart.active) {
        orrery::effects(a.chart, b.chart, emit);
        return;
    }
    if (b.sea.active)
        dawn::cues(a, b, emit);
    if (b.cavern && b.caught > a.caught && !b.done())
        emit("sluice", .59f, .97f + .034f * b.caught);
    if (!b.sea.active && b.caught > a.caught)
        emit(b.done() ? "resonance" : "align", .48f, 1.f + .024f * b.caught);
    if (abs(b.speed) > .22f && floor(a.wheel * 4 / pi) != floor(b.wheel * 4 / pi))
        emit("paddle", .085f + .138f * b.power(), .78f + .28f * b.power() + .08f * cos(7 * b.time));
}
struct Skiff : Sample {
    bool active = false, frozen = false, guide = false, autoVisit = false;
    int view = 0, light = 0;
    float turn = 0, zoom = 0;
    deque<Sample> wash;
    void trace() {
        while (!wash.empty() && time - wash.front().time > 2.3f)
            wash.pop_front();
        if (wash.empty() || time - wash.back().time >= .043f)
            wash.push_back(*this);
    }
    void reset(bool under = false) {
        *this = Skiff{};
        active = true;
        cavern = under;
        if (cavern) {
            z = vault::entry;
            yaw = 0;
        }
    }
    void takeWing() {
        reset();
        trail.active = true;
    }
    void landPalace() {
        reset();
        walk.active = true;
    }
    void explore(float dt, palace::Input in) {
        if (frozen || dt <= 0)
            return;
        guide = in.guide;
        if (trail.active)
            trail.update(time, dt, in);
        else
            walk.update(time, dt, in);
        time += dt;
    }
    void depart() {
        reset();
        sea.active = true;
        x = dawn::origin.x;
        z = dawn::origin.z;
        yaw = heading(dawn::towers[0] - dawn::origin);
    }
    void openChart() {
        if (!cavern || !done() || z < 112) {
            reset(true);
            caught = 4;
            hit = -5;
            z = vault::endZ;
        }
        frozen = guide = false;
        turn = speed = bank = 0;
        view = 0;
        chart.active = true;
    }
    void turnChart(float dt, orrery::Input in) {
        if (frozen)
            return;
        time += dt;
        guide = in.autoAlign;
        chart.update(dt, in);
        trace();
    }
    // Advance along the channel tangent. The cross-current rudder also works at rest.
    void advance(float dt, float throttle, float helm, bool boost, bool assist) {
        if (frozen)
            return;
        guide = assist;
        int steps = max(1, int(ceil(dt * 120)));
        float h = dt / steps;
        for (int j = 0; j < steps; j++) {
            time += h;
            float desired = throttle * (throttle < 0 ? 2.6f : boost ? 6.3f : 3.83f);
            float rudder = helm;
            if (assist) {
                V goal = done() ? V{channel(finish), 0, finish} : bloom(caught);
                float dz = goal.z - z;
                float dx = goal.x - channel(goal.z) - x;
                rudder = clamp(dx * .97f, -1.f, 1.f);
                desired = clamp(1.76f * dz, -2.36f, boost ? 4.92f : 2.54f);
                if (abs(dx) > 1.2f && abs(dz) < 2.4f)
                    desired *= .24f;
            }
            float prevX = pos().x, prevZ = z;
            speed = lerp(speed, desired, 1 - exp(-(abs(desired) < abs(speed) ? 3.25f : 2.15f) * h));
            turn = lerp(turn, rudder, 1 - exp(-4.6f * h));
            float gradient = slope(z), tight = arch(z);
            z = clamp(z + h * speed / sqrt(1 + sq(gradient)), start, finish);
            if ((z == start && speed < 0) || (z == finish && speed > 0))
                speed = 0;
            x = clamp(x + turn * h * (2.73f - 2.09f * tight), -margin(z), margin(z));
            float angle =
                atan(gradient) + clamp((pos().x - prevX - gradient * (z - prevZ)) / h * .223f, -.59f, .59f);
            yaw = lerp(yaw, angle * (1 - .91f * tight), 1 - exp(-5.5f * h));
            bank = lerp(bank, -.105f * turn * (1 - .8f * tight), 1 - exp(-3.9f * h));
            wheel = remainder(wheel + h * speed * 2.66f, tau);
            if (!done() && dist(pos(), bloom(caught)) < 1.54f) {
                ++caught;
                hit = time;
            }
        }
        trace();
    }
    void example(float dt) {
        if (walk.active || trail.active) {
            palace::Input in;
            in.guide = time > (trail.active ? 1.61f : .91f);
            explore(dt, in);
            return;
        }
        if (sea.active) {
            dawn::advance(*this, dt, 0, 0, false, time > .83f, false);
            view = time >= 8.13f && time < 11.87f ? 1 : time >= 16.23f && time < 19.34f ? 2 : 0;
            return;
        }
        if (chart.active) {
            turnChart(dt, {-1, 0, false, chart.age >= 2.05f});
            return;
        }
        if (cavern) {
            vault::advance(*this, dt, 0, 0, false, time > .62f, false);
            view = time > 1.86f && time < 6.85f ? 1 : time > 11.44f && time < 16.55f ? 2 : 0;
            return;
        }
        advance(dt, 0, 0, false, time > 1.15f);
        view = time < 4.5f ? 2 : time > 14 && time < 18 ? 1 : 0;
    }
    Mat frame() const {
        return Z(bank + .021f * sin(time * 2.28f)) * X(.019f * cos(1.93f * time) - .034f * power()) * Y(yaw) *
               T(pos() + V{0, .027f * sin(3.1f * time), 0});
    }
    cinema::Pose camera(const Weather &weather) const {
        if (trail.active)
            return trail.camera(time);
        if (walk.active)
            return walk.camera(time);
        if (sea.active)
            return dawn::camera(*this);
        if (chart.active)
            return orrery::camera(chart, view);
        if (cavern)
            return vault::camera(*this);
        float phase = done() ? smooth((time - hit) / 5) * smooth((z - 47) / 4) : 0;
        float aim = atan((channel(z + 5) - channel(z)) * .2f);
        V eye, look;
        float lens = 55 + power() * 4;
        if (view == 1) {
            eye = point({0, 1.37f, -.41f}, frame());
            look = pos() + dir(lerp(yaw, aim, .38f)) * 9 + V{0, 1.25f + phase * 5, 0};
            lens = 72;
        } else {
            // Both ends of the camera boom fit under the central arch even in reverse.
            float rear = smooth((z - 22) / 5) * (1 - smooth((z - 41) / 4));
            float back = lerp(view == 2 ? 3.28f : 5.76f, 4.64f, rear) + zoom * (1 - rear);
            float ez = z - back;
            float across = lerp(view == 2 ? 3.49f : 0.f, 0.f, rear);
            float ex = channel(ez) + clamp(x * .8f + across, -3.93f, 3.93f);
            ex = lerp(ex, 29.f + x * .47f, arch(ez));
            eye = {ex, lerp(view == 2 ? 1.47f : 2.59f + .247f * zoom, 1.42f, rear), ez};
            look = pos() + dir(aim) * (view == 2 ? .51f : 1.18f) + V{0, .69f + rear * .1f, 0};
            lens += rear * 7;
            if (phase > 0 && view == 0) {
                eye = mix(eye, pos() + V{4.19f, 1.41f, -4.13f}, phase);
                look = mix(look, pos() + V{0, 1.57f, .43f}, phase);
                lens += phase * 6;
            }
        }
        V axis = (look - eye).unit();
        // Drift from clear afternoon to blue hour as the route reaches the falls.
        float dusk = .46f + .91f * smooth((z + 7) / 39) + .52f * smooth((z - 31) / 22);
        float sun = array<float, 5>{dusk, 1.67f, pi, -1.39f, .46f}[light];
        return {eye, heading(axis), asinf(axis.y), lens, sun, weather.level, weather.winter};
    }
    void draw(Meshes &m, Scene &scene) const;
};

inline void Skiff::draw(Meshes &m, Scene &scene) const {
    Mat boat = frame();
    auto lamp = [&](V p, float r) {
        m.draw("fxmist", S(r) * T(p), rgb(0xff8927), .224f + .24f * (1 - scene.sun.w));
    };
    m.draw("firefly", boat);
    lamp(point({0, .84f, 1.768f}, boat), .55f);
    V lightPos = point({0, .92f, .44f}, boat);
    scene.lights[7] = {lightPos.x, lightPos.y, lightPos.z, 1.64f - 1.23f * scene.sun.w};
    for (float side : {-1.f, 1.f}) {
        m.draw("waterwheelSkiff", X(wheel) * T({side * .841f, .238f, -.71f}) * boat);
        lamp(point({side * .429f, .765f, -1.305f}, boat), .55f);
        for (auto &past : wash) {
            float t = time - past.time, f = t / 2.3f;
            if (past.power() < .04f)
                continue;
            V p = past.pos() + dir(past.yaw + pi * .5f) * (side * (.74f + t * (.63f + .26f * past.power())));
            p += dir(past.yaw) * (-.58f - copysign(.26f * t, past.speed));
            p.y = .014f;
            m.draw("fxWash", S({.42f + f * .51f, 1, .49f + f * .58f}) * Y(past.yaw) * T(p), rgb(0xb3fcff),
                   .49f * past.power() * sq(1 - f));
        }
        for (int j = 0; j < 56; j++) {
            float a = j * 2.39996f, u = fmodf(time * (1.86f + .46f * sin(a)) + j * .1368f, 1);
            float x = (j % 3 ? .879f : .45f) + u * (.51f + .33f * sin(a));
            V p = point({side * x, .034f, j % 3 ? -.64f : 1.21f}, boat);
            p += dir(yaw) * (-u * speed * .48f);
            p.y += power() * u * (1 - u) * (1.26f + .782f * cos(a));
            float r = power() * (1 - u) * (.037f + .012f * cos(12 * a));
            if (r > .002f)
                m.draw("fxball", S({r, r * 1.25f, r}) * T(p), rgb(0xace8fa), .59f);
        }
    }
    if (!cavern && !sea.active) {
        for (int k = caught; k < flowers; k++) {
            V p = bloom(k);
            p.y = .063f + .038f * sin(k + 2.3f * time);
            float scale = k == caught ? 1.11f : .68f;
            m.draw("starLotus", S(scale) * Y(time * .91f + k) * T(p));
            if (k != caught)
                continue;
            V core = p + V{0, .83f, 0};
            scene.lights[6] = {core.x, core.y, core.z, 2.44f};
            m.draw("fxmist", S(.927f) * T(core), rgb(0x44ffdd), .283f);
            for (int i = 0; i < 3; i++) {
                float u = fmodf(.46f * time + i / 3.f, 1);
                m.draw("fxring", S(.61f + u * .94f) * T({p.x, .023f, p.z}), rgb(0xffdb80), .42f * (1 - u));
            }
            for (int i = 0; i < 19; i++) {
                float u = fmodf(.51f * time + i * .2131f, 1);
                V q = p + dir(time * 2.17f + i * 2.39f) * (.59f - .46f * u);
                q.y += 1.87f * u;
                m.draw("fxball", S(.034f * sin(pi * u)) * T(q), rgb(0xffcf5c), .84f);
            }
        }
        float age = time - hit;
        if (caught && age < 2.1f) {
            V p = bloom(caught - 1);
            m.draw("fxring", S(1 + age * 1.68f) * T(p + V{0, .018f, 0}), rgb(0x7bfcef), .55f * sat(1 - age * .7f));
            for (int j = 0; j < 84; j++) {
                float a = j * 2.39996f, t = sat(age * (.51f + .3f * sq(sin(a))));
                V q = p + dir(a + t) * ((.37f + 1.84f * t) * (1 + .34f * sin(a * 3)));
                q.y = .22f + t * (1 - t) * (5.84f + 4.86f * sin(a * 5)) + .54f * t;
                m.draw("fxball", S(.072f * (1 - t)) * T(q), rgb(j % 2 ? 0x46ffeb : 0xffbc3d), 1 - t);
            }
        }
        // Six collected flames rise in front of the falls.
        if (done()) {
            for (int j = 0; j < flowers; j++) {
                float t = max(0.f, age - .25f * j), r = smooth(t * 1.62f);
                if (r <= 0)
                    continue;
                float a = j * 2.39996f;
                V p = {27.8f + j * 1.51f + .32f * sin(.89f * t + a),
                       .49f + (.78f + .205f * sin(a)) * t + .154f * sin(2 * t + a),
                       55.45f + .79f * cos(a + .42f * t)};
                if (p.y > 32)
                    continue;
                m.draw("wishlight", S(.69f * r) * Z(.092f * sin(a + 1.36f * t)) * Y(.47f * t + a) * T(p));
                lamp(p, 1.29f * r);
                for (int k = 0; k < 7; k++) {
                    float f = fmodf(.87f * t + .163f * k, 1);
                    V ember = p + dir(2.41f * k + a + f) * (.066f + .17f * f);
                    ember.y -= .24f + .78f * f;
                    if (ember.y > .04f)
                        m.draw("fxball", S(.027f * r * (1 - f)) * T(ember), rgb(0xffaf42), .86f);
                }
            }
        }
    }
    for (auto key : {"starLotus", "waterwheelSkiff", "firefly", "wishlight"}) {
        auto &b = m.batches.at(key);
        b.scenery = unsigned(b.items.size());
    }
}

struct RiverTape {
    struct Frame {
        Sample state;
        cinema::Pose camera;
        int view;
    };
    deque<Frame> frames;
    Frame last{};
    double next = 0;
    bool replay = false;
    cinema::Pose lens{};
    void capture(const Skiff &a, const cinema::Pose &q, bool fixed = false) {
        if (a.frozen || replay)
            return;
        Frame now{a, q, a.view};
        if (fixed || frames.empty() || a.time < last.state.time || a.time - last.state.time > .5f) {
            if (!fixed)
                frames.clear();
            frames.push_back(now);
            next = a.time + 1. / 30;
        } else
            while (next <= a.time && a.time > last.state.time) {
                const auto &p = last.state;
                float u = sat(float(next - p.time) / (a.time - p.time));
                Frame b = u < .5f ? last : now;
                auto &s = b.state;
                s.time = float(next);
                s.z = lerp(p.z, a.z, u);
                s.x = lerp(p.x, a.x, u);
                s.speed = lerp(p.speed, a.speed, u);
                s.bank = lerp(p.bank, a.bank, u);
                s.yaw = a.sea.active ? remainderf(p.yaw + u * remainderf(a.yaw - p.yaw, tau), tau)
                                     : lerp(p.yaw, a.yaw, u);
                s.wheel = p.wheel + u * remainder(a.wheel - p.wheel, tau);
                if (a.sea.active) {
                    s.sea = a.sea;
                    if (s.time >= a.hit) {
                        s.hit = a.hit;
                        s.caught = a.caught;
                    } else
                        s.sea = p.sea;
                }
                if (s.time < a.hit) {
                    s.caught = p.caught;
                    s.hit = p.hit;
                }
                s.chart = orrery::Chart::sampled(p.chart, a.chart, u);
                if (a.trail.active) {
                    s.trail = canopy::Trail::sampled(p.trail, a.trail, u, s.time);
                    b.camera = s.trail.camera(s.time);
                } else if (a.walk.active) {
                    s.walk = palace::Walk::sampled(p.walk, a.walk, u, s.time);
                    b.camera = s.walk.camera(s.time);
                } else if (a.sea.active) {
                    // Recompute the camera boom after interpolating the hull, including at cuts.
                    Skiff interpolated;
                    interpolated.zoom = a.zoom;
                    static_cast<Sample &>(interpolated) = s;
                    interpolated.view = b.view;
                    b.camera = dawn::camera(interpolated);
                } else if (last.view == now.view && p.chart.active == a.chart.active &&
                           p.chart.age <= a.chart.age) {
                    b.camera.p = mix(last.camera.p, q.p, u);
                    b.camera.yaw = lerp(last.camera.yaw, q.yaw, u);
                    b.camera.tilt = lerp(last.camera.tilt, q.tilt, u);
                    b.camera.lens = lerp(last.camera.lens, q.lens, u);
                }
                frames.push_back(b);
                next += 1. / 30;
            }
        last = now;
        while (frames.size() > 1800)
            frames.pop_front();
    }
    void apply(int i, Skiff &a) {
        const auto &f = frames.at(i);
        static_cast<Sample &>(a) = f.state;
        a.view = f.view;
        lens = f.camera;
        a.trace();
    }
    bool save(const fs::path &path, bool replace = false) const {
        if (frames.empty())
            return false;
        auto tmp = path;
        tmp += L".tmp";
        ofstream out(tmp);
        if (!out)
            return false;
        bool gliding = frames.front().state.trail.active;
        bool landing = frames.front().state.walk.active;
        bool sea = frames.front().state.sea.active;
        bool chart = any_of(frames.begin(), frames.end(), [](const Frame &f) { return f.state.chart.visible(); });
        out << R"({"version":)"
            << (gliding ? 5
                : landing ? 4
                : sea   ? 3
                : chart ? 2
                        : 1)
            << R"(,"fps":30,"cavern":)" << (frames.front().state.cavern ? "true" : "false")
            << R"(,"frames":[)";
        bool first = true;
        for (auto &f : frames) {
            auto &s = f.state;
            if (!first)
                out << ",\n";
            first = false;
            json row = json::array(
                {s.time, s.z, s.x, s.yaw, s.speed, s.bank, s.wheel, s.hit, s.caught, f.view, f.camera});
            if (chart)
                row.push_back(s.chart.pack());
            if (sea)
                row.push_back(s.sea.lit);
            if (gliding)
                row.push_back(s.trail.pack());
            if (landing)
                row.push_back(s.walk.pack());
            out << row.dump();
        }
        out << "]}";
        out.close();
        return out.good() && MoveFileExW(tmp.c_str(), path.c_str(),
                                         MOVEFILE_WRITE_THROUGH | (replace ? MOVEFILE_REPLACE_EXISTING : 0));
    }
    void load(const fs::path &path, const Valley &world) {
        check(fs::file_size(path) < 2097152, "River recording too large");
        auto data = json::parse(ifstream(path));
        auto &all = data.at("frames");
        bool gliding = data.at("version") == 5;
        bool landing = data.at("version") == 4;
        bool sea = data.at("version") == 3;
        bool chart = data.at("version") == 2;
        check((data.at("version") == 1 || chart || sea || landing || gliding) && data.at("fps") == 30 &&
                  all.is_array() && !all.empty() && all.size() <= 1800,
              "Bad river recording");
        deque<Frame> parsed;
        for (auto &r : all) {
            check(r.is_array() && r.size() == (chart || sea || landing || gliding ? 12 : 11) &&
                      r[8].is_number_integer() && r[9].is_number_integer(),
                  "Invalid boat frame");
            auto value = [&](int k, float lo, float hi) {
                check(r[k].is_number(), "Boat sample type");
                float t = r[k].get<float>();
                check(t >= lo && t <= hi, "Boat sample range");
                return t;
            };
            Frame f;
            auto &s = f.state;
            s.time = value(0, parsed.empty() ? 0 : parsed.back().state.time, 1e7f);
            s.cavern = data.value("cavern", false);
            s.sea.active = sea;
            s.z = sea        ? value(1, -50, 50)
                  : s.cavern ? value(1, vault::entry, vault::endZ)
                             : value(1, start, finish);
            s.x = sea ? value(2, -50, 50) : value(2, -3.5f, 3.5f);
            s.yaw = sea ? value(3, -pi, pi) : value(3, -2, 2);
            s.speed = sea ? value(4, -4, 9) : value(4, -3, 7);
            s.bank = value(5, -.2f, .2f);
            s.wheel = value(6, -7, 7);
            s.hit = value(7, -6, s.time + .05f);
            s.caught = int(value(8, 0, sea ? 3 : s.cavern ? 4 : flowers));
            f.view = int(value(9, 0, 2));
            f.camera = r[10].get<cinema::Pose>();
            if (gliding) {
                s.trail = canopy::Trail::unpack(r[11], s.time);
                check(!s.cavern && f.view == 0 && s.caught == 0 && s.trail.safe(f.camera, s.time),
                      "Canopy camera");
                if (!parsed.empty()) {
                    auto &old = parsed.back().state;
                    check(s.trail.follows(old.trail, old.time, s.time), "Canopy continuity");
                }
                parsed.push_back(f);
                continue;
            }
            if (landing) {
                s.walk = palace::Walk::unpack(r[11], s.time);
                check(!s.cavern && f.view == 0 && s.caught == 0 && s.walk.safe(f.camera, s.time),
                      "Palace position");
                if (!parsed.empty()) {
                    const auto &old = parsed.back().state;
                    auto valid = [&](float a, float b) {
                        return a < 0 ? (b == -1 || b >= old.time - .002f) : a == b;
                    };
                    check(valid(old.walk.opened, s.walk.opened) && valid(old.walk.west, s.walk.west) &&
                              valid(old.walk.east, s.walk.east) && valid(old.walk.sun, s.walk.sun) &&
                              dist(s.walk.pos, old.walk.pos) <= 6.25f * (s.time - old.time) + .26f,
                          "Palace continuity");
                }
                parsed.push_back(f);
                continue;
            }
            if (sea) {
                check(!s.cavern && r[11].is_array() && r[11].size() == 3, "Dawn archipelago recording");
                for (int k = 0; k < 3; k++) {
                    check(r[11][k].is_number(), "Signal type");
                    auto &lamp = s.sea.lit[k];
                    lamp = r[11][k].get<float>();
                    check(lamp == -1 || (lamp >= 0 && lamp <= s.time + .001f), "Signal time");
                    if (!parsed.empty()) {
                        auto old = parsed.back().state.sea.lit[k];
                        check(old < 0 ? (lamp < 0 || lamp >= parsed.back().state.time - .001f) : lamp == old,
                              "Signal order");
                    }
                }
                check(
                    s.sea.count() == s.caught &&
                        (s.caught ? *max_element(s.sea.lit.begin(), s.sea.lit.end()) == s.hit : s.hit == -6),
                    "Invalid signal count");
                check(s.pos().length() <= dawn::radius + .02f && dawn::clear(s.pos(), dawn::shoal - .03f) &&
                          dawn::safe(f.camera) &&
                          (dawn::panorama(f.view, dawn::finale(s)) || dist(f.camera.p, s.pos()) < 8.2f),
                      "Dawn camera or hull out of bounds");
                parsed.push_back(f);
                continue;
            }
            if (chart)
                s.chart = orrery::Chart::unpack(r[11]);
            check(!s.chart.visible() || (s.cavern && s.done() && (!s.chart.active || s.z >= 112)),
                  "Orrery outside cavern");
            check((s.chart.active ? orrery::safe(f.camera)
                   : s.cavern     ? vault::cameraClear(f.camera)
                                  : f.camera.valid(world)) &&
                      dist(f.camera.p, s.pos()) < 16 &&
                      abs(s.x) <= (s.cavern ? vault::limit(s.z) : margin(s.z)) + .05f,
                  "River replay outside course");
            parsed.push_back(f);
        }
        frames = move(parsed);
        replay = true;
    }
};
} // namespace water
