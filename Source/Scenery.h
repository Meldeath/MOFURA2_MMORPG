#pragma once
#include "Director.h"
#include "FlightTape.h"
#include "StarReel.h"
#include "StormRaid.h"
#include "Moonbay.h"
#include "Convoy.h"
#include "Angling.h"
#include "Harbor.h"
#include <optional>

// These shots own a separate camera clock. No player position, time, quest or
// actor state is updated, even if the gallery opens during a running journey.
struct LandscapeTour {
    static constexpr int seconds = 7, shots = 6, framesPerShot = seconds * 30, frames = shots * framesPerShot;
    static unsigned wetFrames() {
        unsigned count = 0;
        for (int i = 0; i < frames; i++) {
            auto level = Weather::film(i / 30.f);
            if (level.y > 0 || level.z > 0)
                ++count;
        }
        return count;
    }
    struct Shot {
        const char *place;
        V eyeA, eyeB, lookA, lookB;
        float fov, solar;
    };
    const array<Shot, shots> views = {{{"해오름 마을",
                                        {1.1f, 7.f, -3.f},
                                        {-.65f, 4.34f, 8.1f},
                                        {-1.1f, 4.f, 17.f},
                                        {-2.15f, 3.68f, 23.f},
                                        53.f,
                                        .2f},
                                       {"풍차 목초지",
                                        {-37.5f, 8.8f, 33.f},
                                        {-29.52f, 6.56f, 33.25f},
                                        {-29.f, 10.8f, 16.f},
                                        {-31, 11.12f, 16.42f},
                                        58.f,
                                        -1.435f},
                                       {"달물 강",
                                        {25.53f, 1.23f, 16.52f},
                                        {30.68f, 1.33f, 21.23f},
                                        {30.4f, 2.54f, 31.56f},
                                        {27.22f, 2.84f, 32.f},
                                        58.f,
                                        .41f},
                                       {"별안개 폭포",
                                        {35.14f, 1.94f, 41.92f},
                                        {27.1f, 4.31f, 41.82f},
                                        {31.18f, 6.77f, 59.f},
                                        {32.62f, 8.32f, 60.f},
                                        70.f,
                                        -.32f},
                                       {"아스텔 성문",
                                        {-10.56f, 14.91f, 49.56f},
                                        {-3.08f, 12.56f, 61.3f},
                                        {-3.41f, 19.14f, 75.24f},
                                        {-4.25f, 15.62f, 74.55f},
                                        61.f,
                                        1.65f},
                                       {"왕성의 별밤",
                                        {-3.66f, 10.46f, 79.56f},
                                        {-4.51f, 12.12f, 90.1f},
                                        {-4.f, 13.55f, 101.f},
                                        {-3.17f, 35.82f, 106.f},
                                        68.f,
                                        pi}}};
    static constexpr int gardenShots = 4, gardenFrames = gardenShots * framesPerShot;
    const array<Shot, gardenShots> orchard = {
        {{"달숨 정원", {-47.2f, 4.4f, 34}, {-47.87f, 4.1f, 41.3f}, {-48, 5.76f, 57}, {-48, 6.89f, 57}, 68, pi},
         {"새벽의 거울",
          {-54.63f, 3.57f, 45.18f},
          {-52.42f, 2.35f, 43.85f},
          {-50.43f, 2.8f, 45.72f},
          {-50.33f, 2.91f, 46.16f},
          53,
          pi},
         {"물 위의 별자리",
          {-51.6f, 1.24f, 50.1f},
          {-44.72f, 6.04f, 48.36f},
          {-48.9f, 3.47f, 55},
          {-51.34f, 2.6f, 55},
          64,
          pi},
         {"은빛 나무가 깨어날 때",
          {-47.5f, 2, 46},
          {-46.12f, 11.65f, 39.65f},
          {-48, 5.18f, 57},
          {-48.33f, 9.38f, 57},
          70,
          pi}}};
    const array<Shot, shots> frost = {{{"해오름 마을의 첫눈",
                                        {.36f, 5.71f, -2.4f},
                                        {-.576f, 4.11f, 5.87f},
                                        {-3.17f, 5.85f, 13.17f},
                                        {-2.34f, 4.76f, 21.33f},
                                        64,
                                        -1.79f},
                                       {"전나무에 매단 별",
                                        {1.21f, 4.56f, 3.68f},
                                        {-.62f, 8.75f, 7.29f},
                                        {-6.2f, 7.21f, 8},
                                        {-6.2f, 9.12f, 8},
                                        68,
                                        -2.348f},
                                       {"눈 내리는 돌다리",
                                        {26.21f, 1.77f, 17.82f},
                                        {30.64f, .86f, 23.1f},
                                        {30.16f, 3.49f, 31.6f},
                                        {27.1f, 2.27f, 32.75f},
                                        63,
                                        -.48f},
                                       {"서리 맺힌 폭포",
                                        {34.21f, 1.58f, 43.22f},
                                        {28.92f, 5.86f, 49.13f},
                                        {30.48f, 5.97f, 58.37f},
                                        {32.36f, 12.79f, 60.17f},
                                        72,
                                        .51f},
                                       {"저녁 종이 울리면",
                                        {-6.96f, 15.92f, 55.85f},
                                        {-4.52f, 11.36f, 65.33f},
                                        {-4.11f, 17.62f, 75.18f},
                                        {-4.11f, 17.63f, 75.1f},
                                        69,
                                        1.81f},
                                       {"별빛 겨울 시장",
                                        {-3.55f, 9.959f, 80.94f},
                                        {-4.41f, 10.81f, 92.88f},
                                        {-4, 10.72f, 99},
                                        {-3.66f, 34.91f, 106},
                                        71,
                                        pi}}};
    cinema::Director director;
    aerie::Pilot pilot;
    aerie::FlightTape tape;
    water::Skiff skiff;
    water::RiverTape riverTape;
    atlas::Route route;
    storm::Raid raid;
    bay::Voyage salvage;
    convoy::Run escort;
    angling::Session fishing;
    harbor::Voyage port;
    atlas::Studio studio;
    atlas::Reel reel;
    void openAtlas(const fs::path &journal) {
        bool fromPlace = skiff.active;
        begin();
        weather = {};
        weather.kind = Weather::Clear;
        berth.reset();
        mooring.reset();
        balcony.reset();
        route.open(journal);
        if (fromPlace) {
            route.adopt(skiff);
        } else {
            skiff = {};
            riverTape = {};
        }
    }
    void sail(bool cavern = false) {
        director.preview = director.open = director.hold = false;
        pilot.active = false;
        hidden = false;
        skiff.reset(cavern);
        riverTape = {};
        weather.level = weather.winter ? Weather::snow(0) : V{};
        weather.from = weather.level;
        weather.blend = 1;
    }
    optional<water::Skiff> berth;
    optional<water::Skiff> mooring;
    optional<water::Skiff> balcony;
    void enterCanopy() {
        if (skiff.active && skiff.walk.active)
            balcony = skiff;
        else if (!skiff.active || !skiff.trail.active) {
            balcony.reset();
            if (skiff.active && skiff.sea.active)
                mooring = skiff;
            else
                mooring.reset();
        }
        sail();
        skiff.takeWing();
    }
    void enterPalace() {
        if (skiff.active && skiff.trail.active && balcony) {
            skiff = move(*balcony);
            balcony.reset();
            riverTape = {};
            skiff.frozen = skiff.guide = hidden = false;
            return;
        }
        if (skiff.active && skiff.sea.active)
            mooring = skiff;
        else if (!skiff.active || (!skiff.walk.active && !skiff.trail.active))
            mooring.reset();
        sail();
        skiff.landPalace();
    }
    void archipelago() {
        if (skiff.active && (skiff.walk.active || skiff.trail.active) && mooring) {
            skiff = move(*mooring);
            mooring.reset();
            riverTape = {};
            skiff.frozen = skiff.guide = hidden = false;
            return;
        }
        if (skiff.active && skiff.chart.active)
            berth = skiff;
        else if (!skiff.active || !skiff.sea.active)
            berth.reset();
        sail();
        skiff.depart();
    }
    void examine() {
        if (skiff.active && skiff.sea.active && berth) {
            skiff = move(*berth);
            berth.reset();
            riverTape = {};
            hidden = false;
            skiff.frozen = skiff.guide = false;
            return;
        }
        if (!skiff.active || !skiff.cavern || !skiff.done() || skiff.z < 112)
            sail(true);
        skiff.openChart();
        hidden = false;
    }
    void helm(bool test, const Valley &world) {
        director.preview = director.open = director.hold = false;
        skiff.active = false;
        pilot.start(world, test);
        tape = {};
        hidden = false;
        weather.level = weather.winter ? Weather::snow(0) : V{};
        weather.from = weather.level;
        weather.blend = 1;
    }
    void restorePose(const cinema::Pose &p) {
        flight = {true, true, p.p, {}, dir(p.yaw) * cos(p.tilt) + V{0, sin(p.tilt), 0}, p.lens, p.sun};
        light = -1;
        pitch = yaw = zoom = 0;
        paused = true;
        weather = {};
        weather.winter = p.snow;
        weather.level = weather.from = p.sky;
        weather.blend = 0;
        recalled = p;
        pinned = true;
    }
    cinema::Pose recalled{};
    bool pinned = false;
    bool grove = false;
    int count() const { return grove ? gardenShots : shots; }
    const Shot &current() const { return grove ? orchard[index] : weather.winter ? frost[index] : views[index]; }
    // Take over from the last rendered shot without moving the camera on entry.
    struct Flight {
        bool active = false, ready = false;
        V eye{}, velocity{}, axis{};
        float fov = 0, solar = 0;

