#pragma once
#include "Pilot.h"
#include <deque>

namespace aerie {
// One minute at 30 Hz. Retain transforms and the camera, never framebuffer pixels.
struct FlightTape {
    static constexpr int fps = 30, limit = 60 * fps;
    struct Frame {
        float time = 0, phase = 0, lastHit = -5, rotor = 0;
        int stage = 0, passed = 0, view = 0;
        Flight ship{};
        cinema::Pose lens;
    };
    deque<Frame> frames;
    Frame last{};
    double next = 0;
    bool replay = false;
    cinema::Pose lens{};
    static Frame interpolate(const Frame &a, const Frame &b, float f) {
        auto angle = [&](float x, float y) { return x + remainder(y - x, tau) * f; };
        Frame out = f < .5f ? a : b;
        out.time = lerp(a.time, b.time, f);
        if (a.stage == b.stage)
            out.phase = lerp(a.phase, b.phase, f);
        out.rotor = angle(a.rotor, b.rotor);
        out.ship.p = mix(a.ship.p, b.ship.p, f);
        out.ship.yaw = angle(a.ship.yaw, b.ship.yaw);
        out.ship.roll = lerp(a.ship.roll, b.ship.roll, f);
        out.ship.pitch = lerp(a.ship.pitch, b.ship.pitch, f);
        out.ship.speed = lerp(a.ship.speed, b.ship.speed, f);
        if (a.view == b.view && (a.lens.p - b.lens.p).length() < 10) {
            out.lens.p = mix(a.lens.p, b.lens.p, f);
            out.lens.yaw = angle(a.lens.yaw, b.lens.yaw);
            out.lens.tilt = lerp(a.lens.tilt, b.lens.tilt, f);
            out.lens.lens = lerp(a.lens.lens, b.lens.lens, f);
            if (a.lens.snow == b.lens.snow)
                out.lens.sky = mix(a.lens.sky, b.lens.sky, f);
        }
        return out;
    }
    void capture(const Pilot &p, const cinema::Pose &q, bool fixed = false) {
        if (replay || p.frozen)
            return;
        Frame b{p.time, p.phase, p.lastHit, p.rotor, int(p.stage), p.passed, p.view, p.ship, q};
        if (fixed || frames.empty() || p.time < last.time || p.time - last.time > .5f) {
            if (!fixed)
                frames.clear();
            frames.push_back(b);
            next = p.time + 1.0 / fps;
        } else if (p.time > last.time) {
            while (next <= p.time) {
                frames.push_back(interpolate(last, b, sat(float(next - last.time) / (p.time - last.time))));
                next += 1.0 / fps;
            }
        }
        last = b;
        while (frames.size() > limit)
            frames.pop_front();
    }
    void apply(int i, Pilot &p) {
        const auto &f = frames.at(i);
        p.ship = f.ship;
        p.time = f.time;
        p.phase = f.phase;
        p.lastHit = f.lastHit;
        p.rotor = f.rotor;
        p.stage = Pilot::Stage(f.stage);
        p.passed = f.passed;
        p.view = f.view;
        lens = f.lens;
    }
    bool save(const fs::path &name, bool replace = false) const {
        if (frames.empty())
            return false;
        auto tmp = name;
        tmp += L".tmp";
        ofstream out(tmp);
        if (!out)
            return false;
        out << "{\"version\":1,\"fps\":30,\"frames\":[";
        bool first = true;
        for (auto &f : frames) {
            auto &q = f.lens;
            auto &s = f.ship;
            if (!first)
                out << ",\n";
            first = false;
            out << json::array({f.time, f.phase, f.lastHit, f.rotor, f.stage, f.passed, f.view, s.p.x, s.p.y,
                                s.p.z,  s.yaw,   s.pitch,   s.roll,  s.speed, q.p.x,    q.p.y,  q.p.z, q.yaw,
                                q.tilt, q.lens,  q.sun,     q.sky.x, q.sky.y, q.sky.z,  q.snow})
                       .dump();
        }
        out << "]}";
        out.close();
        return out.good() && MoveFileExW(tmp.c_str(), name.c_str(),
                                         MOVEFILE_WRITE_THROUGH | (replace ? MOVEFILE_REPLACE_EXISTING : 0));
    }
    void load(const fs::path &name) {
        check(fs::file_size(name) < 2097152, "Oversize flight");
        json data = json::parse(ifstream(name));
        const auto &rows = data.at("frames");
        check(data.at("version") == 1 && data.at("fps") == fps && rows.is_array() && !rows.empty() &&
                  rows.size() <= limit,
              "Invalid flight snapshot");
        deque<Frame> converted;
        for (const auto &r : rows) {
            check(r.is_array() && r.size() == 25 && r[24].is_boolean(), "Invalid frame");
            auto n = [&](int i, float lo, float hi) {
                check(r[i].is_number(), "Invalid flight number");
                float value = r[i].get<float>();
                check(value >= lo && value <= hi, "Flight value outside bounds");
                return value;
            };
            for (int i = 4; i <= 6; ++i)
                check(r[i].is_number_integer(), "Invalid flight state");
            Frame f;
            f.time = n(0, 0, 1e7f);
            f.phase = n(1, 0, 1e7f);
            f.lastHit = n(2, -5, f.time + .11f);
            f.rotor = n(3, -7, 7);
            f.stage = int(n(4, 0, Pilot::Complete));
            f.passed = int(n(5, 0, checkpoints));
            f.view = int(n(6, 0, 2));
            f.ship = {{n(7, -60, 86), n(8, 8, 91), n(9, -28, 94)},
                      n(10, -10, 10),
                      n(11, -1, 1),
                      n(12, -1, 1),
                      n(13, 0, 1)};
            f.lens = {{n(14, -115, 140), n(15, .3f, 130), n(16, -83, 149)},
                      n(17, -7, 7),
                      n(18, -1.57f, 1.57f),
                      n(19, 24, 84),
                      n(20, -3.15f, 3.15f),
                      {n(21, 0, 1.01f), n(22, 0, 1.01f), n(23, 0, 1.01f)},
                      r[24].get<bool>()};
            converted.push_back(f);
        }
        frames = std::move(converted);
        replay = true;
    }
};
} // namespace aerie
