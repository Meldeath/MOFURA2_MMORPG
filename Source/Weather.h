#pragma once
#include "Adventure.h"

// x = mist, y = falling rain, z = standing water. The road dries more
// slowly than the sky clears. Weather never advances the simulation.
struct Weather {
    enum Kind { Auto, Mist, Rain, Clear };
    Kind kind = Auto, mildKind = Auto;
    bool winter = false;
    V level{}, from{};
    float season = 0, blend = 1, distant = 0;
    const char *label() const {
        if (winter)
            return array<const char *, 4>{"눈발", "눈안개", "함박눈", "눈 갬"}[kind];
        return array<const char *, 4>{"자동", "안개", "비", "맑음"}[kind];
    }
    static V snow(float t) {
        float flurry = .633f + .248f * sin(.224f * t - .56f) + .103f * sin(.86f * t);
        return {.048f + flurry * .159f, flurry, 0};
    }
    void toggleWinter() {
        if (!winter)
            mildKind = kind;
        winter = !winter;
        kind = winter ? Auto : mildKind;
        blend = 1;
        distant = 0;
        from = level = winter ? snow(season) : V{};
    }
    static V journey(float t) {
        auto range = [&](float a, float b) { return smooth((t - a) / (b - a)); };
        return {range(36, 68) - .56f * range(72, 98) - .44f * range(129, 155), range(75, 106) - range(119, 146),
                range(82, 107) - range(146, 179)};
    }
    static V film(float t) {
        auto range = [&](float a, float b) { return smooth((t - a) / (b - a)); };
        return {.82f + .18f * range(0, 9) - .64f * range(10, 18) - .36f * range(28, 37),
                range(10, 18) - range(26, 37), range(12, 19) - .56f * range(37, 42)};
    }
    // Brief, diffuse light in the cloud tops, ahead of the distant sound.
    static float skyLight(float relative) {
        return smooth((relative + 1.32f) / .32f) * (1 - smooth((relative + 1.f) / .79f));
    }
    void cycle() {
        kind = Kind((int(kind) + 1) % 4);
        from = level;
        blend = 0;
        distant = 0;
    }
    void tick(float dt, Sound &sound, float tourTime = -1, bool stormRoute = true, bool frozen = false) {
        bool tour = tourTime >= 0;
        if (!frozen)
            season = fmodf(season + dt, 186.f);
        V target = kind == Auto   ? (tour ? (stormRoute ? film(tourTime) : V{}) : journey(season))
                   : kind == Rain ? V{.39f, 1, 1}
                   : kind == Mist ? V{1, 0, 0}
                                  : V{};
        if (winter)
            target = kind == Auto   ? snow(tour ? tourTime : season)
                     : kind == Rain ? V{.29f, 1, 0}
                     : kind == Mist ? V{.836f, .22f, 0}
                                    : V{};
        blend = sat(blend + dt * .67f);
        level = mix(from, target, smooth(blend));
        if (frozen || winter)
            return;
        if (kind == Rain || (!tour && kind == Auto)) {
            if (level.y > .67f) {
                float last = distant;
                distant += dt;
                if (last < 3.4f && distant >= 3.4f)
                    sound.play("thunder", .36f, .94f);
                distant = fmodf(distant, 19.f);
            } else
                distant = 0;
        }
    }
    static void build(Meshes &m) {
        solstice::verifyMeshes(m);
        // One immutable mesh. Coordinates wrap in world space on the GPU.
        vector<Vertex> v;
        mt19937 rng{73173};
        uniform_real_distribution<float> unit(0, 1);
        for (int k = 0; k < 11900; k++) {
            V p{unit(rng), unit(rng), unit(rng)}, seed{unit(rng), unit(rng), unit(rng)};
            for (V corner : array<V, 6>{{{-1, 0}, {1, 0}, {1, 1}, {1, 1}, {-1, 1}, {-1, 0}}})
                v.emplace_back(p, corner, seed, 25);
        }
        m.add("fxRain", v);
    }
    void submit(Scene &s, Meshes &m, bool gameplay = false) const {
        if (s.frame.w > 0 || s.frame.z > 0)
            return;
        s.weather = {level.x, level.y, level.z, gameplay ? 1.f : 0.f};
        s.cloud.x = skyLight(distant - 3.4f) * level.y;
        if (winter) {
            s.winter = {1, level.y, 0, 0};
            s.weather.y = s.weather.z = 0;
            s.cloud.x = 0;
            solstice::decorate(s, m);
        }
        if (level.y > .003f)
            m.draw("fxRain", XMMatrixIdentity());
    }
};
