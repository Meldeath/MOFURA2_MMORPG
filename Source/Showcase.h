#pragma once
#include "Interface.h"
// Deterministic camera cuts for the local preview. No writes to the player's profile.
inline void showcase(Interface &ui, int frame, string &path) {
    auto &g = ui.g;
    auto &v = ui.view;
    constexpr float dt = 1.f / 30;
    const float t = frame * dt;
    g.sound.recordAt = t;
    path = "Saved/Validation/Reel.ppm";
    if (frame < 81) {
        ui.mode = Mode::Create;
        g.clock = t;
        v.rotation = sin(t * 1.68f - .65f) * .48f + .27f;
        g.hero.job = 1;
        return;
    }
    ui.mode = Mode::Game;
    auto cut = [&](V p, float yaw, float pitch, float zoom, int stage) {
        g.hero.p = p;
        g.yaw = g.face = yaw;
        g.pitch = pitch;
        g.zoom = zoom;
        g.hero.quest = stage;
        g.hero.xp = stage * 85;
        g.health = float(g.maxHP());
        g.resetParty();
        g.riding = false;
        g.glide = false;
        g.grounded = true;
        g.dialog = false;
        v.photo = false;
        g.target = -1;
        for (auto &e : g.enemies) {
            e.wind = 0;
            e.p = e.home;
            e.cd = 0;
            e.hp = e.maxhp;
        }
        g.log.clear();
        g.toastTime = 0;
        g.effects.clear();
        g.numbers.clear();
    };
    Controls c;
    if (frame == 81) {
        ui.enter(false);
        g.yaw = -.25f;
        g.pitch = .17f;
        g.zoom = 5.4f;
    }
    if (frame < 111)
        c.forward = 1;
    if (frame == 112)
        c.use = true;
    if (frame == 158) {
        cut(land(13.5f, 32), pi / 2, .231f, 7.9f, 7);
        g.riding = true;
    }
    if (frame >= 158 && frame < 240) {
        c.forward = 1;
        g.pitch -= .0015f;
    }
    if (frame == 240) {
        cut(land(41, 45), -.91f, .03f, 6.7f, 8);
        g.riding = true;
        g.sound.play("menu", .31f);
    }
    if (frame >= 240 && frame < 320) {
        c.turn = .006f;
        g.zoom -= .015f;
        g.pitch -= .0009f;
    }
    if (frame == 320) {
        cut(land(72, 58.7f), 0, .16f, 7.34f, 12);
        g.sound.play("impact", .65f, .5f);
    }
    if (frame >= 320 && frame < 483) {
        c.skills[0] = frame > 335;
        c.skills[1] = frame > 358;
        c.skills[2] = frame > 402;
        if (frame == 396)
            c.dash = true;
        if (frame > 386)
            c.turn = .0016f;
    }
    if (frame == 483) {
        cut(land(-4, 19) + V{0, 23, 0}, 0, .238f, 8, 14);
        g.glide = true;
        g.grounded = false;
        g.sound.play("glide", .55f);
    }
    if (frame >= 483 && frame < 594) {
        c.forward = 1;
        g.pitch -= .0009f;
    }
    if (frame == 594) {
        cut(land(0, 2), -.18f, .19f, 5.6f, 16);
        g.solar = pi;
        g.sound.play("accept", .5f);
        v.photo = true;
    }
    if (frame >= 594) {
        c.forward = .75f;
        g.zoom += .036f;
    }
    g.tick(dt, c);
}
