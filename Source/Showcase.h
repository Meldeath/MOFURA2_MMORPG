#pragma once
#include "Interface.h"
#include "Validation.h"
constexpr int duelFrames = 1350;
inline void duelShowcase(Interface &ui, int frame, string &path, ostream &report) {
    path = "Saved/Validation/CombatReel.ppm";
    int job = frame / 450;
    int shot = frame % 450;
    auto &g = ui.g;
    g.sound.recordAt = frame / 30.f;
    if (shot == 0) {
        if (g.trial.active)
            ui.practice(false);
        g.hero = Profile{};
        g.hero.job = job;
        g.hero.race = array<int, 3>{3, 1, 4}[job];
        g.hero.dye = array<int, 3>{1, 3, 2}[job];
        g.hero.body = job == 0;
        g.clock = 0;
        g.nextSong = 100;
    }
    if (shot < 54) {
        ui.mode = Mode::Create;
        ui.view.rotation = .16f + .47f * sin((shot / 53.f - .5f) * 2.66f);
        g.clock += 1.f / 30;
        return;
    }
    if (shot == 54)
        ui.practice(true);
    for (int j = 0; j < 2 && !g.trial.result; j++)
        g.tick(1.f / 60, drillInput(g, 2 * (shot - 54) + j));
    if (g.trial.result)
        ui.mode = Mode::Pause;
    if (shot == 449) {
        check(g.trial.result == 1, "Practice recording did not finish");
        report << format("PASS · {} · {:.2f}s · {} damage · {} perfect · {} finishers", jobs[job], g.trial.time,
                         g.trial.damage, g.trial.perfect, g.trial.finishers)
               << endl;
    }
}
// Deterministic camera cuts for the local preview. Gameplay still uses Adventure::tick.
constexpr int reelFrames = 1140;
inline void showcase(Interface &ui, int frame, string &path) {
    auto &g = ui.g;
    auto &v = ui.view;
    constexpr float dt = 1.f / 30;
    const float t = frame * dt;
    g.sound.recordAt = t;
    path = "Saved/Validation/Reel.ppm";
    auto cut = [&](V p, float yaw, float pitch, float zoom, int stage, int job = 1) {
        g.hero = Profile{};
        g.hero.p = p;
        g.yaw = g.face = yaw;
        g.pitch = pitch;
        g.zoom = zoom;
        g.hero.quest = stage;
        g.hero.job = job;
        g.hero.xp = stage * 85;
        g.health = float(g.maxHP());
        g.mana = 100;
        g.resetParty();
        g.dismiss();
        g.riding = g.glide = g.running = false;
        g.grounded = true;
        v.photo = false;
        v.boom = -1;
        g.target = -1;
        g.resetCombat();
        g.pace = g.strideBlend = g.step = g.attack = g.dodge = g.evade = g.rest = g.solar = g.vertical = g.shake =
            0;
        for (auto &cd : g.cd)
            cd = 0;
        for (auto &e : g.enemies)
            e = Enemy(e.home, e.type);
        g.log.clear();
        g.toastTime = 0;
        g.effects.clear();
        g.numbers.clear();
        g.trailQuest = -1;
        g.guide();
    };
    if (frame == 0) {
        g.festival = {};
        g.nextSong = 3.08f;
        g.town.build(g.world, g.nav);
        cut(land(0, 0), 0, .213f, 6.15f, 0);
    }
    if (frame < 81) {
        ui.mode = Mode::Create;
        g.clock = t;
        v.rotation = sin(t * 1.68f - .65f) * .48f + .27f;
        return;
    }
    ui.mode = Mode::Game;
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
    if (frame == 469)
        c.order = true;
    if (frame == 158) {
        cut(land(-29, 32.5f), pi, .24f, 6.7f, 5, 0);
        g.hero.race = 3;
        g.hero.body = 1;
        g.hero.dye = 1;
    }
    if (frame >= 158 && frame < 233) {
        c.forward = frame < 166 ? .6f : 0;
        c.skills[1] = frame == 166;
        c.skills[0] = frame >= 179 && frame < 192;
        c.skills[2] = frame == 201;
        c.turn = -.0024f;
    }
    if (frame == 233) {
        cut(land(13.5f, 32), pi / 2, .231f, 7.9f, 7);
        g.riding = true;
    }
    if (frame >= 233 && frame < 308) {
        c.forward = 1;
        g.pitch -= .0015f;
    }
    if (frame == 308) {
        cut(land(41, 45), -.91f, .03f, 6.7f, 8);
        g.riding = true;
        g.sound.play("menu", .31f);
    }
    if (frame >= 308 && frame < 382) {
        c.turn = .006f;
        g.zoom -= .015f;
        g.pitch -= .0009f;
    }
    if (frame == 382) {
        cut(land(50, 32), .19f, .23f, 6.4f, 9, 2);
        g.hero.race = 4;
        g.hero.dye = 2;
    }
    if (frame >= 382 && frame < 462) {
        c.skills[0] = (frame > 391 && frame < 414) || frame > 444;
        c.skills[2] = frame == 424;
        c.skills[1] = frame == 440;
        c.forward = frame < 422 ? .42f : 0;
        c.turn = .0014f;
    }
    if (frame == 462) {
        cut(land(72, 60.5f), 0, .24f, 7.66f, 12);
        g.sound.play("impact", .56f, .5f);
    }
    if (frame >= 462 && frame < 698) {
        c.skills[0] = frame > 473;
        c.skills[1] = frame == 490 || frame == 590;
        c.skills[2] = frame == 541;
        c.dash = frame == 522 || frame == 631;
        if (frame == 631)
            c.side = 1;
        if (frame >= 631 && frame < 651)
            c.turn = -.024f;
        if (frame >= 573 && frame < 615)
            g.pitch += .0027f;
    }
    if (frame == 698) {
        cut(land(-4, 28) + V{0, 23, 0}, 0, .238f, 8, 14);
        g.glide = true;
        g.grounded = false;
        g.sound.play("glide", .55f);
    }
    if (frame >= 698 && frame < 798) {
        c.forward = 1;
        g.pitch -= .0009f;
    }
    if (frame == 798) {
        cut(land(-4, 82), -.09f, .185f, 6.7f, 15);
        g.solar = 1.28f;
    }
    if (frame >= 798 && frame < 871) {
        c.forward = .8f;
        c.turn = .0022f;
    }
    if (frame == 871) {
        cut(land(-4.26f, 92.55f), -1.83f, .18f, 5.6f, 15);
        g.hero.delivery = 2;
        g.solar = 1.28f;
        c.trade = true;
    }
    if (frame == 939)
        c.trade = true;
    if (frame == 940) {
        check(g.festival.active(), "Missing festival after delivery");
        cut(land(-4, 81), 0, .143f, 6.6f, 16);
        g.hero.delivery = 3;
        g.solar = 1.29f;
        v.photo = true;
    }
    if (frame >= 940) {
        float shot = (frame - 940) / 199.f;
        c.forward = shot < .45f ? .48f : 0;
        g.pitch = .143f - .639f * smooth(shot / .42f);
        g.zoom = 6.6f + .9f * shot;
        c.turn = .00038f;
    }
    g.tick(dt, c);
}

