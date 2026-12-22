#pragma once
#include "Common.h"

// Timings in seconds. Both the sound cues and the particle launch use the same clock.
struct Festival {
    float age = -1;
    static constexpr float duration = 36.f;
    static constexpr int count = 18;
    static float launch(int i) { return 1.28f + float(i / 3) * 5.2f + array<float, 3>{0, 1.13f, 2.06f}[i % 3]; }
    static V origin(int i) { return {array<float, 6>{-13, 8, -2, 5, -14, -1}[i % 6], 8.f, 0}; }
    bool active() const { return age >= 0; }
    float blend() const { return active() ? smooth(age / 2.26f) * smooth((duration - age) / 2.7f) : 0; }
    void start() { age = 0; }
    template <class Audio> void advance(float dt, Audio &sound, V listener) {
        if (!active())
            return;
        float before = age;
        age += dt;
        const float distance = sqrt(sq(listener.x + 4) + sq(min(abs(listener.z - 53), abs(listener.z - 111))));
        float gain = sat(1.15f - distance * .009f);
        for (int i = 0; i < count; i++) {
            float t = launch(i);
            if (before < t && age >= t)
                sound.play("rocket", gain * .19f, 1);
            if (before < t + 1.04f && age >= t + 1.04f)
                sound.play("bloom", gain * .68f, .92f + .063f * (i % 4));
        }
        if (age >= duration)
            age = -1;
    }
    void submit(Meshes &m, const Scene &scene) const {
        if (!active())
            return;
        float fade = blend();
        for (float z : {53.f, 111.f}) {
            for (int i = 0; i < count; i++) {
                float life = age - launch(i);
                if (z > 100 && scene.pos().z < 30)
                    continue;
                if (life < 0 || life > 3.96f)
                    continue;
                V start = origin(i);
                start.z = z;
                V end = start + V{3.2f * sin(i * 12.7f), 19.f + float((i * 7) % 13), 4.6f * cos(i * 4.8f)};
                if (z > 65)
                    end.y += 3;
                unsigned palette[] = {0xffab45, 0x47eaff, 0xff71be, 0xb48aff, 0x6effb9, 0xffde7b};
                V hue = rgb(palette[i % 6]);
                auto rocket = [&](float u) { return mix(start, end, 1.38f * u - .38f * u * u); };
                if (life < 1.04f) {
                    float u = life / 1.04f;
                    V p = rocket(u);
                    m.draw("fxmist", S(2.12f) * T(p), rgb(0xffbe65), .95f);
                    for (int k = 0; k < 19; k++)
                        m.draw("fxball", S(.136f - .0051f * k) * T(rocket(max(0.f, u - k * .012f))), rgb(0xffce73),
                               1 - k * .047f);
                    continue;
                }
                float t = life - 1.04f;
                if (t < .44f)
                    m.draw("fxmist", S(4.5f) * T(end), rgb(0xffefb2), .76f * (1 - t / .44f));
                for (int n = 0; n < 109; n++) {
                    float h = 2 * (n + .5f) / 109.f - 1;
                    float a = n * 2.399963f + i * 1.88f;
                    V direction = dir(a) * sqrt(1 - h * h) + V{0, h, 0};
                    float speed = (n % 5 == 0 ? 6.1f : 12.5f) + 1.73f * sin(15.3f * n);
                    // Radial velocity decays exponentially while gravity pulls the trails downward.
                    auto flight = [&](float u) {
                        return end + direction * (speed * (1 - exp(-1.51f * u)) / 1.51f) - V{0, 1.76f * u * u, 0};
                    };
                    float alpha = sat((2.24f + .56f * cos(a * 7) - t) * 1.1f) * fade;
                    if (alpha <= .006f)
                        continue;
                    V col = n % 5 == 0 ? rgb(0xffe8aa) : hue;
                    V point = flight(t);
                    m.draw("fxmist", S(.47f) * T(point), col, alpha * .34f);
                    for (int j = 0; j < 5; j++) {
                        if (j > 0) {
                            V older = flight(max(0.f, t - j * .049f));
                            V newer = flight(max(0.f, t - (j - 1) * .049f));
                            V v = newer - older;
                            if (v.length() > .03f)
                                m.draw("fxbar",
                                       S({.046f, .046f, v.length()}) * X(-atan2(v.y, flat(v).length())) *
                                           Y(heading(v)) * T(mix(older, newer, .5f)),
                                       col, alpha * .52f * (1 - j * .19f));
                        }
                        float u = max(0.f, t - j * .049f);
                        m.draw("fxball", S(.106f - .015f * j) * T(flight(u)), col, alpha * (1 - j * .19f));
                    }
                }
            }
        }
        for (int i = 0; i < 118; i++) {
            float u = fmodf(age * .064f + i * .61803f, 1.f);
            float z = -4.f + fmodf(i * 43.73f, 119.f);
            float sign = i % 2 ? 1.f : -1.f;
            V p{road(z) + sign * (2.9f + 6.4f * sq(sin(i * 2.74f))) + 1.73f * sin(age * .28f + i),
                floorY(road(z), z) + 3.8f + 21 * u, z + u * 3.6f};
            if (dist(p, scene.pos()) > 86 || dot(p - scene.pos(), scene.forward()) < 0)
                continue;
            float size = fade * smooth(u * 12) * smooth((1 - u) * 8) * (.63f + .32f * sq(sin(i * 1.7f)));
            V col = rgb(i % 4 == 1 ? 0xff7161 : 0xffc57c);
            if (size > .025f) {
                m.draw("wishlight", S(size) * Z(.14f * sin(age + i)) * Y(i + age * .21f) * T(p), col);
                m.draw("fxmist", S(size * 1.08f) * T(p), col, .48f);
            }
        }
    }
};