        void move(const Valley &world, V input, float yaw, bool fast, float dt) {
            if (!ready || (!active && input.length() == 0))
                return;
            active = true;
            V motion = dir(yaw) * input.z + dir(yaw + pi * .5f) * input.x + V{0, input.y, 0};
            dt = clamp(dt, 0.f, .08333f);
            velocity = mix(velocity, motion.unit() * (fast ? 16.f : 5.4f), 1 - exp(-dt * 9.6f));
            if (velocity.length() < .003f)
                velocity = {};
            int n = max(1, int(ceil(velocity.length() * dt / .155f)));
            V d = velocity * (dt / n);
            auto sweep = [&](V delta) {
                V p = eye + delta;
                p.x = clamp(p.x, -63.f, 93.f);
                p.z = clamp(p.z, -36.f, 129.f);
                float floor = max(0.f, floorY(p.x, p.z)) + .35f;
                if (Valley::onParapet(p, .18f))
                    floor = max(floor, floorY(p.x, 32) + 1.18f);
                if (floor > eye.y + .4f)
                    return;
                p.y = clamp(p.y, floor, 43.f);
                if (!world.blocked(p, .21f))
                    eye = p;
            };
            for (int j = 0; j < n; j++) {
                if (d.y != 0)
                    sweep({0, d.y, 0});
                if (d.x != 0)
                    sweep({d.x, 0, 0});
                if (d.z != 0)
                    sweep({0, 0, d.z});
            }
        }
    } flight;
    void fly(const Valley &world, V input, bool fast, float dt) {
        flight.move(world, input, heading(flight.axis) + yaw, fast, dt);
        if (flight.active)
            paused = true;
    }
    void changeSeason() {
        pinned = false;
        weather.toggleWinter();
        if (flight.active)
            return;
        select(index);
        previousIndex = -1;
        paused = false;
    }
    void switchGarden() {
        grove = !grove;
        select(0);
        previousIndex = -1;
        weather = Weather{};
        paused = false;
        elapsed = 0;
    }
    Weather weather;
    bool stormRoute = false;
    bool active = false, hidden = false, paused = false;
    int index = 0, light = -1;
    int previousIndex = -1;
    float previousTime = -1;
    float localTime = 0;
    float phase = 0, elapsed = 0, yaw = 0, pitch = 0, zoom = 0;
    void select(int k) {
        flight = {};
        pinned = false;
        index = (k + count()) % count();
        localTime = 0;
        phase = 0;
        pitch = yaw = zoom = 0;
        light = -1;
    }
    void begin(bool clean = false) {
        studio.active = false;
        route.active = false;
        pilot.active = false;
        skiff.active = false;
        director.open = director.preview = director.hold = false;
        director.notice = 0;
        active = true;
        grove = false;
        hidden = clean;
        stormRoute = !clean;
        previousIndex = -1;
        weather = Weather{};
        if (stormRoute)
            weather.level = Weather::film(0);
        paused = false;
        elapsed = 0;
        select(0);
    }
    void board(bool test, const Valley &world) {
        pilot.active = false;
        skiff.active = false;
        director.read(test, world);
        if (!director.open) {
            // Leave a usable camera over the apron when entering the editor from a ride.
            restorePose(cinema::onboard(2.36f, weather.winter));
            elapsed = 0;
        }
        director.open = true;
        director.start(cinema::Sequence::airship(weather.winter));
        paused = true;
        hidden = false;
    }
    void tick(float dt, Sound &sound) {
        elapsed += dt;
        localTime += dt;
        if (!paused) {
            phase += dt;
            if (phase >= seconds) {
                float remainder = phase - seconds;
                select(index + 1);
                phase = localTime = remainder;
            }
        }
        if (!pinned)
            weather.tick(dt, sound, index * seconds + phase, stormRoute && !grove);
    }
    void seek(int frame, bool storm = false, bool gardenFilm = false, bool snowfall = false) {
        weather.winter = snowfall;
        grove = gardenFilm;
        stormRoute = storm;
        select(frame / framesPerShot);
        phase = localTime = (frame % framesPerShot) / 30.f;
        elapsed = frame / 30.f;
        weather.level = snowfall ? Weather::snow(elapsed) : storm ? Weather::film(elapsed) : V{};
    }
    float progress() const {
        float t = phase / seconds;
        return .42f * t + .58f * smooth(t);
    }
    V position(const Shot &shot, float f) const {
        V p = mix(shot.eyeA, shot.eyeB, f);
        if (grove && index == 3)
            p.z += sin(f * pi) * 1.94f;
        if (grove && index == 2)
            p.z -= sin(f * pi) * 1.77f;
        return p;
    }
    void render(Adventure &g, Meshes &m, Scene &scene, float w, float h, bool audio) {
        if (fishing.active) {
            fishing.render(m, scene, w, h);
            if (audio)
                g.sound.update(scene.pos(), Hall::Outside, 0, true);
            return;
        }
        if (escort.active) {
            escort.render(m, scene, w, h);
            if (audio)
                g.sound.update(scene.pos(), Hall::Outside, 0, true);
            return;
        }
        if (salvage.active) {
            salvage.render(m, scene, w, h);
            if (audio)
                g.sound.update(scene.pos(), Hall::Outside, 0, true);
            return;
        }
        if (port.active && !port.inRaid) {
            port.render(m, scene, w, h);
            if (audio)
                g.sound.update(scene.pos(), Hall::Outside, 0, true);
            return;
        }
        if (raid.active) {
            raid.render(m, scene, w, h);
            if (audio)
                g.sound.update(scene.pos(), Hall::Outside, 0, true);
            return;
        }
        // A studio subject is never fed to the live tape, audio listener or progress journal.
        const auto &skiff = studio.active ? studio.subject : this->skiff;
        if (studio.active)
            audio = false;
        if (route.active && route.browsing && !studio.active) {
            director.current = atlas::draw(route, m, scene, w, h);
            if (audio)
                g.sound.update(scene.pos(), Hall::Outside, 0, false, false, 0);
            return;
        }
        Shot shot = current();
        if (stormRoute && !grove && !weather.winter) {
            if (index == 0) {
                shot.solar = -2.16f;
                shot.eyeA = {.42f, 6.02f, -1.75f};
                shot.eyeB = {-1.12f, 3.78f, 9.72f};
                shot.lookA = {-2.12f, 4.85f, 15.84f};
                shot.lookB = {-2.41f, 4.53f, 24.83f};
            }
            if (index == 1)
                shot.solar = -1.54f;
            if (index == 2) {
                shot.solar = -1.33f;
                shot.eyeB.y = .67f;
            }
            if (index == 3)
                shot.solar = 1.47f;
            if (index == 4) {
                shot.solar = 1.97f;
                shot.eyeA = {-5.51f, 9.87f, 63.35f};
                shot.eyeB = {-4.32f, 9.64f, 71.55f};
                shot.lookA = {-3.87f, 11.38f, 75.f};
                shot.lookB = {-4.25f, 13.37f, 78.f};
                shot.fov = 72;
            }
            if (index == 5) {
                shot.eyeA.y = 9.46f;
                shot.eyeB.y = 10.02f;
                shot.lookA.y = 9.51f;
                shot.lookB.y = 31.34f;
                shot.fov = 74;
            }
        }
        float t = elapsed + 2.36f;
        float f = progress();
        V p = position(shot, f);
        if (grove && index == 3)
            shot.fov += 6.5f * f;
        float rise = ((stormRoute || weather.winter) && index == 5) ? smooth((f - .16f) / .84f) : f;
        V target = mix(shot.lookA, shot.lookB, rise);
        V forward = (target - p).unit();
        if (flight.active) {
            p = flight.eye;
            forward = flight.axis;
            shot.fov = flight.fov;
            shot.solar = flight.solar;
        } else {
            flight.eye = p;
            flight.axis = forward;
            flight.fov = shot.fov;
            flight.solar = shot.solar;
            flight.ready = true;
        }
        float a = heading(forward) + yaw;
        float tilt = clamp(asinf(forward.y) + pitch, -1.46f, 1.46f);
        forward = dir(a) * cos(tilt) + V{0, sin(tilt), 0};
        float sun = light < 0 ? shot.solar : array<float, 4>{0.f, 1.65f, pi, -1.34f}[light];
        auto &editor = director;
        bool custom = editor.preview;
        Weather climate = weather;
        float lens = clamp(shot.fov + zoom, 24.f, 84.f);
        if (custom || pilot.active || skiff.active) {
            auto q = studio.active ? studio.camera(weather)
                     : skiff.active   ? (riverTape.replay ? riverTape.lens : skiff.camera(weather))
                     : tape.replay  ? tape.lens
                     : pilot.active ? pilot.camera(array<float, 4>{.18f, 1.67f, pi, -1.43f}[pilot.light], weather)
                                    : editor.show.sample(editor.playhead, editor.segment);
            p = q.p;
            forward = dir(q.yaw) * cos(q.tilt) + V{0, sin(q.tilt), 0};
            lens = q.lens;
            sun = q.sun;
            t = skiff.active   ? skiff.time
                : pilot.active ? pilot.time
                               : editor.playhead + (editor.show.voyage ? 0.f : 2.36f);
            climate = {};
            climate.level = q.sky;
            climate.winter = q.snow;
            editor.current = q;
        }
        float daylight = smooth(.55f + .81f * cos(sun));
        bool composing = studio.active && reel.opened;
        atlas::ReelViewport frame{unsigned(w), unsigned(h)};
        if (composing)
            lens = frame.lens(lens);
        scene.camera(p, p + forward, p + forward * 16, t, daylight, sun, lens, w, h);
        if (route.active)
            scene.transit.x = route.cover();
        if (studio.active)
            studio.drawSettings(scene);
        if (composing)
            frame.focus(scene, reel.preview().crop);
        int j = 0;
        for (V l : g.world.lamps)
            if (dist(l, p) < 21 && j < 8)
                scene.lights[j++] = {l.x, l.y, l.z, 3.22f - 3.04f * daylight};
        m.start();
        if (skiff.active && skiff.trail.active) {
            canopy::draw(skiff.trail, t, m, scene);
            if (audio) {
                riverTape.capture(skiff, editor.current);
                g.sound.update(p, Hall::Outside, 0, false, false, canopy::gust(p.z));
            }
            return;
        }
        if (skiff.active && skiff.walk.active) {
            palace::draw(skiff.walk, t, m, scene);
            if (audio) {
                riverTape.capture(skiff, editor.current);
                g.sound.update(p, Hall::Outside, 0, false, true);
            }
            return;
        }
        if (skiff.active && skiff.sea.active) {
            dawn::scenery(skiff, m, scene);
            if (audio) {
                riverTape.capture(skiff, editor.current);
                g.sound.update(p, Hall::Outside, 0, true);
            }
            return;
        }
        if (skiff.active && skiff.cavern) {
            if (p.z < 59.5f)
                g.world.submit(m, scene, t);
            vault::scenery(skiff, m, scene);
            if (!skiff.chart.active)
                skiff.draw(m, scene);
            if (audio) {
                riverTape.capture(skiff, editor.current);
                g.sound.update(p, Hall::Outside, vault::depth(p.z));
            }
            return;
        }
        g.world.submit(m, scene, t, pilot.active ? &pilot.ship : nullptr, pilot.rotor);
        // The tour has no gameplay overlay, so it also supplies the entrance
        // that would otherwise only be submitted alongside interaction markers.
        if (dist(p, {-4, 0, 110}) < 81) {
            V foundation = land(-4, 110.11f);
            m.draw("block", S({4.52f, 5.6f, 1.1f}) * T(foundation + V{0, 2.72f, 0}));
            m.draw("door1", S(1.32f) * T(land(-4, 109.53f)));
            m.draw("block", S({4.98f, .23f, 1.51f}) * T(land(-4, 110.09f) + V{0, 5.55f, 0}));
            for (auto name : {"block", "door1"}) {
                auto &batch = m.batches.at(name);
                batch.scenery = unsigned(batch.items.size());
            }
        }
        if (skiff.active)
            skiff.draw(m, scene);
        climate.submit(scene, m);
        if (skiff.active) {
            g.garden.submit(scene, m, 0, {});
            if (audio) {
                riverTape.capture(skiff, editor.current);
                g.sound.update(p);
            }
            return;
        }
        if (pilot.active) {
            g.garden.submit(scene, m, 0, {});
            // Aerial views stay above the garden's twilight layer.
            scene.cloud.y *= smooth((24 - p.y) / 15);
            scene.sun.w = daylight * (1 - .74f * scene.cloud.y);
            pilot.draw(m);
            if (audio)
                tape.capture(pilot, editor.current);
            if (audio)
                g.sound.update(p);
            return;
        }
        if (custom) {
            g.garden.submit(scene, m, editor.current.garden, {});
            if (editor.current.fireworks && daylight < .25f) {
                Festival festival;
                festival.age = cinema::festivalAge(editor.playhead);
                festival.submit(m, scene);
                float dt = editor.playhead - editor.lastAudio;
                if (audio && !editor.hold && dt > 0 && dt < .25f)
                    cinema::festivalSounds(editor.playhead,
                                           [&](float delta, const char *clip, float volume, float rate) {
                                               if (delta <= 0 && delta > -dt)
                                                   g.sound.play(clip, volume, rate);
                                           });
            }
            editor.lastAudio = editor.playhead;
            if (audio)
                g.sound.update(p);
            return;
        }
        if (weather.kind == Weather::Auto && stormRoute && !grove && !weather.winter) {
            if (index == 2)
                scene.cloud.x = Weather::skyLight(localTime - 1.8f) * weather.level.y;
            if (index == 3)
                scene.cloud.x = Weather::skyLight(localTime - 3.23f) * weather.level.y;
        }
        float last = previousIndex == index && previousTime <= (grove ? phase : localTime) ? previousTime : -.01f;
        auto cue = [&](float at, const char *name, float gain, float rate = 1.f) {
            if (last < at && localTime >= at)
                g.sound.play(name, gain, rate);
        };
        if (weather.kind == Weather::Auto && stormRoute && !grove && !weather.winter) {
            if (index == 2)
                cue(1.8f, "thunder", .36f, .9f);
            if (index == 3)
                cue(3.23f, "thunder", .29f, 1.08f);
        }
        lunar::Animation motion;
        int state = 0;
        if (pinned)
            state = recalled.garden;
        else if (grove) {
            constexpr array<float, 6> events{7.7f, 9.2f, 11.2f, 15.1f, 17.6f, 21.66f};
            for (int n = 0; n < 6; n++) {
                int k = n < 3 ? 0 : n < 5 ? 1 : 2;
                float at = events[n] - index * seconds;
                float age = phase - at;
                if (age < 0)
                    break;
                state += 1 << (2 * k);
                motion.turning = k;
                motion.age = age;
                if (state == lunar::finish)
                    motion.awakening = age;
                if (at >= 0 && last < at) {
                    g.sound.play(lunar::aligned(state, k) ? "align" : "facet", .47f, lunar::tones[k]);
                    if (state == lunar::finish)
                        g.sound.play("resonance", .57f);
                }
            }
        }
        g.garden.submit(scene, m, state, motion);
        if (weather.winter && !grove) {
            if (index == 0)
                cue(.67f, "sleigh", .232f);
            if (index == 1)
                cue(2.74f, "windchime", .321f);
            if (index == 4)
                cue(5.12f, "sleigh", .17f);
            if (index == 5)
                cue(.26f, "windchime", .256f);
        }
        if (!weather.winter && !grove && (index == 0 || index == 1) && weather.level.y < .4f)
            cue(1.13f, "swallows", .134f, index == 1 ? .88f : 1.07f);
        if (index == 4) {
            cue(.62f, "belfry", .42f);
            cue(3.88f, "belfry", .31f, .75f);
        }
        bool fire = pinned ? recalled.fireworks : index == 5 && daylight < .25f;
        editor.current = {
            p, remainder(a, tau), tilt, lens, remainder(sun, tau), weather.level, weather.winter, state, fire};
        if (fire) {
            Festival festival;
            festival.age = 7.25f + fmodf(localTime, 20.8f);
            float base = localTime - fmodf(localTime, 20.8f) - 7.25f;
            for (int n = 0; n < Festival::count; n++) {
                cue(base + Festival::launch(n), "rocket", .148f);
                cue(base + Festival::launch(n) + 1.04f, "bloom", .49f, .92f + .063f * (n % 4));
            }
            festival.submit(m, scene);
        }
        previousTime = grove ? phase : localTime;
        previousIndex = index;
        if (audio)
            g.sound.update(p);
    }
};