// Camera samples for the portrait studio followed by actual dialogue animations.
constexpr int portraitFrames = 1080;
inline void portraitShowcase(Interface &ui, int i, string &capture, ostream &log) {
    auto &g = ui.g;
    auto &v = ui.view;
    capture = "Saved/Validation/PortraitReel.ppm";
    g.sound.recordAt = i / 30.f;
    if (i == 0) {
        g.hero = Profile{};
        ui.mode = Mode::Create;
        auto &sample = ui.slots[0];
        sample.exists = sample.valid = ui.hasSave = true;
        sample.profile.name = "이안";
        sample.profile.quest = 12;
        sample.profile.xp = 965;
        sample.profile.delivery = 3;
        sample.profile.song = 2;
        sample.profile.whale = true;
        sample.profile.p = land(67, 62);
        ui.showRecord(true);
        g.clock = 1.16f;
        g.nextSong = 200;
    }
    if (i < 54) {
        g.clock += 1.f / 30;
        v.rotation = .31f + .48f * sin(i * .054f - .9f);
        return;
    }
    if (i == 54)
        ui.editStyle();
    if (i < 240) {
        v.studioTime += 1.f / 30;
        v.turntable = .36f * sin(i * .045f - 2.74f);
        if (i == 82)
            v.preview.cut = 2;
        if (i == 105)
            v.preview.hair = 5;
        if (i == 130)
            v.preview.iris = 1;
        if (i == 156)
            v.preview.cut = 3;
        if (i == 181)
            v.preview.diadem = false;
        if (i == 195)
            v.mood = 1;
        for (int k : {82, 105, 130, 156, 181, 195})
            if (i == k)
                g.sound.play("menu", .115f, 1.17f);
        return;
    }
    if (i < 540) {
        int j = (i - 240) / 60;
        float u = ((i - 240) % 60) / 59.f;
        g.hero.race = j;
        g.hero.body = (j == 2 || j == 3);
        g.hero.job = array<int, 5>{2, 1, 0, 1, 2}[j];
        g.hero.dye = array<int, 5>{2, 3, 1, 0, 2}[j];
        v.preview = array<Appearance, 5>{
            {{2, 0, 0, false}, {0, 1, 2, true}, {1, 2, 1, false}, {0, 3, 5, true}, {3, 4, 3, false}}}[j];
        v.cleanPortrait = true;
        v.turntable = (j % 2 ? -1.f : 1.f) * (.58f - .93f * smooth(u));
        v.studioTime += 1.f / 30;
        v.framing = (j >= 3 ? 1.39f : 1.216f) - .182f * smooth(u);
        v.mood = array<int, 5>{0, 0, 2, 0, 1}[j];
        if ((i - 240) % 60 == 0)
            g.sound.play("harp", .146f, array<float, 5>{1, 1.5f, 2, 1.25f, 1.5f}[j]);
        return;
    }
    int j = (i - 540) / 180;
    int k = (i - 540) % 180;
    if (k == 0) {
        if (v.dressing)
            ui.closeStyle(false);
        if (ui.reviewing)
            ui.showRecord(false);
        ui.mode = Mode::Game;
        g.hero = Profile{};
        g.dismiss();
        if (!j) {
            g.hero.p = land(-1, 5);
            g.interact();
        } else {
            g.hero.delivery = j == 1 ? 0 : 2;
            g.hero.p = g.nav.snap(g.world, g.contact().p + V{j == 1 ? -2.f : 2.f, 0, .55f});
            Controls talk;
            talk.trade = true;
            g.tick(1.f / 30, talk);
        }
        check(g.portrait(), "Portrait scene failed");
        log << "PASS · " << (j == 0 ? g.quest().who : g.contact().name) << " · 180 dialogue frames" << endl;
    }
    g.tick(1.f / 30, {});
}
