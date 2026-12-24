#include <thread>
#include "Renderer.h"
#include <psapi.h>
#pragma comment(lib, "psapi.lib")
#include "Interface.h"
#include "Validation.h"
#include "SongTour.h"
#include "Showcase.h"
#include "Movie.h"
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);
static bool closing = false;
LRESULT CALLBACK process(HWND wnd, UINT message, WPARAM a, LPARAM b) {
    if (ImGui_ImplWin32_WndProcHandler(wnd, message, a, b))
        return true;
    if (message == WM_CLOSE || message == WM_DESTROY) {
        closing = true;
        return 0;
    }
    if (message == WM_GETMINMAXINFO) {
        ((MINMAXINFO *)b)->ptMinTrackSize = {1000, 628};
        return 0;
    }
    return DefWindowProcW(wnd, message, a, b);
}
bool key(ImGuiKey k) {
    return ImGui::IsKeyPressed(k, false);
}
bool held(ImGuiKey k) {
    return ImGui::IsKeyDown(k);
}
void update(Interface &ui, float dt) {
    auto &g = ui.g;
    auto &io = ImGui::GetIO();
    auto &tour = ui.scenery;
    if (tour.active) {
        auto &d = tour.director;
        d.notice = max(0.f, d.notice - dt);
        if (d.worker && WaitForSingleObject(d.worker, 0) == WAIT_OBJECT_0) {
            DWORD exitCode = 1;
            GetExitCodeProcess(d.worker, &exitCode);
            CloseHandle(d.worker);
            d.worker = nullptr;
            d.say(exitCode ? "영상 저장 오류   ·   Saved/Films 로그 확인"
                           : "저장 완료   ·   Saved/Films/" + d.job + ".mp4");
            d.notice = 6;
        }
        if (key(ImGuiKey_Escape) && d.preview) {
            d.preview = d.hold = false;
            tour.hidden = false;
            return;
        }
        if (key(ImGuiKey_F4) || key(ImGuiKey_Escape)) {
            tour.active = false;
            ui.view.boom = -1;
            ui.blockClick = true;
            g.sound.update(ui.mode == Mode::Create ? V{} : g.hero.p, g.room.id);
            return;
        }
        if (key(ImGuiKey_8)) {
            tour.board(g.testing, g.world);
            return;
        }
        if (key(ImGuiKey_C)) {
            d.read(g.testing, g.world);
            d.open = !d.open;
            d.preview = d.hold = false;
            tour.paused = true;
            tour.hidden = false;
            return;
        }
        if (key(ImGuiKey_F8))
            tour.hidden = !tour.hidden;
        if (d.open) {
            if (key(ImGuiKey_F11) && (!g.testing || d.testExport)) {
                tour.hidden = false;
                if (d.worker)
                    d.say("영상을 저장하고 있습니다");
                else if (!d.preview && !d.seq.count())
                    d.say("K로 구도를 먼저 저장하세요");
                else if (!cinema::launch(d))
                    d.say("영상 내보내기 시작 실패");
                return;
            }
            if (key(ImGuiKey_Enter) || key(ImGuiKey_L)) {
                if (d.preview) {
                    d.preview = d.hold = false;
                    tour.hidden = false;
                } else if (key(ImGuiKey_L))
                    d.start(cinema::example(g.world));
                else
                    d.start(d.seq);
                return;
            }
            if (d.preview) {
                if (key(ImGuiKey_Space))
                    d.hold = !d.hold;
                if (key(ImGuiKey_LeftArrow) || key(ImGuiKey_RightArrow)) {
                    d.hold = true;
                    d.playhead =
                        clamp(d.playhead + (key(ImGuiKey_LeftArrow) ? -1.f : 1.f), 0.f, d.show.length() - .001f);
                }
                if (!d.hold)
                    d.playhead = fmodf(d.playhead + dt, float(d.show.length()));
                return;
            }
            if (d.seq.count() && (key(ImGuiKey_PageUp) || key(ImGuiKey_PageDown))) {
                d.selected = (d.selected + d.seq.count() + (key(ImGuiKey_PageUp) ? -1 : 1)) % d.seq.count();
                tour.restorePose(d.seq.marks[d.selected]);
                return;
            }
            for (auto [code, op] : array<pair<ImGuiKey, int>, 7>{{{ImGuiKey_K, io.KeyShift ? 4 : 0},
                                                                  {ImGuiKey_Z, 1},
                                                                  {ImGuiKey_Backspace, 2},
                                                                  {ImGuiKey_X, 3},
                                                                  {ImGuiKey_UpArrow, 5},
                                                                  {ImGuiKey_DownArrow, 6},
                                                                  {ImGuiKey_Insert, 0}}}) {
                if (key(code)) {
                    d.edit(g.world, op);
                    tour.paused = true;
                    tour.flight.velocity = {};
                    return;
                }
            }
        }
        if (key(ImGuiKey_Space)) {
            if (tour.flight.active) {
                tour.select(tour.index);
                tour.paused = false;
            } else
                tour.paused = !tour.paused;
        }
        if (key(ImGuiKey_F10)) {
            if (tour.light < 0)
                tour.light = tour.grove ? 2 : tour.index == 5 ? 2 : tour.index == 4 ? 1 : tour.index == 1 ? 3 : 0;
            tour.light = (tour.light + 1) % 4;
        }
        if (key(ImGuiKey_R))
            tour.select(tour.index);
        if (key(ImGuiKey_LeftArrow))
            tour.select(tour.index - 1);
        if (key(ImGuiKey_RightArrow))
            tour.select(tour.index + 1);
        if (key(ImGuiKey_7))
            tour.switchGarden();
        for (int k = 0; k < tour.count(); k++)
            if (key(ImGuiKey(ImGuiKey_1 + k)))
                tour.select(k);
        if (ImGui::IsMouseDragging(0) || ImGui::IsMouseDragging(1)) {
            tour.paused = true;
            tour.yaw += io.MouseDelta.x * .0044f;
            tour.pitch = clamp(tour.pitch - io.MouseDelta.y * .0044f, -1.46f, 1.46f);
        }
        tour.zoom = clamp(tour.zoom - 3.f * io.MouseWheel, -46.f, 31.f);
        if (key(ImGuiKey_F5)) {
            tour.changeSeason();
            if (tour.weather.winter)
                g.sound.play("windchime", .25f);
        }
        if (!tour.grove && !tour.weather.winter && key(ImGuiKey_Tab)) {
            tour.stormRoute = !tour.stormRoute;
            tour.weather = Weather{};
            tour.select(tour.index);
            tour.previousIndex = -1;
        }
        if (key(ImGuiKey_F7)) {
            tour.pinned = false;
            tour.weather.cycle();
        }
        V fly{float(held(ImGuiKey_D) - held(ImGuiKey_A)), float(held(ImGuiKey_E) - held(ImGuiKey_Q)),
              float(held(ImGuiKey_W) - held(ImGuiKey_S))};
        tour.fly(g.world, fly, io.KeyShift, dt);
        tour.tick(dt, g.sound);
        return;
    }
    if (key(ImGuiKey_8) && ui.mode == Mode::Game && !ui.view.dressing && !ui.view.photo && !g.dialog &&
        !g.trial.active && !g.room.inside() && dist(g.hero.p, aerie::dock) < 17) {
        tour.begin();
        tour.weather.winter = ui.weather.winter;
        tour.board(g.testing, g.world);
        return;
    }
    if (key(ImGuiKey_F4) && !ui.view.dressing && !ui.view.photo && !ui.replace && !g.dialog && !g.trial.active &&
        (ui.mode == Mode::Create || (ui.mode == Mode::Game && !g.room.playing))) {
        tour.begin();
        return;
    }
    if (ui.view.dressing) {
        auto &v = ui.view;
        v.studioTime += dt;
        g.sound.reconnect();
        if (key(ImGuiKey_Escape) || key(ImGuiKey_F2)) {
            ui.closeStyle(false);
            return;
        }
        if (key(ImGuiKey_Enter)) {
            ui.closeStyle(true);
            return;
        }
        if (key(ImGuiKey_F8))
            v.cleanPortrait = !v.cleanPortrait;
        if (key(ImGuiKey_R)) {
            v.turntable = 0;
            v.framing = 1.178f;
        }
        if (ImGui::IsMouseDragging(0) || ImGui::IsMouseDragging(1)) {
            if (v.cleanPortrait || abs(io.MousePos.x / ui.u - ui.w * .5f) < ui.w * .5f - 413)
                v.turntable += io.MouseDelta.x * .009f;
        }
        v.turntable = remainder(
            v.turntable + (float(held(ImGuiKey_RightArrow)) - float(held(ImGuiKey_LeftArrow))) * dt * 1.72f, tau);
        v.framing = clamp(v.framing - io.MouseWheel * .092f, .746f, 1.944f);
        for (int k = 0; k < 4; k++)
            if (key(ImGuiKey(ImGuiKey_1 + k)))
                v.mood = k;
        return;
    }
    if (key(ImGuiKey_F2) && !g.trial.active && !ui.replace && (ui.mode == Mode::Create || ui.mode == Mode::Game)) {
        ui.editStyle();
        return;
    }
    if (ui.mode == Mode::Create) {
        g.sound.reconnect();
        g.clock += dt;
        if (key(ImGuiKey_F3) && ui.hasSave && !ui.replace) {
            ui.showRecord(!ui.reviewing);
            g.sound.play("menu", .25f);
            return;
        }
        if (ui.reviewing)
            for (int k = 0; k < 3; k++)
                if (key(ImGuiKey(ImGuiKey_1 + k))) {
                    ui.selectSlot(k);
                    g.sound.play("menu", .25f);
                    return;
                }
        if (key(ImGuiKey_Escape)) {
            if (ui.replace)
                ui.replace = false;
            else if (ui.hasSave && !ui.reviewing)
                ui.showRecord(true);
            else
                ui.quit = true;
        }
        if (key(ImGuiKey_F6) && !ui.replace)
            ui.practice(true);
        else if (key(ImGuiKey_Enter) && !io.WantTextInput && !ui.replace)
            ui.enter(ui.hasSave);
        return;
    }
    if (g.trial.active && ui.mode == Mode::Pause) {
        if (key(ImGuiKey_F6))
            ui.practice(true);
        else if (key(ImGuiKey_Escape)) {
            if (g.trial.result)
                ui.practice(false);
            else
                ui.mode = Mode::Game;
        }
        return;
    }
    if (key(ImGuiKey_Escape)) {
        if (ui.view.photo)
            ui.view.photo = false;
        else if (ui.mode == Mode::Game && g.room.playing) {
            g.room.playing = false;
            g.room.music = -1;
            g.room.played = 0;
        } else if (g.dialog)
            g.dismiss();
        else
            ui.mode = ui.mode == Mode::Game ? Mode::Pause : Mode::Game;
        return;
    }
    if (key(ImGuiKey_P) && !g.room.playing) {
        ui.view.photo = !ui.view.photo;
        ui.view.mood = 0;
        ui.mode = Mode::Game;
        g.dismiss();
    }
    auto toggle = [&](ImGuiKey k, Mode m) {
        if (key(k) && !g.dialog && !ui.view.photo)
            ui.mode = ui.mode == m ? Mode::Game : m;
    };
    toggle(ImGuiKey_H, Mode::Help);
    if (!g.trial.active && !g.room.inside()) {
        toggle(ImGuiKey_B, Mode::Bag);
        toggle(ImGuiKey_M, Mode::Map);
    }
    if (ui.mode != Mode::Game)
        return;
    if (!ImGui::IsMouseDown(0))
        ui.blockClick = false;
    if (key(ImGuiKey_F8) && !ui.view.photo && !g.dialog && !g.room.playing)
        ui.hidden = !ui.hidden;
    if (!g.room.inside() && !g.dialog) {
        if (key(ImGuiKey_F5)) {
            ui.weather.toggleWinter();
            g.trailSnow = {};
            g.trailSnow.active = ui.weather.winter;
            g.sound.update(g.hero.p);
            if (ui.weather.winter)
                g.sound.play("windchime", .25f);
            if (!ui.view.photo)
                g.say(ui.weather.winter ? "아스텔의 첫눈    ·    F7  눈발 조절" : "겨울 풍경 종료");
        }
        if (key(ImGuiKey_F7)) {
            ui.weather.cycle();
            if (!ui.view.photo)
                g.say(format("날씨  ·  {}", ui.weather.label()));
        }
        ui.weather.tick(dt, g.sound, -1, true, ui.view.photo);
    }
    if (key(ImGuiKey_F10))
        g.solar += pi * .5f;
    if (key(ImGuiKey_F9) && !g.dialog && !ui.view.photo && !g.room.inside())
        g.celebrate();
    Controls in;
    if (ImGui::IsMouseDown(1) || ui.view.photo && ImGui::IsMouseDown(0)) {
        in.turn = io.MouseDelta.x * .006f;
        in.pitch = io.MouseDelta.y * .0051f;
    }
    in.turn += float(held(ImGuiKey_RightArrow) - held(ImGuiKey_LeftArrow)) * dt * 1.83f;
    in.pitch += float(held(ImGuiKey_DownArrow) - held(ImGuiKey_UpArrow)) * dt;
    in.zoom = -io.MouseWheel * .72f;
    if (ui.view.photo) {
        for (int k = 0; k < 4; k++)
            if (key(ImGuiKey(ImGuiKey_1 + k)))
                ui.view.mood = k;
        g.yaw += in.turn;
        g.pitch = clamp(g.pitch + in.pitch, -.71f, 1.39f);
        g.zoom = clamp(g.zoom + in.zoom, 2.3f, 24.f);
        ui.view.photoFov = clamp(ui.view.photoFov + (held(ImGuiKey_S) - held(ImGuiKey_W)) * dt * 36, 23.f, 86.f);
        return;
    }
    in.forward = float(held(ImGuiKey_W) - held(ImGuiKey_S));
    in.side = float(held(ImGuiKey_D) - held(ImGuiKey_A));
    in.run = io.KeyShift;
    in.jump = key(ImGuiKey_Space);
    in.use = key(ImGuiKey_F);
    in.hall = key(ImGuiKey_J);
    in.pet = key(ImGuiKey_K);
    in.garden = key(ImGuiKey_U);
    if (g.room.inside()) {
        for (int k = 0; k < 4; k++)
            if (key(ImGuiKey(ImGuiKey_1 + k)))
                in.tone = k + 1;
        if (g.room.playing && ImGui::IsMouseClicked(0)) {
            float x = io.MousePos.x / ui.u - ui.w * .5f, y = io.MousePos.y / ui.u - ui.h;
            for (int k = 0; k < 4; k++)
                if (abs(x - (k - 1.5f) * 114) < 51 && y > -146 && y < -78)
                    in.tone = k + 1;
        }
        g.tick(dt, in);
        if (g.room.playing || !g.room.inside())
            ui.hidden = false;
        return;
    }
    in.trade = key(ImGuiKey_E);
    in.guide = key(ImGuiKey_V);
    in.order = key(ImGuiKey_G);
    in.ride = key(ImGuiKey_R);
    in.cycle = key(ImGuiKey_T);
    in.tab = key(ImGuiKey_Tab);
    in.dash = key(ImGuiKey_Q);
    in.potion = key(ImGuiKey_5);
    for (int j = 0; j < 4; j++)
        in.skills[j] = held(ImGuiKey(ImGuiKey_1 + j));
    if (ImGui::IsMouseDown(0) && !g.dialog && !ui.blockClick) {
        float x = io.MousePos.x / ui.u - ui.w * .5f, y = io.MousePos.y / ui.u - ui.h;
        if (!ui.hidden && abs(x) < 241 && y > -106) {
            int i = clamp(int((x + 239) / 68), 0, 6);
            if (i < 4)
                in.skills[i] = true;
            if (ImGui::IsMouseClicked(0)) {
                if (i == 4)
                    in.potion = true;
                if (i == 5)
                    in.dash = true;
                if (i == 6) {
                    if (g.trial.active)
                        in.order = true;
                    else
                        in.ride = true;
                }
            }
        } else
            in.skills[0] = true;
    }
    g.tick(dt, in);
    if (g.trial.result) {
        ui.mode = Mode::Pause;
        ui.hidden = false;
    }
}
void sample(Interface &ui, int i, string &path) {
    auto &g = ui.g;
    ui.mode = i < 2 ? Mode::Create : Mode::Game;
    if (i == 2)
        ui.enter(false);
    if (i == 4) {
        g.toastTime = 0;
        g.hero.quest = 8;
        g.hero.p = land(12, 32);
        g.yaw = pi / 2;
        g.pitch = .2f;
        g.riding = true;
        g.face = g.yaw;
        g.resetParty();
    }
    if (i == 6) {
        g.hero.p = land(42, 46);
        g.yaw = -.59f;
        g.face = g.yaw;
        g.pitch = .05f;
        g.resetParty();
    }
    if (i == 8) {
        g.hero.quest = 12;
        g.hero.p = land(72, 61);
        g.riding = false;
        g.yaw = 0;
        g.face = 0;
        g.pitch = .25f;
        g.enemies.back().wind = 1.1f;
        g.enemies.back().strike = g.enemies.back().p;
        g.resetParty();
        g.hero.job = 1;
        g.hero.xp = 12 * 85;
        g.health = float(g.maxHP());
        g.cast(2);
    }
    if (i == 10) {
        g.resetCombat();
        g.hero.p = land(-4, 62) + V{0, 12, 0};
        g.hero.quest = 15;
        g.glide = true;
        g.grounded = false;
        g.yaw = 0;
        g.pitch = .16f;
        g.resetParty();
    }
    if (i == 12) {
        g.hero.p = land(0, 8);
        g.glide = false;
        g.grounded = true;
        g.solar = pi;
        g.pitch = .21f;
        g.resetParty();
    }
    if (i == 14) {
        ui.mode = Mode::Map;
        g.solar = 0;
    }
    if (i == 15)
        ui.mode = Mode::Map;
    if (i < 16 && i % 2 == 1)
        path = "Saved/Validation/" +
               string(array<const char *, 8>{"create", "start", "bridge", "falls", "boss", "city", "night",
                                             "map"}[i / 2]) +
               ".ppm";
    if (i == 16)
        path = "Saved/Validation/Photo.png";
    if (i == 17 || i == 18) {
        ui.mode = Mode::Help;
        if (i == 18)
            path = "Saved/Validation/help.ppm";
    }
    if (i == 19 || i == 20) {
        ui.mode = Mode::Bag;
        if (i == 20)
            path = "Saved/Validation/bag.ppm";
    }
    if (i == 21 || i == 22) {
        ui.mode = Mode::Pause;
        if (i == 22)
            path = "Saved/Validation/pause.ppm";
    }
    if (i == 23 || i == 25 || i == 27) {
        g.resetCombat();
        g.hero.p = i == 23 ? land(-4, 82) : i == 25 ? land(-26, 25) : land(72, 63);
        g.yaw = g.face = i == 23 ? -.27f : i == 25 ? -2.67f : 0;
        g.pitch = i == 27 ? .38f : .14f;
        g.zoom = i == 27 ? 8.7f : 6.25f;
        g.numbers.clear();
        g.effects.clear();
        g.resetParty();
        g.hero.quest = i == 23 ? 15 : i == 25 ? 4 : 12;
        g.target = -1;
        if (i == 27) {
            auto &boss = g.enemies.back();
            boss.p = boss.home;
            boss.wind = .245f;
            boss.comet = true;
            boss.strike = g.hero.p;
            boss.hp = boss.maxhp * .42f;
            g.target = int(g.enemies.size()) - 1;
        }
    }
    if (i == 24 || i == 26 || i == 28)
        path = string("Saved/Validation/") + (i == 24 ? "market" : i == 26 ? "mill" : "comet") + ".ppm";
    if (i >= 29 && i <= 34) {
        int job = (i - 29) / 2;
        if (i % 2) {
            g.hero.job = job;
            g.resetCombat();
            g.hero.p = land(72, 62);
            g.health = float(g.maxHP());
            g.resetParty();
            auto &e = g.enemies.back();
            e.wind = 0;
            e.cd = 3;
            e.recoil = 0;
            e.p = e.home;
            g.mana = 100;
            g.cd[2] = g.attack = g.evade = 0;
            g.numbers.clear();
            g.effects.clear();
            g.cast(2);
            for (int n = 0; n < 21; n++)
                g.tick(1.f / 60, {});
        } else
            path = format("Saved/Validation/skill{}.ppm", job);
    }
    if (i >= 35 && i <= 46) {
        int s = (i - 35) / 2;
        if (i % 2) {
            g.dismiss();
            g.riding = false;
            g.glide = false;
            g.grounded = true;
            g.hero = Profile{};
            g.resetCombat();
            g.target = -1;
            g.rest = 0;
            g.health = float(g.maxHP());
            g.attack = 0;
            g.effects.clear();
            g.numbers.clear();
            g.toastTime = 0;
            g.yaw = g.face = 0;
            g.pitch = .14f;
            g.zoom = 5.9f;
            if (s == 0) {
                g.hero.p = land(-1, 5);
                g.interact();
            } else if (s < 4) {
                g.hero.delivery = s - 1;
                g.hero.p = g.nav.snap(g.world, g.contact().p + V{s == 1 ? -2.f : 2.f, 0, .55f});
                Controls in;
                in.trade = true;
                g.tick(.016f, in);
                check(g.merchant && g.dialog, "Cannot start delivery dialog");
            } else {
                g.hero.p = land(.36f, 14.8f);
                g.hero.tracking = true;
                g.hero.quest = 3;
                g.yaw = g.face = .97f;
                g.resetParty();
            }
            g.talkTime = .68f;
        }
        if (s == 5)
            ui.mode = Mode::Map;
        if (!(i % 2))
            path = "Saved/Validation/" +
                   string(array<const char *, 6>{"yuri", "baker", "miller", "cook", "vendor", "delivery"}[s]) +
                   ".ppm";
    }
    if (i == 47) {
        g.dismiss();
        g.hero.delivery = 3;
        g.hero.tracking = false;
        g.hero.p = land(-4, 81);
        g.hero.quest = 16;
        g.yaw = g.face = 0;
        g.pitch = -.49f;
        g.zoom = 8;
        g.celebrate();
        g.festival.age = 4.74f;
        g.resetParty();
    }
    if (i == 48)
        path = "Saved/Validation/festival.ppm";
    if (i == 49) {
        g.hero.p = land(0, 2);
        g.festival.age = 8.82f;
        g.zoom = 6.2f;
        g.resetParty();
    }
    if (i == 50)
        path = "Saved/Validation/lights.ppm";
    if (i == 51) {
        g.festival = {};
        g.hero.bread = 3;
        ui.mode = Mode::Bag;
        path = "Saved/Validation/bread.ppm";
    }
    if (i == 52 || i == 53) {
        ui.mode = Mode::Create;
        g.hero = Profile{};
        g.hero.job = i - 51;
        g.hero.dye = i == 52 ? 3 : 2;
        g.hero.race = i == 52 ? 1 : 4;
        path = i == 52 ? "Saved/Validation/mage.ppm" : "Saved/Validation/archer.ppm";
        return;
    }
    if (i == 54 || i == 55 || i == 56 || i == 57) {
        g.hero = Profile{};
        g.hero.job = i == 54 ? 2 : i == 55 ? 0 : 1;
        g.hero.dye = i == 54 ? 2 : 0;
        g.hero.quest = 12;
        g.hero.formation = 2;
        g.hero.p = land(72, i == 54 ? 55.f : i == 55 ? 65.86f : 65.f);
        g.health = float(g.maxHP());
        g.resetCombat();
        g.resetParty();
        g.effects.clear();
        g.numbers.clear();
        g.attack = g.evade = g.dodge = g.cd[0] = 0;
        g.enemies.back() = Enemy(land(72, 69), 2);
        auto &boss = g.enemies.back();
        boss.cd = 6;
        g.pitch = .18f;
        g.yaw = i == 54 ? 1.11f : i == 55 ? .61f : 0;
        g.face = 0;
        g.zoom = i == 54 ? 3.58f : i == 55 ? 5.76f : 8.5f;
        g.target = int(g.enemies.size()) - 1;
        ui.view.boom = -1;
        if (i <= 55) {
            g.cast(0);
            for (int j = 0; j < (i == 54 ? 6 : 10); j++)
                g.tick(1.f / 60, {});
        } else if (i == 56) {
            boss.wind = .15f;
            boss.strike = boss.p;
            Controls c;
            c.dash = true;
            g.tick(1.f / 60, c);
            for (int j = 0; j < 13; j++)
                g.tick(1.f / 60, {});
        } else {
            for (int j = 0; j < 3; j++) {
                g.cast(0);
                for (int k = 0; k < (j == 2 ? 13 : 34); k++)
                    g.tick(1.f / 60, {});
            }
        }
        path = string("Saved/Validation/") + array<const char *, 4>{"draw", "sweep", "parry", "chain"}[i - 54] +
               ".ppm";
        return;
    }
    if (i == 58) {
        g.resetCombat();
        g.hero = Profile{};
        g.yaw = g.face = 0;
        g.attack = g.shake = g.evade = 0;
        g.target = -1;
    }
    if (i >= 2)
        g.tick(.016f, {});
}
void testSlots(ostream &report) {
    Adventure saves;
    saves.testing = true;
    for (int n = 0; n < 3; n++) {
        saves.hero.job = n;
        saves.hero.coins = 12 + n;
        saves.file = saves.slotFile(n, true);
        saves.save();
        check(saves.saved, "Save slot");
    }
    check(saves.slotFile(0) == fs::path("Saved/Journey.json"), "Legacy path");
    saves.file = saves.slotFile(1, true);
    saves.hero.coins = 123;
    saves.hero.job = 1;
    saves.save();
    for (int n = 0; n < 3; n++) {
        saves.file = saves.slotFile(n, true);
        check(saves.load() && saves.hero.job == n && saves.hero.coins == (n == 1 ? 123 : 12 + n),
              "Slot independence");
    }
    report << "PASS · independent slots and original save path" << endl;
}
int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, wchar_t *cmd, int) {
    const wchar_t *testJob = wcsstr(cmd, L"--test-film=");
    const wchar_t *job = testJob ? testJob : wcsstr(cmd, L"--film=");
    bool demo = wcsstr(cmd, L"--director") != nullptr;
    bool harbor = wcsstr(cmd, L"--harbor") != nullptr;
    bool filming = job || demo || harbor;
    string base = harbor ? "Saved/Validation/Harbor" : "Saved/Validation/Director";
    if (job) {
        wstring token = job + (testJob ? 12 : 7);
        if (token.empty() || token.size() > 32 || token.find_first_not_of(L"0123456789") != wstring::npos)
            return 1;
        base = testJob ? "Saved/Validation/Films/" : "Saved/Films/";
        for (wchar_t c : token)
            base.push_back(static_cast<char>(c));
    }
    bool weatherReel = wcsstr(cmd, L"--weather") != nullptr;
    bool gardenReel = wcsstr(cmd, L"--garden") != nullptr;
    bool winterReel = wcsstr(cmd, L"--winter") != nullptr;
    bool scenery = winterReel || gardenReel || weatherReel || wcsstr(cmd, L"--scenery") != nullptr;
    bool combat = wcsstr(cmd, L"--combat") != nullptr;
    bool song = !combat && wcsstr(cmd, L"--song") != nullptr;
    SongTour tour;
    bool portraits = !song && !combat && wcsstr(cmd, L"--portraits") != nullptr;
    bool reel = filming || scenery || portraits || song || combat || wcsstr(cmd, L"--reel") != nullptr;
    int captureFrames = gardenReel  ? LandscapeTour::gardenFrames
                        : scenery   ? LandscapeTour::frames
                        : portraits ? portraitFrames
                        : song      ? SongTour::frames
                        : combat    ? duelFrames
                                    : reelFrames;
    bool soak = !reel && wcsstr(cmd, L"--soak") != nullptr;
    bool gardenSoak = soak && wcsstr(cmd, L"--soak-garden") != nullptr;
    bool winterSoak = soak && wcsstr(cmd, L"--soak-winter") != nullptr;
    bool scenerySoak = winterSoak || gardenSoak || (soak && wcsstr(cmd, L"--soak-scenery") != nullptr);
    int tourFrames = (gardenReel || gardenSoak) ? LandscapeTour::gardenFrames : LandscapeTour::frames;
    bool validate = !reel && !soak && wcsstr(cmd, L"--test") != nullptr;
    bool test = reel || soak || validate;
    try {
        wchar_t file[MAX_PATH];
        GetModuleFileNameW(nullptr, file, MAX_PATH);
        fs::current_path(fs::path(file).parent_path());
        if (job && (fs::exists(base + ".mp4") || fs::exists(base + ".part.mp4")))
            return 2;
        fs::create_directories("Saved/Validation");
        ofstream rainTrack;
        if (weatherReel)
            rainTrack.open("Saved/Validation/WeatherLevels.txt");
        if (reel && !filming)
            ofstream(winterReel    ? "Saved/Validation/WinterReel.ppm"
                     : gardenReel  ? "Saved/Validation/GardenReel.ppm"
                     : weatherReel ? "Saved/Validation/WeatherReel.ppm"
                     : scenery     ? "Saved/Validation/SceneryReel.ppm"
                     : portraits   ? "Saved/Validation/PortraitReel.ppm"
                     : song        ? "Saved/Validation/SongReel.ppm"
                     : combat      ? "Saved/Validation/CombatReel.ppm"
                                   : "Saved/Validation/Reel.ppm",
                     ios::binary | ios::trunc);
        ofstream report(filming       ? base + ".log"
                        : winterReel  ? "Saved/Validation/winter.log"
                        : winterSoak  ? "Saved/Validation/winter-soak.log"
                        : gardenReel  ? "Saved/Validation/garden.log"
                        : gardenSoak  ? "Saved/Validation/garden-soak.log"
                        : weatherReel ? "Saved/Validation/weather.log"
                        : scenerySoak ? "Saved/Validation/scenery-soak.log"
                        : soak        ? "Saved/Validation/soak.log"
                        : scenery     ? "Saved/Validation/scenery.log"
                        : portraits   ? "Saved/Validation/portraits.log"
                        : song        ? "Saved/Validation/song.log"
                        : combat      ? "Saved/Validation/combat.log"
                        : reel        ? "Saved/Validation/reel.log"
                        : test        ? "Saved/Validation/test.log"
                                      : "Saved/runtime.log");
        SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
        WNDCLASSW wc{};
        wc.hInstance = instance;
        wc.lpfnWndProc = process;
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.lpszClassName = L"MofuraStarfall";
        check(RegisterClassW(&wc) != 0, "Window class");
        unsigned w = test ? 1600 : min(1680, GetSystemMetrics(SM_CXSCREEN) - 88),
                 h = test ? 900 : min(int(w * 9 / 16), GetSystemMetrics(SM_CYSCREEN) - 127);
        RECT rect{0, 0, LONG(w), LONG(h)};
        AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, false);
        HWND wnd = CreateWindowW(wc.lpszClassName, L"STARFALL   |   바람의 서약     ·     Mofura2",
                                 WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, rect.right - rect.left,
                                 rect.bottom - rect.top, nullptr, nullptr, instance, nullptr);
        check(wnd != nullptr, "Window");
        {
            Meshes meshes;
            Adventure g;
            g.testing = test;
            meshes.load();
            g.world.shape(meshes);
            Weather::build(meshes);
            g.garden.build(meshes, g.world);
            g.init();
            report << "Mofura2 D3D12 · vertices " << meshes.data.size() << ", props " << g.world.props.size()
                   << endl;
            if (validate) {
                LandscapeTour film;
                for (int frame = 0; frame < LandscapeTour::gardenFrames; frame++) {
                    film.seek(frame, false, true);
                    auto p = film.position(film.current(), film.progress());
                    check(p.y > max(0.f, field(p.x, p.z)) + .28f && !g.world.blocked(p, .18f),
                          format("Garden camera obstacle at frame {} ({:.2f}, {:.2f}, {:.2f})", frame, p.x, p.y,
                                 p.z));
                }
                report << "PASS · 840 garden camera positions" << endl;
                for (int frame = 0; frame < LandscapeTour::frames; frame++) {
                    film.seek(frame, false, false, true);
                    auto p = film.position(film.current(), film.progress());
                    check(p.y > max(0.f, field(p.x, p.z)) + .28f && !g.world.blocked(p, .18f),
                          format("Winter camera obstacle at frame {} ({:.2f}, {:.2f}, {:.2f})", frame, p.x, p.y,
                                 p.z));
                }
                report << "PASS · 1260 winter camera positions" << endl;
                verify(g, report);
                testSlots(report);
                verifyHalls(g, report);
                verifyGarden(g, report);
                verifyWinter(g, report);
                verifyFlight(g, report);
                verifyDirector(g, report);
                verifyHarbor(g, report);
                verifyPortraits(report);
            }
            if (reel && !filming)
                g.sound.score.open(winterReel    ? "Saved/Validation/WinterScore.txt"
                                   : gardenReel  ? "Saved/Validation/GardenScore.txt"
                                   : weatherReel ? "Saved/Validation/WeatherScore.txt"
                                   : scenery     ? "Saved/Validation/SceneryScore.txt"
                                   : portraits   ? "Saved/Validation/PortraitScore.txt"
                                   : song        ? "Saved/Validation/SongScore.txt"
                                   : combat      ? "Saved/Validation/CombatScore.txt"
                                                 : "Saved/Validation/Score.txt");
            star::Renderer r;
            r.init(wnd, w, h, meshes);
            g.sound.init(test);
            if (validate) {
                Mofura::XAudio2AudioDevice testDevice;
                if (testDevice.Initialize()) {
                    auto voice = testDevice.Play(g.sound.clips.at("haven"), {0, 1, true});
                    check(voice && testDevice.IsPlaying(voice), "Audio voice");
                    testDevice.Stop(voice);
                    report << "PASS · " << g.sound.clips.size() << " WAV files, XAudio2 voice playback (silent)"
                           << endl;
                } else
                    report << "SKIP · XAudio2 unavailable. " << g.sound.clips.size() << " WAV files decoded."
                           << endl;
            }
            View view{g, meshes};
            Interface ui{g, view};
            ui.init();
            ui.scenery.director.testExport = validate && wcsstr(cmd, L"--test-export");
            cinema::Movie movie;
            if (filming) {
                cinema::Sequence sequence;
                if (job) {
                    check(sequence.load(base + ".json", g.world, true) && sequence.count() > 0,
                          "Invalid camera sequence");
                } else
                    sequence = harbor ? cinema::Sequence::airship(wcsstr(cmd, L"--harbor-snow") != nullptr)
                                      : cinema::example(g.world);
                ui.scenery.begin(true);
                ui.scenery.director.start(sequence);
                captureFrames = sequence.length() * cinema::Movie::fps;
                movie.begin(base + ".mp4", captureFrames);
                report << "Encoding " << captureFrames << " frames" << endl;
            }
            if (test) {
                ui.hasSave = false;
                g.testing = true;
            }
            if (validate)
                report << "Renderer tests started" << endl;
            if (!test && !g.sound.device.IsInitialized())
                report << "Audio device unavailable" << endl;
            if (!test)
                ShowWindow(wnd, SW_SHOW);
            auto then = chrono::steady_clock::now();
            auto start = then;
            double cpu = 0;
            json sceneryBefore;
            V positionBefore;
            float clockBefore = 0;
            unsigned mirrorsBefore = 0;
            for (int i = 0; !ui.quit && !closing; i++) {
                MSG msg{};
                while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
                    TranslateMessage(&msg);
                    DispatchMessageW(&msg);
                }
                if (closing)
                    break;
                bool soakSong = soak && !scenerySoak && i >= 3 * reelFrames;
                int subframe = soakSong ? i - 3 * reelFrames : i;
                int half =
                    scenerySoak ? LandscapeTour::framesPerShot : (soakSong ? SongTour::frames : reelFrames) / 2;
                if (soak && subframe % half == 0) {
                    unsigned stage = (subframe / half) % 2;
                    RECT target{0, 0, stage ? 1280 : 1600, stage ? 720 : 900};
                    AdjustWindowRect(&target, WS_OVERLAPPEDWINDOW, false);
                    check(SetWindowPos(wnd, nullptr, 0, 0, target.right - target.left, target.bottom - target.top,
                                       SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE) != 0,
                          "Resize test");
                }
                GetClientRect(wnd, &rect);
                if (!test && (IsIconic(wnd) || rect.right < 2 || rect.bottom < 2)) {
                    Sleep(40);
                    continue;
                }
                r.resize(rect.right, rect.bottom);
                auto now = chrono::steady_clock::now();
                if ((!test || soak) && i > 0 && now - then < chrono::milliseconds(8)) {
                    this_thread::sleep_until(then + chrono::milliseconds(8));
                    now = chrono::steady_clock::now();
                }
                float dt = min(.065f, chrono::duration<float>(now - then).count());
                then = now;
                ImGui_ImplDX12_NewFrame();
                ImGui_ImplWin32_NewFrame();
                // Exercise the input layer in the hidden test window without desktop input.
                if (validate && i >= 68) {
                    auto &io = ImGui::GetIO();
                    if (i == 68) {
                        ui.mode = Mode::Create;
                        g.hero = Profile{};
                        g.yaw = 0;
                        g.dismiss();
                    }
                    if (i == 69) {
                        io.AddMousePosEvent(800, 794);
                        io.AddMouseButtonEvent(0, true);
                    }
                    if (i == 70)
                        io.AddMouseButtonEvent(0, false);
                    if (i == 71)
                        io.AddKeyEvent(ImGuiKey_W, true);
                    if (i == 74)
                        io.AddKeyEvent(ImGuiKey_W, false);
                    if (i == 75)
                        io.AddKeyEvent(ImGuiKey_H, true);
                    if (i == 76)
                        io.AddKeyEvent(ImGuiKey_H, false);
                    if (i == 77)
                        io.AddKeyEvent(ImGuiKey_Escape, true);
                    if (i == 78)
                        io.AddKeyEvent(ImGuiKey_Escape, false);
                    if (i == 80) {
                        g.hero.p = land(1.22f, 17);
                        g.hero.quest = 3;
                        g.hero.tracking = false;
                        g.resetParty();
                    }
                    if (i == 90)
                        g.hero.quest = 16;
                    if (i >= 80 && i < 94) {
                        ImGuiKey k = array<ImGuiKey, 7>{ImGuiKey_V,  ImGuiKey_E,  ImGuiKey_E, ImGuiKey_G,
                                                        ImGuiKey_F8, ImGuiKey_F9, ImGuiKey_F8}[(i - 80) / 2];
                        io.AddKeyEvent(k, i % 2 == 0);
                    }
                    if (i == 94) {
                        ui.mode = Mode::Create;
                        g.hero = Profile{};
                        g.target = -1;
                        g.festival = {};
                    }
                    if (i == 95 || i == 96 || i == 102 || i == 103)
                        io.AddKeyEvent(ImGuiKey_F6, i == 95 || i == 102);
                    if (i == 97 || i == 98) {
                        io.AddMousePosEvent(1003, 834);
                        io.AddMouseButtonEvent(0, i == 97);
                    }
                    if (i == 99 || i == 100 || i == 113 || i == 114)
                        io.AddKeyEvent(ImGuiKey_Escape, i == 99 || i == 113);
                    if (i == 104 || i == 105 || i == 107 || i == 108)
                        io.AddKeyEvent(ImGuiKey_H, i == 104 || i == 107);
                    if (i == 110)
                        g.health = 0;
                    if (i == 115) {
                        ui.mode = Mode::Game;
                        g.file = "Saved/Validation/HallKeys.json";
                        g.hero = Profile{};
                        g.hero.job = 2;
                        g.hero.dye = 2;
                        g.hero.p = entrance(Hall::Inn);
                        g.yaw = -1.21f;
                        g.resetParty();
                    }
                    if (i == 124) {
                        g.hero.p = entrance(Hall::Observatory);
                        g.yaw = 0;
                        g.resetParty();
                    }
                    if (i == 116 || i == 117 || i == 122 || i == 123 || i == 125 || i == 126 || i == 145 ||
                        i == 146)
                        io.AddKeyEvent(ImGuiKey_J, i == 116 || i == 122 || i == 125 || i == 145);
                    if (i == 118)
                        g.room.at.z = 4.19f;
                    if (i == 127)
                        g.room.at.z = -1.11f;
                    if (i == 119 || i == 120 || i == 128 || i == 129)
                        io.AddKeyEvent(ImGuiKey_F, i == 119 || i == 128);
                    if (i == 121 || i == 130)
                        for (int n = 0; n < 89; n++)
                            g.tick(1.f / 30, {});
                    if (i == 131 || i == 132) {
                        io.AddMousePosEvent(629, 788);
                        io.AddMouseButtonEvent(0, i == 131);
                    }
                    if (i >= 133 && i <= 140) {
                        int k = melody[1 + (i - 133) / 2];
                        io.AddKeyEvent(ImGuiKey(ImGuiKey_1 + k - 1), (i % 2) == 1);
                    }
                    if (i == 141)
                        for (int n = 0; n < 89; n++)
                            g.tick(1.f / 30, {});
                    if (i == 143 || i == 144 || i == 147 || i == 148)
                        io.AddKeyEvent(ImGuiKey_K, i == 143 || i == 147);
                    if (i == 171) {
                        ui.mode = Mode::Create;
                        g.hero = Profile{};
                        g.clock = 1.47f;
                    }
                    if (i == 149 || i == 150 || i == 165 || i == 166 || i == 171 || i == 172)
                        io.AddKeyEvent(ImGuiKey_F2, i % 2 == 1);
                    if ((i >= 151 && i <= 158) || i == 167 || i == 168) {
                        int k = i >= 167 ? 4 : (i - 151) / 2;
                        auto loc =
                            array<ImVec2, 5>{{{227, 454}, {262, 627}, {1452, 297}, {1370, 428}, {231, 298}}}[k];
                        io.AddMousePosEvent(loc.x, loc.y);
                        io.AddMouseButtonEvent(0, i % 2 == 1);
                    }
                    if (i == 159 || i == 160)
                        io.AddKeyEvent(ImGuiKey_2, i == 159);
                    if (i == 161 || i == 162)
                        io.AddKeyEvent(ImGuiKey_F12, i == 161);
                    if (i == 163 || i == 164)
                        io.AddKeyEvent(ImGuiKey_Enter, i == 163);
                    if (i == 169 || i == 170 || i == 199 || i == 200)
                        io.AddKeyEvent(ImGuiKey_Escape, i % 2 == 1);
                    if (i == 195 || i == 196)
                        io.AddKeyEvent(ImGuiKey_R, i == 195);
                    if (i == 197 || i == 198)
                        io.AddKeyEvent(ImGuiKey_F8, i == 197);
                    if (i == 201) {
                        ui.mode = Mode::Game;
                        g.clock = 3.5f;
                        g.resetParty();
                    }
                    if (i == 201 || i == 202 || i == 211 || i == 212)
                        io.AddKeyEvent(ImGuiKey_P, i % 2 == 1);
                    if (i >= 203 && i <= 210)
                        io.AddKeyEvent(ImGuiKey(ImGuiKey_1 + (i - 203) / 2), i % 2 == 1);
                    if (i == 213) {
                        Profile p;
                        p.name = "은하";
                        p.race = 4;
                        p.job = 1;
                        p.dye = 3;
                        p.quest = 12;
                        p.coins = 340;
                        p.xp = 912;
                        p.delivery = 3;
                        p.song = 2;
                        p.whale = true;
                        p.mount = 3;
                        p.style = {1, 4, 3, true};
                        json record = p;
                        record["location"] = {67.0, 62.0};
                        record["version"] = 1;
                        record["extra"] = "preserve";
                        g.file = g.slotFile(2, true);
                        check(g.writeRecord(record), "Prepare saved character");
                        g.hero = Profile{};
                        g.hero.dye = 2;
                        g.clock = 2.06f;
                        ui.readSlots(true);
                        ui.selectSlot(2);
                    }
                    if (i >= 215 && i <= 220) {
                        auto key = array<ImGuiKey, 3>{ImGuiKey_1, ImGuiKey_3, ImGuiKey_F2}[(i - 215) / 2];
                        io.AddKeyEvent(key, i % 2 == 1);
                    }
                    if (i == 221 || i == 222) {
                        io.AddMousePosEvent(227, 454);
                        io.AddMouseButtonEvent(0, i == 221);
                    }
                    if (i >= 223 && i <= 232) {
                        auto key = array<ImGuiKey, 5>{ImGuiKey_Enter, ImGuiKey_F3, ImGuiKey_F3, ImGuiKey_F6,
                                                      ImGuiKey_Escape}[(i - 223) / 2];
                        io.AddKeyEvent(key, i % 2 == 1);
                    }
                    if (i == 233 || i == 234) {
                        io.AddMousePosEvent(800, 650);
                        io.AddMouseButtonEvent(0, i == 233);
                    }
                    if (i == 235 || i == 236) {
                        io.AddMousePosEvent(209, 480);
                        io.AddMouseButtonEvent(0, i == 235);
                    }
                    if (i >= 237 && i <= 240)
                        io.AddKeyEvent(i < 239 ? ImGuiKey_3 : ImGuiKey_Enter, i % 2 == 1);
                    if (i == 241) {
                        sceneryBefore = g.hero;
                        positionBefore = g.hero.p;
                        clockBefore = g.clock;
                        mirrorsBefore = r.reflectedFrames;
                    }
                    if (i >= 241 && i <= 250) {
                        auto button = array<ImGuiKey, 5>{ImGuiKey_F4, ImGuiKey_4, ImGuiKey_Space, ImGuiKey_F10,
                                                         ImGuiKey_F8}[(i - 241) / 2];
                        io.AddKeyEvent(button, i % 2 == 1);
                    }
                    if (i >= 251 && i <= 254)
                        io.AddKeyEvent(ImGuiKey_Tab, i % 2 == 1);
                    for (auto [frame, key] : array<pair<int, ImGuiKey>, 8>{{{423, ImGuiKey_F4},
                                                                            {425, ImGuiKey_7},
                                                                            {427, ImGuiKey_F5},
                                                                            {429, ImGuiKey_F7},
                                                                            {431, ImGuiKey_F7},
                                                                            {433, ImGuiKey_F7},
                                                                            {435, ImGuiKey_Escape},
                                                                            {437, ImGuiKey_F5}}})
                        if (i == frame || i == frame + 1)
                            io.AddKeyEvent(key, i == frame);
                    for (auto [frame, key] : array<pair<int, ImGuiKey>, 19>{{{514, ImGuiKey_F4},
                                                                             {516, ImGuiKey_C},
                                                                             {518, ImGuiKey_K},
                                                                             {520, ImGuiKey_UpArrow},
                                                                             {522, ImGuiKey_2},
                                                                             {524, ImGuiKey_K},
                                                                             {526, ImGuiKey_PageUp},
                                                                             {528, ImGuiKey_DownArrow},
                                                                             {530, ImGuiKey_X},
                                                                             {532, ImGuiKey_Backspace},
                                                                             {534, ImGuiKey_Z},
                                                                             {536, ImGuiKey_Enter},
                                                                             {538, ImGuiKey_Space},
                                                                             {540, ImGuiKey_RightArrow},
                                                                             {542, ImGuiKey_Enter},
                                                                             {544, ImGuiKey_L},
                                                                             {546, ImGuiKey_Escape},
                                                                             {548, ImGuiKey_C},
                                                                             {550, ImGuiKey_Escape}}})
                        if (i == frame || i == frame + 1)
                            io.AddKeyEvent(key, i == frame);
                    if (ui.scenery.director.testExport && (i == 547 || i == 548))
                        io.AddKeyEvent(ImGuiKey_F11, i == 547);
                    for (auto [frame, key] : array<pair<int, ImGuiKey>, 8>{{{552, ImGuiKey_F4},
                                                                            {554, ImGuiKey_8},
                                                                            {556, ImGuiKey_Space},
                                                                            {558, ImGuiKey_RightArrow},
                                                                            {578, ImGuiKey_F4},
                                                                            {580, ImGuiKey_M},
                                                                            {586, ImGuiKey_8},
                                                                            {594, ImGuiKey_F4}}})
                        if (i == frame || i == frame + 1)
                            io.AddKeyEvent(key, i == frame);
                    if (i == 580)
                        g.hero.quest = 8;
                    if (i == 582 || i == 583) {
                        io.AddMousePosEvent(1104, 512);
                        io.AddMouseButtonEvent(0, i == 582);
                    }
                    if (i == 440 || i == 514 || i == 552 || i == 586) {
                        positionBefore = g.hero.p;
                        clockBefore = g.clock;
                        sceneryBefore = g.hero;
                    }
                    for (auto [frame, key] : array<pair<int, ImGuiKey>, 6>{{{440, ImGuiKey_F4},
                                                                            {442, ImGuiKey_5},
                                                                            {484, ImGuiKey_F5},
                                                                            {490, ImGuiKey_F8},
                                                                            {510, ImGuiKey_Space},
                                                                            {512, ImGuiKey_Escape}}})
                        if (i == frame || i == frame + 1)
                            io.AddKeyEvent(key, i == frame);
                    if (i == 444 || i == 482) {
                        io.AddKeyEvent(ImGuiKey_E, i == 444);
                        io.AddKeyEvent(ImGuiKey_W, i == 444);
                    }
                    if (i == 339) {
                        g.travel(land(0, 0));
                        g.yaw = 0;
                        view.boom = -1;
                    }
                    for (auto [frame, key] : array<pair<int, ImGuiKey>, 8>{{{339, ImGuiKey_F5},
                                                                            {390, ImGuiKey_F7},
                                                                            {392, ImGuiKey_F7},
                                                                            {394, ImGuiKey_F4},
                                                                            {396, ImGuiKey_F5},
                                                                            {417, ImGuiKey_Escape},
                                                                            {419, ImGuiKey_F5},
                                                                            {421, ImGuiKey_F7}}})
                        if (i == frame || i == frame + 1)
                            io.AddKeyEvent(key, i == frame);
                    if (i == 340 || i == 388)
                        io.AddKeyEvent(ImGuiKey_W, i == 340);
                    if (i == 335 || i == 336)
                        io.AddKeyEvent(ImGuiKey_M, i == 335);
                    if (i == 337 || i == 338) {
                        io.AddMousePosEvent(1105, 579);
                        io.AddMouseButtonEvent(0, i == 337);
                    }
                    if (i == 333 || i == 334)
                        io.AddKeyEvent(ImGuiKey_F, i == 333);
                    if (i == 269 || i == 270)
                        io.AddKeyEvent(ImGuiKey_Escape, i == 269);
                    for (auto [frame, key] : array<pair<int, ImGuiKey>, 14>{{{306, ImGuiKey_F4},
                                                                             {308, ImGuiKey_7},
                                                                             {322, ImGuiKey_Escape},
                                                                             {324, ImGuiKey_U},
                                                                             {326, ImGuiKey_M},
                                                                             {328, ImGuiKey_Escape},
                                                                             {271, ImGuiKey_F7},
                                                                             {273, ImGuiKey_F7},
                                                                             {276, ImGuiKey_F4},
                                                                             {278, ImGuiKey_F7},
                                                                             {280, ImGuiKey_F7},
                                                                             {300, ImGuiKey_Escape},
                                                                             {302, ImGuiKey_F7},
                                                                             {304, ImGuiKey_F7}}})
                        if (i == frame || i == frame + 1)
                            io.AddKeyEvent(key, i == frame);
                    if (i >= 174 && i < 194) {
                        int k = i - 174;
                        view.cleanPortrait = true;
                        g.hero.race = k / 4;
                        g.hero.body = k % 2;
                        g.hero.job = k % 3;
                        view.preview = {k % 4, -1, k % 6, k % 4 != 2};
                        view.turntable = (k % 4 == 1 ? .44f : k % 4 == 2 ? -.59f : -.083f);
                        view.mood = k % 4;
                    }
                }
                ImGui::NewFrame();
                string capture;
                if (filming) {
                    ui.scenery.director.playhead = i / 30.f;
                    capture = "film";
                } else if (scenery || scenerySoak) {
                    if (!i)
                        ui.scenery.begin(true);
                    ui.scenery.seek(i % tourFrames, weatherReel || (scenerySoak && !gardenSoak && !winterSoak),
                                    gardenReel || gardenSoak, winterReel || winterSoak);
                    if (weatherReel)
                        rainTrack << ui.scenery.weather.level.y << "\n";
                    g.sound.recordAt = i / 30.f;
                    if (scenery)
                        capture = winterReel    ? "Saved/Validation/WinterReel.ppm"
                                  : gardenReel  ? "Saved/Validation/GardenReel.ppm"
                                  : weatherReel ? "Saved/Validation/WeatherReel.ppm"
                                                : "Saved/Validation/SceneryReel.ppm";
                    if (i % LandscapeTour::framesPerShot == 0)
                        report << "Scene " << ui.scenery.index + 1 << " · " << ui.scenery.current().place << endl;
                } else if (portraits)
                    portraitShowcase(ui, i, capture, report);
                else if (song || soakSong) {
                    int shot = subframe % SongTour::frames;
                    if (shot == 0) {
                        ui.mode = Mode::Game;
                        view.photo = false;
                        view.boom = -1;
                        g.hero = Profile{};
                        g.setTrial(false);
                        g.clock = 0;
                        g.nextSong = 1.54f;
                        g.town.build(g.world, g.nav);
                        g.hero.job = 2;
                        g.hero.dye = 2;
                        g.health = float(g.maxHP());
                        g.resetParty();
                    }
                    if (song)
                        capture = "Saved/Validation/SongReel.ppm";
                    tour.frame(g, shot, report);
                } else if (combat)
                    duelShowcase(ui, i, capture, report);
                else if (reel || soak) {
                    showcase(ui, i % reelFrames, capture);
                    if (soak)
                        capture.clear();
                } else if (test && i < 68)
                    sample(ui, i, capture);
                else if (test)
                    update(ui, 1.f / 60);
                else if (GetForegroundWindow() == wnd) {
                    update(ui, dt);
                    if (key(ImGuiKey_F12))
                        capture = format("Saved/{}-{}.png",
                                         ui.scenery.active ? "Landscape"
                                         : view.dressing   ? "Portrait"
                                                           : "Photo",
                                         GetTickCount64());
                }
                if (validate && i == 98)
                    capture = "Saved/Validation/trial.ppm";
                if (validate && i == 106)
                    capture = "Saved/Validation/trial-help.ppm";
                if (validate && i == 112)
                    capture = "Saved/Validation/results.ppm";
                if (validate && i >= 115) {
                    for (auto [f, image] : array<pair<int, string>, 9>{{{115, "inn-outer"},
                                                                        {117, "tavern"},
                                                                        {118, "hearth"},
                                                                        {120, "hearthSong"},
                                                                        {124, "tower-outer"},
                                                                        {126, "rotunda"},
                                                                        {130, "chimes"},
                                                                        {141, "whale"},
                                                                        {148, "whale-outside"}}})
                        if (i == f)
                            capture = "Saved/Validation/" + image + ".ppm";
                }
                if (validate && i >= 149) {
                    if (i == 150)
                        capture = "Saved/Validation/closet.ppm";
                    if (i == 160)
                        capture = "Saved/Validation/styled.ppm";
                    if (i == 161)
                        capture = "Saved/Validation/Portrait.png";
                    if (i >= 174 && i < 194)
                        capture = format("Saved/Validation/face-{:02}.ppm", i - 174);
                    if (i == 214)
                        capture = "Saved/Validation/records.ppm";
                    if (i == 224)
                        capture = "Saved/Validation/restyled.ppm";
                    if (i == 243)
                        capture = "Saved/Validation/scenic-controls.ppm";
                    if (i >= 251 && i <= 268) {
                        if (i == 251 || i == 253)
                            check(ui.scenery.stormRoute == (i == 253), "Tab route switch");
                        int k = i - 251;
                        ui.scenery.seek((k / 3) * LandscapeTour::framesPerShot +
                                        array<int, 3>{0, 105, 209}[k % 3]);
                        capture = format("Saved/Validation/scenic-{:02}.ppm", k);
                    }
                }
                if (validate) {
                    if (i == 109 || i == 117)
                        ui.weather.level = {.42f, 1, 1};
                    if (i == 110 || i == 118)
                        ui.weather.level = {};
                    if (i == 109)
                        capture = "Saved/Validation/wet-trial.ppm";
                    if (i == 275) {
                        ui.weather.tick(2, g.sound);
                        capture = "Saved/Validation/wet-game.ppm";
                    }
                    if (i == 281) {
                        ui.scenery.weather.tick(2, g.sound, ui.scenery.phase);
                        capture = "Saved/Validation/wet-controls.ppm";
                    }
                    if (i >= 282 && i < 300) {
                        int k = i - 282;
                        ui.scenery.weather.kind = Weather::Auto;
                        ui.scenery.hidden = true;
                        ui.scenery.seek((k / 3) * LandscapeTour::framesPerShot + array<int, 3>{0, 105, 209}[k % 3],
                                        true);
                        capture = format("Saved/Validation/wet-{:02}.ppm", k);
                    }
                }
                if (validate) {
                    if (i == 555)
                        capture = "Saved/Validation/airship-controls.ppm";
                    if (i == 581)
                        capture = "Saved/Validation/airship-map.ppm";
                    if (i == 585)
                        capture = "Saved/Validation/airship-dock.ppm";
                    if ((i >= 560 && i < 578) || (i >= 588 && i < 594)) {
                        auto &s = ui.scenery;
                        s.hidden = true;
                        bool snow = i >= 588;
                        int shot = snow ? i - 588 : i - 560;
                        s.director.playhead =
                            snow ? shot * 6 + 2.75f : shot / 3 * 6 + array<float, 3>{.02f, 3.f, 5.94f}[shot % 3];
                        capture = format("Saved/Validation/airship-{}-{:02}.ppm", snow ? "snow" : "sun", shot);
                    }
                    if (i == 531)
                        capture = "Saved/Validation/director-editor.ppm";
                    if (i == 541)
                        capture = "Saved/Validation/director-play.ppm";
                    if (i == 489)
                        capture = "Saved/Validation/winter-flight.ppm";
                    if (i == 506)
                        capture = "Saved/Validation/winter-lookout.ppm";
                    if (i == 428 || i == 432 || i == 434) {
                        check(ui.scenery.active && ui.scenery.grove && ui.scenery.weather.winter,
                              "Winter garden selection");
                        ui.scenery.hidden = true;
                        ui.scenery.select(3);
                        ui.scenery.phase = 6.65f;
                        ui.scenery.weather.tick(2, g.sound, 27.65f, false);
                        capture = i == 428   ? "Saved/Validation/winter-orchard.ppm"
                                  : i == 432 ? "Saved/Validation/winter-blizzard.ppm"
                                             : "Saved/Validation/winter-clear.ppm";
                    }
                    if (i == 389)
                        capture = "Saved/Validation/winter-trail.ppm";
                    if (i == 397)
                        capture = "Saved/Validation/winter-controls.ppm";
                    if (i >= 398 && i <= 415) {
                        int k = i - 398;
                        ui.scenery.hidden = true;
                        ui.scenery.seek(k / 3 * LandscapeTour::framesPerShot + array<int, 3>{0, 105, 209}[k % 3],
                                        false, false, true);
                        capture = format("Saved/Validation/winter-{:02}.ppm", k);
                    }
                    if (i == 309) {
                        check(ui.scenery.grove && ui.scenery.active, "Garden course");
                        capture = "Saved/Validation/garden-controls.ppm";
                    }
                    if (i >= 310 && i < 322) {
                        int k = i - 310;
                        ui.scenery.hidden = true;
                        ui.scenery.seek(k / 3 * LandscapeTour::framesPerShot + array<int, 3>{0, 105, 209}[k % 3],
                                        false, true);
                        capture = format("Saved/Validation/garden-{:02}.ppm", k);
                    }
                    if (i == 330) {
                        g.travel(lunar::goal(0));
                        g.yaw = 0;
                        view.boom = -1;
                        g.toastTime = 0;
                    }
                    if (i == 332)
                        capture = "Saved/Validation/garden-action.ppm";
                    if (i == 325)
                        capture = "Saved/Validation/garden-guide.ppm";
                    if (i == 327)
                        capture = "Saved/Validation/garden-map.ppm";
                }
                if (ui.scenery.active)
                    ui.scenery.render(g, meshes, view.scene, float(r.w), float(r.h), !test);
                else {
                    view.camera(float(r.w), float(r.h), ui.mode == Mode::Create);
                    view.submit(ui.mode == Mode::Create);
                    if (ui.mode != Mode::Create)
                        g.garden.submit(view.scene, meshes, g.hero.mirrors, g.lunarMotion, g.hero.gardenGuide);
                }
                if (!ui.scenery.active && ui.mode != Mode::Create)
                    ui.weather.submit(view.scene, meshes, true);
                if (!ui.scenery.active && ui.mode != Mode::Create)
                    g.trailSnow.apply(view.scene);
                if (!test)
                    g.sound.precipitation(view.scene.weather.y, view.scene.winter.x > 0, view.scene.cloud.y);
                if (!test) {
                    auto &d = ui.scenery.director;
                    g.sound.airship(ui.scenery.active && d.preview && d.show.voyage,
                                    d.hold || GetForegroundWindow() != wnd, d.playhead);
                }
                if (filming || scenery || scenerySoak) {
                    auto eye = view.scene.pos();
                    check(eye.y > max(0.f, field(eye.x, eye.z)) + .28f && !g.world.blocked(eye, .18f),
                          format("Landscape crossing at frame {}", i));
                    for (auto &[name, b] : meshes.batches)
                        if (name != "wishlight" && !name.starts_with("fx"))
                            check(b.items.size() == b.scenery, format("Unexpected object {}", name));
                }
                ui.draw();
                ImGui::Render();
                if (i > 57)
                    cpu += chrono::duration<double>(chrono::steady_clock::now() - now).count();
                r.render(view.scene, meshes, capture);
                if (filming) {
                    movie.write(i, r.filmFrame, ui.scenery.director.current, g.sound,
                                ui.scenery.director.show.voyage);
                    if (i % 30 == 0)
                        report << i << " / " << captureFrames << endl;
                }
                if (capture.ends_with(".png")) {
                    if (test)
                        check(r.photoSaved, "PNG capture failed");
                    if (view.dressing) {
                        ui.portraitSaved = r.photoSaved;
                        ui.portraitNoticeUntil = view.studioTime + 2.4f;
                    } else if (!test)
                        g.say(r.photoSaved ? "사진을 Saved 폴더에 저장했습니다" : "사진 저장 실패");
                }
                if (validate && i == 57)
                    start = chrono::steady_clock::now();
                if (reel && i == captureFrames - 1) {
                    if (filming)
                        movie.finish(!job);
                    if (weatherReel)
                        check(r.shelterFrames == LandscapeTour::wetFrames(), "Rain coverage");
                    if (scenery)
                        report << "Reflected frames " << r.reflectedFrames << " · rain cover " << r.shelterFrames
                               << endl;
                    report << "PASS · " << captureFrames << " frames written" << endl;
                    break;
                }
                if (soak && (subframe + 1) % half == 0) {
                    bool compactSize = ((subframe + 1) / half) % 2 == 0;
                    check(r.w == (compactSize ? 1280 : 1600) && r.h == (compactSize ? 720 : 900),
                          "Back buffer dimensions");
                    PROCESS_MEMORY_COUNTERS_EX mem{};
                    check(GetProcessMemoryInfo(GetCurrentProcess(),
                                               reinterpret_cast<PROCESS_MEMORY_COUNTERS *>(&mem),
                                               sizeof(mem)) != 0,
                          "Process memory");
                    report << format("{} frames · {}x{} · {:.1f} MiB private · {:.1f} s", i + 1, r.w, r.h,
                                     mem.PrivateUsage / 1048576.,
                                     chrono::duration<double>(chrono::steady_clock::now() - start).count())
                           << endl;
                    if (scenerySoak && i + 1 == 3 * tourFrames) {
                        check(r.reflectedFrames >= LandscapeTour::framesPerShot * 6, "Missing water reflections");
                        check(r.shelterFrames == (winterSoak   ? 3 * tourFrames
                                                  : gardenSoak ? 0
                                                               : 3 * LandscapeTour::wetFrames()),
                              "Missing rain protection");
                        report << "Rain cover frames " << r.shelterFrames << endl;
                        report << (winterSoak   ? "PASS · 3 winter runs, 17 resizes, "
                                   : gardenSoak ? "PASS · 3 garden runs, 11 resizes, "
                                                : "PASS · 3 landscape runs, 17 resizes, ")
                               << r.reflectedFrames << " reflected frames" << endl;
                        break;
                    }
                    if (!scenerySoak && i + 1 == (reelFrames + SongTour::frames) * 3) {
                        report << "PASS · 6 complete runs, 11 resizes" << endl;
                        break;
                    }
                }
                if (validate && i >= 70) {
                    if (i == 70)
                        check(ui.mode == Mode::Game, "Start button");
                    if (i == 74)
                        check(g.hero.p.z > .1f, "Movement input");
                    if (i == 76)
                        check(ui.mode == Mode::Help, "Help overlay");
                    if (i == 79) {
                        check(ui.mode == Mode::Game, "Dismiss help");
                        report << "PASS · new game click, movement, help and escape" << endl;
                        ui.readSlots(true);
                        ui.mode = Mode::Create;
                        ui.selectSlot(1);
                        ui.enter(false);
                        check(ui.replace && ui.mode == Mode::Create, "Overwrite without confirmation");
                        ui.selectSlot(0);
                        check(!ui.replace && ui.hasSave, "Slot change should cancel overwrite");
                        ui.selectSlot(1);
                        ui.enter(true);
                        check(ui.mode == Mode::Game && g.hero.coins == 123 && g.hero.job == 1, "Resume slot two");
                        report << "PASS · overwrite confirmation and resume slot 2" << endl;
                    }
                    if (i == 81)
                        check(g.tracking(), "V tracking");
                    if (i == 83)
                        check(g.portrait() && g.merchant, "E open dialog");
                    if (i == 85)
                        check(g.hero.delivery == 1 && !g.dialog, "E delivery");
                    if (i == 87)
                        check(g.hero.formation == 1, "G order");
                    if (i == 89)
                        check(ui.hidden, "F8 hide HUD");
                    if (i == 91)
                        check(g.festival.active(), "F9 festival");
                    if (i == 93) {
                        check(!ui.hidden, "F8 restore HUD");
                        report << "PASS · delivery and tactics keyboard controls, F8 HUD and F9 festival" << endl;
                    }
                    if (i == 97)
                        check(g.trial.active && ui.mode == Mode::Game, "F6 enter practice");
                    if (i == 98)
                        check(g.hero.formation == 1 && !g.riding, "Practice command button");
                    if (i == 101)
                        check(ui.mode == Mode::Pause, "Practice pause");
                    if (i == 103)
                        check(ui.mode == Mode::Game && g.trial.time < .1f && g.hero.formation == 0,
                              "Practice retry");
                    if (i == 106)
                        check(ui.mode == Mode::Help && g.trial.time < .1f, "Practice help pauses time");
                    if (i == 109)
                        check(ui.mode == Mode::Game, "Resume practice");
                    if (i == 112)
                        check(g.trial.result == -1 && ui.mode == Mode::Pause, "Training results overlay");
                    if (i == 114) {
                        check(!g.trial.active && ui.mode == Mode::Create, "Return to character creation");
                        report << "PASS · F6 practice, click order, pause, retry, help, loss and back to "
                                  "character selection · 3 "
                                  "extra views"
                               << endl;
                    }
                    if (i == 117)
                        check(g.room.inn(), "J inn");
                    if (i == 121)
                        check(g.hero.song == 1 && g.hero.seeking, "F at hearth");
                    if (i == 123)
                        check(!g.room.inside(), "J leave");
                    if (i == 130)
                        check(g.room.playing && !g.room.listening(), "F enter instrument");
                    if (i == 132)
                        check(g.room.played == 1, "Mouse lyre");
                    if (i == 142)
                        check(g.hero.whale && g.hero.coins == 75, "Musical reward");
                    if (i == 144)
                        check(!g.hero.whale, "K hide whale");
                    if (i == 148) {
                        check(!g.room.inside() && g.hero.whale, "J leave observatory and K summon");
                        report << "PASS · J and F in two halls, click and keyboard melody, K companion · 9 extra "
                                  "views"
                               << endl;
                    }
                    if (i == 150)
                        check(view.dressing && ui.mode == Mode::Game, "F2 live dressing");
                    if (i == 160)
                        check(view.preview == Appearance{3, 6, 2, false} && view.mood == 1 &&
                                  g.hero.style == Appearance{},
                              "Preview isolated from save");
                    if (i == 161)
                        check(r.photoSaved && ui.portraitSaved && ui.portraitNoticeUntil > view.studioTime,
                              "Portrait export");
                    if (i == 164) {
                        Profile read;
                        check(!view.dressing && g.readProfile(g.file, read) &&
                                  read.style == Appearance{3, 6, 2, false} && read.whale && read.coins == 75,
                              "Applied style save");
                    }
                    if (i == 168)
                        check(view.preview.cut == 0 && g.hero.style.cut == 3, "Style draft");
                    if (i == 170)
                        check(!view.dressing && g.hero.style.cut == 3, "Cancel style");
                    if (i == 173)
                        check(view.dressing && ui.mode == Mode::Create, "Create appearance");
                    if (i == 196)
                        check(view.turntable == 0, "Return to front");
                    if (i == 198)
                        check(!view.cleanPortrait, "Restore preview HUD");
                    if (i == 200) {
                        check(!view.dressing && !ui.quit && ui.mode == Mode::Create, "Return to creation");
                        report << "PASS · F2 edit in play and creation, isolated preview, apply, cancel, F12 "
                                  "portrait, 20 race and cut pairs, 22 extra views"
                               << endl;
                    }
                    if (i >= 203 && i <= 210)
                        check(view.photo && view.mood == (i - 203) / 2 && g.clock == 3.5f && !g.attack,
                              "Photo pose input must leave simulation frozen");
                    if (i == 212) {
                        check(!view.photo && view.mood == 0 && g.clock > 3.5f, "Photo mode exit");
                        report << "PASS · P photo, four poses, frozen time and resume" << endl;
                        ui.mode = Mode::Create;
                    }
                    if (i == 214)
                        check(ui.reviewing && g.hero.whale && g.hero.style.cut == 1 && g.hero.quest == 12,
                              "Preview saved hero");
                    if (i == 216)
                        check(ui.reviewing && ui.selected == 0 && !g.hero.whale, "Preview first slot");
                    if (i == 222)
                        check(ui.reviewing && view.dressing && view.preview.cut == 3 && g.hero.style.cut == 1,
                              "Edit saved portrait");
                    if (i == 224) {
                        auto disk = json::parse(ifstream(g.slotFile(2, true)));
                        check(!view.dressing && ui.reviewing &&
                                  disk.at("style").get<Appearance>() == Appearance{3, 4, 3, true} &&
                                  disk.at("location") == json::array({67., 62.}) &&
                                  disk.at("extra") == "preserve" && disk.at("coins") == 340 &&
                                  disk.at("whale") == true,
                              "Appearance-only write");
                    }
                    if (i == 226)
                        check(!ui.reviewing && g.hero.dye == 2 && g.hero.quest == 0 && !g.hero.whale,
                              "Restore draft");
                    if (i == 228)
                        check(ui.reviewing && g.hero.style.cut == 3 && g.hero.quest == 12,
                              "Restore saved appearance");
                    if (i == 232)
                        check(g.trial.active && ui.mode == Mode::Pause, "Pause practice from a record");
                    if (i == 234)
                        check(ui.reviewing && !g.trial.active && ui.mode == Mode::Create && g.hero.coins == 340,
                              "Trial returned to record");
                    if (i == 236)
                        check(ui.selected == 1 && ui.reviewing && g.hero.coins == 123, "Click slot");
                    if (i == 240) {
                        check(ui.mode == Mode::Game && !ui.reviewing && g.hero.style.cut == 3 &&
                                  g.hero.coins == 340 && g.hero.whale,
                              "Resume selected character");
                        report << "PASS · saved hero preview, 1-3 and click, F2 appearance only, F3 draft, trial, "
                                  "resume · 2 extra views"
                               << endl;
                    }
                    if (i == 244)
                        check(ui.scenery.active && ui.scenery.index == 3, "F4 and view select");
                    if (i == 250)
                        check(ui.scenery.hidden && ui.scenery.paused && ui.scenery.light == 1,
                              "Landscape controls");
                    if (i >= 251 && i <= 268) {
                        auto eye = view.scene.pos();
                        check(eye.y > max(0.f, field(eye.x, eye.z)) + .3f && !g.world.blocked(eye, .21f),
                              format("Landscape camera blocked {}", i - 251));
                        for (auto &[name, b] : meshes.batches)
                            if (name != "wishlight" && !name.starts_with("fx"))
                                check(b.items.size() == b.scenery, format("Unexpected scenery geometry {}", name));
                    }
                    if (i == 269) {
                        check(!ui.scenery.active && ui.mode == Mode::Game && json(g.hero) == sceneryBefore &&
                                  (g.hero.p - positionBefore).length() == 0 && g.clock == clockBefore,
                              "Scenery state isolation");
                        check(r.reflectedFrames >= mirrorsBefore + 6, "Missing reflection passes");
                        report << "PASS · F4, six animated views, camera clearance, pause, lighting, HUD, exit, "
                                  "state isolation · 19 views"
                               << endl;
                    }
                    if (i == 109 || i == 275 || i == 281 || i == 300)
                        check(view.scene.weather.y > .99f && meshes.batches.at("fxRain").items.size() == 1,
                              "Rain batch");
                    if (i == 117)
                        check(!view.scene.weather.y && meshes.batches.at("fxRain").items.empty(),
                              "Indoor precipitation");
                    if (i == 271 || i == 273)
                        check(ui.weather.kind == (i == 271 ? Weather::Mist : Weather::Rain), "F7 in game");
                    if (i == 278 || i == 280)
                        check(ui.scenery.weather.kind == (i == 278 ? Weather::Mist : Weather::Rain),
                              "F7 in gallery");
                    if (i == 302)
                        check(ui.weather.kind == Weather::Clear, "F7 clear");
                    if (i == 305) {
                        check(ui.weather.kind == Weather::Auto && !ui.scenery.active, "Restore automatic weather");
                        Weather climate;
                        bool raining = false, dry = false;
                        for (int frame = 0; frame < 186 * 60; frame++) {
                            V old = climate.level;
                            climate.tick(1.f / 60, g.sound);
                            check((old - climate.level).length() < .002f, "Abrupt weather transition");
                            if (climate.level.y > .98f)
                                raining = true;
                            if (raining && climate.level.z < .001f)
                                dry = true;
                        }
                        check(raining && dry, "Full rainfall cycle");
                        report << "PASS · Tab route switch, full outdoor weather cycle, dry streets after rain"
                               << endl;
                        check(Weather::journey(52).x > .42f && Weather::journey(110).y > .99f &&
                                  Weather::journey(147).y == 0 && Weather::journey(147).z > .96f &&
                                  Weather::journey(184).length() == 0,
                              "Weather cycle");
                        report << "PASS · F7 cycle, independent tour and journey, dry interior, rain during "
                                  "combat, puddles after storm · 21 views"
                               << endl;
                    }
                    if (i == 329) {
                        check(ui.mode == Mode::Game && g.hero.gardenGuide && !ui.scenery.active,
                              "Garden navigation controls");
                    }
                    if (i == 334) {
                        check(g.hero.mirrors == 1, "F at mirror");
                        g.hero.mirrors = lunar::finish;
                        g.hero.gardenGuide = false;
                        g.travel(land(0, 0));
                    }
                    if (i == 338) {
                        check(ui.mode == Mode::Game && dist(g.hero.p, lunar::arrival) < .1f,
                              "Map garden destination");
                        report << "PASS · four garden shots, F4, 7, U, M, F, return and clicked garden waypoint"
                               << endl;
                    }
                    if (i == 389)
                        check(view.scene.winter.x > 0 && view.scene.winter.w >= 4 && g.trailSnow.active,
                              "Missing snow tracks");
                    if (i == 397)
                        check(ui.scenery.active && ui.scenery.weather.winter, "Winter F4 switch");
                    if (i >= 398 && i <= 415) {
                        check(view.scene.winter.x > 0 && view.scene.winter.w == 0 && !view.scene.weather.y,
                              "Tour snow isolation");
                        for (auto &[name, b] : meshes.batches)
                            if (name != "wishlight" && !name.starts_with("fx"))
                                check(b.items.size() == b.scenery, format("Unexpected winter object {}", name));
                    }
                    if (i == 418)
                        check(ui.weather.winter && ui.weather.kind == Weather::Rain && view.scene.winter.w > 0,
                              "Winter weather resume");
                    if (i == 422) {
                        check(!ui.weather.winter && !view.scene.winter.x && ui.weather.kind == Weather::Mist &&
                                  !g.trailSnow.active,
                              "F5 restore");
                        report << "PASS · F5 winter mode, walking snow prints, F7 switch, 6 scenes, weather "
                                  "resume and exit"
                               << endl;
                    }
                    if (i == 432 || i == 434) {
                        check(view.scene.winter.x > 0 && view.scene.winter.y == (i == 432 ? 1 : 0) &&
                                  meshes.batches.at("fxRain").items.size() == (i == 432 ? 1u : 0u),
                              "Heavy and clear winter weather");
                    }
                    if (i == 438) {
                        check(ui.mode == Mode::Game && ui.weather.winter, "Return to game after snowy orchard");
                        report << "PASS · F4, 7, F5, snowfall in grove, heavy snow, clear sky and return" << endl;
                    }
                    if (i == 480)
                        check(ui.scenery.flight.active && ui.scenery.paused && view.scene.pos().y > 11,
                              "Free flight movement");
                    if (i == 489)
                        check(ui.scenery.flight.active && ui.scenery.weather.winter && view.scene.pos().y > 11,
                              "Winter mode moved camera");
                    if (i == 511)
                        check(!ui.scenery.flight.active && !ui.scenery.paused, "Resume camera rail");
                    if (i == 512) {
                        check(!ui.scenery.active && ui.weather.winter && json(g.hero) == sceneryBefore &&
                                  dist(g.hero.p, positionBefore) < .001f && g.clock == clockBefore,
                              "Flight affected game state");
                        report << "PASS · F4, W+E free flight, F5 midair, HUD, resume, hero position, clock and "
                                  "profile unchanged"
                               << endl;
                    }
                    auto &editor = ui.scenery.director;
                    if (i == 519)
                        check(editor.seq.count() == 1, "Add first camera");
                    if (i == 525)
                        check(editor.seq.count() == 2, "Add second camera");
                    if (i == 531)
                        check(editor.selected == 0 && editor.seq.marks[0].cut && editor.seq.length() == 8,
                              "Recall, duration and cut");
                    if (i == 533)
                        check(editor.seq.count() == 1, "Delete mark");
                    if (i == 537)
                        check(editor.preview && editor.show.count() == 2, "Undo and preview");
                    if (i == 541)
                        check(editor.preview && editor.hold && editor.playhead >= 1, "Scrub preview");
                    if (i == 545)
                        check(editor.preview && editor.show.count() == 10 && editor.seq.count() == 2,
                              "Demo isolation");
                    if (i == 547 && editor.testExport) {
                        check(editor.worker != nullptr, "F11 background job");
                        report << "Export job " << editor.job << endl;
                    }
                    if (i == 550) {
                        cinema::Sequence persisted;
                        check(persisted.load(editor.path, g.world) &&
                                  json(persisted.marks) == json(editor.seq.marks),
                              "Persist edits");
                        check(!ui.scenery.active && !editor.preview && !editor.open && ui.weather.winter &&
                                  json(g.hero) == sceneryBefore && dist(g.hero.p, positionBefore) < .001f &&
                                  g.clock == clockBefore,
                              "Director changed game state");
                        report << "PASS · F4 C K, time, recall, cut, deletion, undo, preview, pause, seek, demo, "
                                  "save and exit"
                               << endl;
                    }
                    if (i == 555 || i == 587)
                        check(ui.scenery.active && editor.preview && editor.show.voyage &&
                                  editor.current.snow == (i == 587),
                              "Boarding or season");
                    if (i == 559)
                        check(editor.hold && editor.playhead >= 1.f, "Flight pause or seek");
                    if (i == 585)
                        check(ui.mode == Mode::Game && dist(g.hero.p, aerie::arrival) < .1f,
                              "Map teleport to port");
                    if (i == 578 || i == 594) {
                        check(!ui.scenery.active && g.clock == clockBefore && json(g.hero) == sceneryBefore &&
                                  ui.weather.winter && editor.seq.count() == 2,
                              "Flight changed journey or director");
                        report << "PASS · "
                               << (i == 578 ? "F4 + 8, pause, seek, 18 flight shots and return"
                                            : "M, port teleport, winter boarding, six winter shots, return")
                               << endl;
                        if (i == 594)
                            break;
                    }
                }
                if (validate && i == 67) {
                    report << "PASS · 32 views and PNG photo exported" << endl;
                    report << "CPU " << cpu << "s. 10 frames "
                           << chrono::duration<float>(chrono::steady_clock::now() - start).count() << "s" << endl;
                }
            }
            if (ui.mode != Mode::Create)
                g.save();
        }
        DestroyWindow(wnd);
        return 0;
    } catch (const exception &e) {
        ofstream(filming ? base + ".error.log" : "Saved/error.log") << e.what() << endl;
        if (!test)
            MessageBoxA(nullptr, e.what(), "Starfall", MB_OK | MB_ICONERROR);
        return 1;
    }
}
