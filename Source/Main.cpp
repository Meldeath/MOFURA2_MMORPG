#include <thread>
#include "Renderer.h"
#include <psapi.h>
#pragma comment(lib, "psapi.lib")
#include "Interface.h"
#include "Validation.h"
#include "MoonbayCheck.h"
#include "ConvoyCheck.h"
#include "AnglingCheck.h"
#include "HarborCheck.h"
#include "SanctumCheck.h"
#include "BelfryCheck.h"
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
    return !star::StarfallProfiler::shortcut(k) && ImGui::IsKeyPressed(k, false);
}
bool held(ImGuiKey k) {
    return ImGui::IsKeyDown(k);
}
void updateReel(Interface &ui, float dt) {
    auto &tour = ui.scenery;
    auto &s = tour.studio;
    auto &list = tour.reel;
    auto &io = ImGui::GetIO();
    auto &d = tour.director;
    auto &sound = ui.g.sound;
    bool back = key(ImGuiKey_Tab) || key(ImGuiKey_Escape) || key(ImGuiKey_F9);
    auto cue = [&](auto name, float gain, float rate) { sound.play(name, gain, rate); };
    if (list.playing) {
        if (back || key(ImGuiKey_Space) || ImGui::IsMouseClicked(0)) {
            list.playing = false;
            list.inspect(s, list.head);
            return;
        }
        list.carry += dt * 30;
        while (list.carry >= 1) {
            list.carry -= 1;
            if (list.head + 1 == list.length()) {
                list.playing = false;
                list.inspect(s, 0);
                break;
            }
            list.sample(s, list.head + 1, true, cue);
        }
        return;
    }
    float unit = min(io.DisplaySize.x / 1540.f, io.DisplaySize.y / 900.f);
    if (unit <= 0)
        return;
    int click = ImGui::IsMouseClicked(0) ? list.hit(io.MousePos.x / unit, io.MousePos.y / unit,
                                                    io.DisplaySize.x / unit, io.DisplaySize.y / unit)
                                         : -1;
    if (list.choosing) {
        int option = list.optionAt(io.MousePos.x / unit, io.MousePos.y / unit, io.DisplaySize.x / unit);
        bool clicked = ImGui::IsMouseClicked(0);
        if (back || key(ImGuiKey_F10) || (clicked && option < 0)) {
            list.choose(s, list.output, false);
            return;
        }
        int count = int(atlas::formats.size());
        int cursor =
            (list.cursor + count + int(key(ImGuiKey_DownArrow)) - int(key(ImGuiKey_UpArrow))) % count;
        if (option >= 0 && (clicked || io.MouseDelta.x || io.MouseDelta.y))
            cursor = option;
        bool accept = clicked || key(ImGuiKey_Enter);
        for (int j = 0; j < count; ++j) {
            if (key(ImGuiKey(ImGuiKey_1 + j))) {
                cursor = j;
                accept = true;
            }
        }
        if (accept) {
            list.choose(s, cursor, true);
            sound.play("menu", .22f);
        } else if (cursor != list.cursor) {
            list.cursor = cursor;
            list.inspect(s, list.head);
        }
        return;
    }
    if (key(ImGuiKey_F10) || click == 35) {
        list.choosing = true;
        list.cursor = list.output;
        list.drag = false;
        list.timer = 0;
        return;
    }
    if (back || click == 33) {
        list.leave(s, false);
        sound.play("menu", .23f);
        return;
    }
    if (key(ImGuiKey_Enter) || click == 8 || click == 40 + list.selected) {
        list.leave(s, true);
        sound.play("menu", .23f);
        return;
    }
    if ((key(ImGuiKey_F11) || click == 30) && (!ui.g.testing || d.testExport)) {
        if (!cinema::launch(d, nullptr, nullptr, &list) && !d.worker && !list.shots.empty())
            d.say("저장 오류   ·   Saved/Films 확인");
        return;
    }
    if (list.demo && (key(ImGuiKey_N) || click == 34)) {
        list.edit(s, 13);
        list.leave(s, false);
        sound.play("menu", .23f);
        return;
    }
    if (key(ImGuiKey_K) || click == 12) {
        list.append(list.returning, false);
        list.inspect(s, list.head);
        return;
    }
    int action = (click >= 1 && click <= 11) ? click : -1;
    if (io.KeyCtrl && key(ImGuiKey_Z))
        action = 10;
    if (key(ImGuiKey_F6) && list.shots.empty())
        action = 11;
    if (key(ImGuiKey_Delete))
        action = 7;
    if (key(ImGuiKey_V))
        action = 5;
    if (key(ImGuiKey_T))
        action = 6;
    if (key(ImGuiKey_Minus))
        action = 1;
    if (key(ImGuiKey_Equal))
        action = 2;
    int step = int(key(ImGuiKey_RightArrow)) - int(key(ImGuiKey_LeftArrow));
    if (step && io.KeyShift)
        action = step < 0 ? 3 : 4;
    if (action > 0 && action != 9) {
        list.edit(s, action);
        sound.play("menu", .16f);
        return;
    }
    if (list.shots.empty())
        return;
    if (key(ImGuiKey_Space) || key(ImGuiKey_P) || click == 31 || click == 9) {
        list.playing = true;
        list.drag = false;
        list.carry = 0;
        list.sample(s, key(ImGuiKey_P) || click == 9 ? list.head : 0, false, cue);
        return;
    }
    int pick = click >= 40 ? click - 40 : -1;
    if (step)
        pick = clamp(list.selected + step, 0, int(list.shots.size()) - 1);
    for (int j = 0; j < int(list.shots.size()); j++)
        if (key(ImGuiKey(ImGuiKey_1 + j)))
            pick = j;
    if (pick >= 0) {
        list.drag = false;
        list.inspect(s, list.start(pick));
        sound.play("menu", .16f);
    }
    if (click == 32)
        list.drag = true;
    if (!ImGui::IsMouseDown(0))
        list.drag = false;
    if (list.drag) {
        float t = sat(.5f + (io.MousePos.x - io.DisplaySize.x / 2) / (unit * 1220));
        list.inspect(s, int(t * list.length()));
    }
}
void updateStudio(Interface &ui, float dt) {
    auto &tour = ui.scenery;
    auto &studio = tour.studio;
    auto &list = tour.reel;
    list.timer = max(0.f, list.timer - dt);
    if (list.opened) {
        updateReel(ui, dt);
        return;
    }
    auto &io = ImGui::GetIO();
    auto &sound = ui.g.sound;
    if (key(ImGuiKey_F9) || key(ImGuiKey_Escape)) {
        studio.active = false;
        sound.play("menu", .24f);
        return;
    }
    if (key(ImGuiKey_F8))
        studio.hidden = !studio.hidden;
    const float width = io.DisplaySize.x, height = io.DisplaySize.y;
    const float unit = min(width / 1540.f, height / 900.f);
    if (unit <= 0)
        return;
    int hit = studio.hidden
                  ? -1
                  : studio.action(io.MousePos.x / unit, io.MousePos.y / unit, width / unit, height / unit);
    int click = ImGui::IsMouseClicked(0) ? hit : -1;
    if (key(ImGuiKey_Tab) || click == 17) {
        list.enter(studio);
        sound.play("menu", .23f);
        return;
    }
    if (key(ImGuiKey_K) || key(ImGuiKey_U) || click == 16 || click == 18) {
        studio.playing = studio.scrub = false;
        list.append(studio, key(ImGuiKey_U) || click == 18);
        sound.play("menu", .23f);
        return;
    }
    if (key(ImGuiKey_F12) || click == 12) {
        studio.shutter = true;
        studio.playing = studio.scrub = false;
        return;
    }
    if (key(ImGuiKey_Home) || click == 15) {
        studio.open(tour.route, tour.skiff);
        return;
    }
    int pick = -1;
    for (int j = 0; j < 6; ++j)
        if (key(ImGuiKey(ImGuiKey_1 + j)) || click == j)
            pick = j;
    if (key(ImGuiKey_A))
        pick = (studio.chapter + 5) % 6;
    if (key(ImGuiKey_D))
        pick = (studio.chapter + 1) % 6;
    if (pick >= 0) {
        studio.select(pick);
        sound.play("ratchet", .19f, 1.09f);
    }
    if (key(ImGuiKey_C) || click == 6)
        studio.crop = (studio.crop + 1) % 5;
    if (key(ImGuiKey_V) || click == 7)
        studio.grade = (studio.grade + 1) % 5;
    if (key(ImGuiKey_X) || click == 8)
        studio.depth = (studio.depth + 1) % 4;
    if (key(ImGuiKey_G) || click == 9)
        studio.grid = !studio.grid;
    if (key(ImGuiKey_R) || click == 10)
        studio.resetLens();
    if (click >= 6 && click <= 10)
        sound.play("ratchet", .17f);
    if (!studio.live) {
        if (key(ImGuiKey_Space) || click == 13) {
            if (studio.frame >= studio.lengths[studio.chapter])
                studio.seek(0);
            studio.playing = !studio.playing;
        }
        int step = int(ImGui::IsKeyPressed(ImGuiKey_Period)) - int(ImGui::IsKeyPressed(ImGuiKey_Comma));
        if (step) {
            studio.playing = false;
            studio.seek(studio.frame + step * (io.KeyShift ? 30 : 1));
        }
        if (click == 11)
            studio.scrub = true;
        if (!ImGui::IsMouseDown(0))
            studio.scrub = false;
        if (studio.scrub) {
            studio.playing = false;
            float t = sat(.5f + (io.MousePos.x - width * .5f) / (studio.rail * unit));
            studio.seek(int(round(t * studio.lengths[studio.chapter])));
        }
    }
    if (ImGui::IsMouseClicked(0) && hit < 0) {
        auto b = studio.bounds(unsigned(width), unsigned(height));
        V p{io.MousePos.x, io.MousePos.y, 0};
        if (p.x >= b.x && p.y >= b.y && p.x < b.x + b.w && p.y < b.y + b.h)
            studio.focus(p.x / width, p.y / height);
    }
    float pan = (int(held(ImGuiKey_RightArrow)) - int(held(ImGuiKey_LeftArrow))) * dt * 1.09f;
    float tilt = (int(held(ImGuiKey_UpArrow)) - int(held(ImGuiKey_DownArrow))) * dt * .81f;
    if (ImGui::IsMouseDown(1)) {
        pan += io.MouseDelta.x * .0036f;
        tilt -= io.MouseDelta.y * .0036f;
    }
    studio.aim(pan, tilt, io.MouseWheel + (int(held(ImGuiKey_W)) - int(held(ImGuiKey_S))) * dt * 6);
    studio.ev = clamp(studio.ev + (int(held(ImGuiKey_E)) - int(held(ImGuiKey_Q))) * dt * 1.32f, -2.f, 2.f);
    studio.tick(dt);
}
// The map and all six locations share one input and transition clock.
void updateAtlas(Interface &ui, float dt) {
    auto &tour = ui.scenery;
    auto &r = tour.route;
    auto &a = tour.skiff;
    auto &d = tour.director;
    auto &io = ImGui::GetIO();
    auto &g = ui.g;
    if (key(ImGuiKey_F8))
        tour.hidden = !tour.hidden;
    auto sound = [&](auto name, float volume, float rate) { g.sound.play(name, volume, rate); };
    atlas::Input in;
    if (!r.busy() && r.browsing) {
        int choice = r.focus;
        if (key(ImGuiKey_LeftArrow) || key(ImGuiKey_A) || io.MouseWheel > 0)
            choice = (choice + 5) % 6;
        if (key(ImGuiKey_RightArrow) || key(ImGuiKey_D) || io.MouseWheel < 0)
            choice = (choice + 1) % 6;
        for (int k = 0; k < atlas::count; k++)
            if (key(ImGuiKey(ImGuiKey_1 + k)))
                choice = k;
        bool select = false, autoPlay = key(ImGuiKey_Enter);
        if (ImGui::IsMouseClicked(0) && !tour.hidden && !(r.finished() && r.finale < 10.47f)) {
            int hit = atlas::pick(io.MousePos.x, io.MousePos.y, io.DisplaySize.x, io.DisplaySize.y);
            if (hit >= 0) {
                select = (hit == r.focus);
                choice = hit;
            }
            auto action = ui.atlasButton(io.MousePos.x / ui.u, io.MousePos.y / ui.u);
            select |= action == 1;
            autoPlay |= action == 2;
        }
        if (r.focus != choice) {
            r.focus = choice;
            sound("ratchet", .21f, 1.17f);
        }
        if (key(ImGuiKey_R) && r.journal.stamps == atlas::full)
            r.finale = 0;
        if (autoPlay && io.KeyShift)
            r.start(0, true, true);
        else if (autoPlay || select || key(ImGuiKey_F) || key(ImGuiKey_Space))
            r.start(r.focus, autoPlay);
        else if (key(ImGuiKey_M)) {
            int recent = r.kept ? r.chapter : r.bookmarks.newest();
            if (recent >= 0)
                r.start(recent, false);
        }
    } else if (!r.busy()) {
        if (key(ImGuiKey_F11) && (!g.testing || d.testExport)) {
            tour.hidden = false;
            if (d.worker)
                d.say("영상 저장 중");
            else if (tour.riverTape.frames.size() < 30)
                d.say("현재 장소를 1초 이상 진행해 주세요");
            else if (!cinema::launch(d, nullptr, &tour.riverTape))
                d.say("영상 저장 실패");
            return;
        }
        if (key(ImGuiKey_Tab))
            r.compass = !r.compass;
        in.map = key(ImGuiKey_M) || key(ImGuiKey_Escape);
        if (in.map)
            tour.hidden = false;
        in.toggle = key(ImGuiKey_Enter);
        in.pause = key(ImGuiKey_P);
        in.restart = key(ImGuiKey_R);
        in.camera = key(ImGuiKey_V);
        in.zoom = io.MouseWheel;
        auto &m = in.move;
        m.run = io.KeyShift;
        m.guide = held(ImGuiKey_G);
        m.use = key(ImGuiKey_F) || key(ImGuiKey_Space);
        if (a.chart.active) {
            auto &c = in.dial;
            for (int j = 0; j < 3; j++)
                if (key(ImGuiKey(ImGuiKey_1 + j)))
                    c.choice = j;
            if (ImGui::IsMouseClicked(0))
                c.choice = orrery::pick(io.MousePos.x, io.MousePos.y, io.DisplaySize.x, io.DisplaySize.y);
            c.turn = int(ImGui::IsKeyPressed(ImGuiKey_D) || ImGui::IsKeyPressed(ImGuiKey_RightArrow) ||
                         io.MouseWheel < 0) -
                     int(ImGui::IsKeyPressed(ImGuiKey_A) || ImGui::IsKeyPressed(ImGuiKey_LeftArrow) ||
                         io.MouseWheel > 0);
            c.seal = m.use || ImGui::IsMouseClicked(1);
            c.autoAlign = m.guide;
        } else {
            m.forward = float(held(ImGuiKey_W)) - float(held(ImGuiKey_S));
            m.side = float(held(ImGuiKey_D)) - float(held(ImGuiKey_A));
            if (a.trail.active || a.walk.active) {
                m.yaw = dt * 1.88f * (int(held(ImGuiKey_RightArrow)) - int(held(ImGuiKey_LeftArrow)));
                m.tilt = dt * 1.24f * (int(held(ImGuiKey_UpArrow)) - int(held(ImGuiKey_DownArrow)));
                if (ImGui::IsMouseDown(1)) {
                    m.yaw += io.MouseDelta.x * .0044f;
                    m.tilt -= io.MouseDelta.y * .0044f;
                }
            }
        }
    }
    r.tick(a, tour.riverTape, dt, in, sound);
}
#include "HarborInput.inl"
void updateAngling(Interface &ui, float dt) {
    using A = angling::Session;
    auto &tour = ui.scenery;
    auto &a = tour.fishing;
    auto &book = ui.g.stormRecord;
    auto &sound = ui.g.sound;
    auto &io = ImGui::GetIO();
    float u = min(io.DisplaySize.x / 1540.f, io.DisplaySize.y / 900.f);
    if (u <= 0)
        return;
    float w = io.DisplaySize.x / u, h = io.DisplaySize.y / u, cx = w * .5f, mid = w * .625f;
    float x = io.MousePos.x / u, y = io.MousePos.y / u;
    bool click = ImGui::IsMouseClicked(0);
    auto clicked = [&](float l, float t, float width, float height = 48.f) {
        return click && x >= l && x <= l + width && y >= t && y <= t + height;
    };
    auto commit = [&]() {
        if (!a.dirty)
            return;
        book.fishing = a.book;
        book.save();
        a.dirty = false;
        tour.raid.angler = book.fishing.master();
    };
    bool back = key(ImGuiKey_Escape);
    bool ok = key(ImGuiKey_Enter);
    bool exit = key(ImGuiKey_F1) || (a.paused && clicked(cx - 239, h * .5f + 48, 223)) ||
                (!a.journal && a.phase == A::Landed && clicked(cx - 377, h - 104, 211));
    if (exit || (back && !a.journal && (a.paused || a.idle()))) {
        a.active = false;
        if (ui.scenery.port.active && !ui.scenery.port.inRaid)
            ui.scenery.port.resume(0, book);
        ui.blockClick = true;
        sound.play("menu", .32f);
        return;
    }
    if (!a.journal && (key(ImGuiKey_X) || ImGui::IsMouseClicked(1))) {
        a.paused = false;
        a.retry();
        sound.play("ratchet", .32f);
        return;
    }
    if (a.paused) {
        if (ok || key(ImGuiKey_P) || clicked(cx + 16, h * .5f + 48, 223))
            a.pause();
        return;
    }
    if (!a.journal && (back || key(ImGuiKey_P))) {
        a.pause();
        return;
    }
    int step =
        (key(ImGuiKey_D) || key(ImGuiKey_RightArrow)) - int(key(ImGuiKey_A) || key(ImGuiKey_LeftArrow));
    bool openBook =
        key(ImGuiKey_J) || (!a.journal && ((a.phase == A::Aim && clicked(w - 234, 110, 190)) ||
                                           (a.phase == A::Landed && clicked(cx + 166, h - 104, 211))));
    if (a.idle() && (openBook || (a.journal && (back || clicked(mid - 284, h - 103, 248))))) {
        a.toggleBook();
        sound.play("unfold", .32f);
        return;
    }
    angling::Input in;
    if (a.journal) {
        step += int(key(ImGuiKey_DownArrow)) - int(key(ImGuiKey_UpArrow));
        a.page = (a.page + 9 + step) % 9;
        for (int j = 0; j < 9; ++j)
            if (clicked(49, 175 + 184 * (j / 3) + 43 * (j % 3), 365, 42))
                a.page = j;
        if (ok || clicked(mid - 14, h - 103, 298)) {
            a.selectPage();
            sound.play("bayPing", .37f);
            return;
        }
        int item = key(ImGuiKey_Q) || clicked(mid - 303, h - 208, 349)  ? 1
                   : key(ImGuiKey_E) || clicked(mid + 64, h - 208, 389) ? 2
                                                                        : 0;
        if (item) {
            sound.play(a.purchase(item) ? "mend" : "menu", .43f);
            commit();
            return;
        }
    } else if (a.phase == A::Landed || a.phase == A::Missed) {
        if (ok || key(ImGuiKey_F) || key(ImGuiKey_R) ||
            (a.phase == A::Landed ? clicked(cx - 143, h - 104, 286) : clicked(cx - 143, h * .5f + 43, 286))) {
            a.retry();
            sound.play("ratchet", .35f);
            return;
        }
    } else {
        if (a.phase == A::Aim) {
            for (int j = 0; j < 3; ++j) {
                if (key(ImGuiKey(ImGuiKey_1 + j)) || clicked(cx - 308 + 211 * j, 36, 194)) {
                    a.visit(j);
                    sound.play("facet", .38f);
                    return;
                }
            }
            if (step) {
                a.turn(step);
                sound.play("menu", .26f);
                return;
            }
            if (click)
                for (int k = 0; k < 3; ++k) {
                    auto q = ui.view.scene.project(a.shoal(k), w, h);
                    if (a.rank() != k && clicked(q.x - 89, q.y - 80, 178, 137)) {
                        a.lane = A::order[k];
                        a.prepare();
                        sound.play("menu", .27f);
                        return;
                    }
                }
        }
        in.press = key(ImGuiKey_F) || click;
        in.held = held(ImGuiKey_F) || ImGui::IsMouseDown(0);
        in.steer = int(held(ImGuiKey_D) || held(ImGuiKey_RightArrow)) -
                   int(held(ImGuiKey_A) || held(ImGuiKey_LeftArrow));
        if (!in.steer && a.phase == A::Fight && ImGui::IsMouseDown(0) && x >= 0 && x <= w && abs(x-cx) > 68)
            in.steer = x < cx ? -1 : 1;
    }
    a.tick(dt, in, [&](auto name, float vol, float pitch) { sound.play(name, vol, pitch); });
    commit();
}
void updateConvoy(Interface &ui, float dt) {
    using R = convoy::Run;
    auto &a = ui.scenery.escort;
    auto &book = ui.g.stormRecord;
    auto &sound = ui.g.sound;
    auto &io = ImGui::GetIO();
    float u = min(io.DisplaySize.x / 1540.f, io.DisplaySize.y / 900.f);
    if (u <= 0)
        return;
    float x = (io.MousePos.x - io.DisplaySize.x * .5f) / u, y = (io.MousePos.y - io.DisplaySize.y) / u;
    float top = io.MousePos.y / u, right = (io.DisplaySize.x - io.MousePos.x) / u;
    bool click = ImGui::IsMouseClicked(0);
    bool menu = a.state != R::Sailing;
    bool buttons = menu && click && y >= -118 && y <= -61;
    bool start = key(ImGuiKey_Enter) || (buttons && abs(x) <= 142);
    bool left = buttons && x >= -401 && x <= -165;
    bool leave = buttons && (a.state == R::Refit ? abs(x) <= 118 : x >= 165 && x <= 401);
    if (key(ImGuiKey_F1) || (menu && key(ImGuiKey_Escape)) || leave) {
        a.active = false;
        if (ui.scenery.port.active && !ui.scenery.port.inRaid)
            ui.scenery.port.resume(2, book);
        ui.scenery.raid.gear = book.gear;
        ui.scenery.raid.charged = book.charged();
        ui.blockClick = true;
        sound.play("menu", .36f);
        return;
    }
    if (a.sinking()) {
        a.tick(dt, {}, [](auto...) {});
        return;
    }
    if (a.state == R::Refit) {
        for (int j = 0; j < 3; ++j) {
            float edge = -533.f + j * 364;
            if (key(ImGuiKey(ImGuiKey_1 + j)) ||
                (click && x >= edge && x <= edge + 338 && top >= 330 && top <= 554)) {
                if (a.choose(j + 1))
                    sound.play(j == 2 ? "mend" : "ratchet", .51f);
                break;
            }
        }
        return;
    }
    if ((!menu && (key(ImGuiKey_P) || key(ImGuiKey_Escape))) ||
        (a.state == R::Paused && (key(ImGuiKey_P) || start))) {
        a.pause();
        sound.play("menu", .31f);
        return;
    }
    if (menu) {
        if (a.state != R::Paused) {
            if ((key(ImGuiKey_Tab) || left) && book.reinforced()) {
                a.open(!a.hard, book.gear, book.fishing.allWaters());
                sound.play("facet", .36f);
                return;
            }
            for (int j = 0; j <= 3; ++j) {
                float y0 = 255.f + (j - 1) * 56;
                if (key(ImGuiKey(ImGuiKey_0 + j)) ||
                    (j && click && right >= 63 && right <= 394 && top >= y0 && top < y0 + 56)) {
                    if (book.equip(j)) {
                        a.gear = book.gear;
                        sound.play("ratchet", .51f);
                    } else
                        sound.play("menu", .3f, .7f);
                    return;
                }
            }
        }
        if (start || key(ImGuiKey_R) || (left && a.state == R::Paused)) {
            a.start();
            sound.play("belfry", .51f, .87f);
            return;
        }
    }
    convoy::Input input;
    input.move = {float(held(ImGuiKey_D) || held(ImGuiKey_RightArrow)) -
                      float(held(ImGuiKey_A) || held(ImGuiKey_LeftArrow)),
                  0,
                  float(held(ImGuiKey_W) || held(ImGuiKey_UpArrow)) -
                      float(held(ImGuiKey_S) || held(ImGuiKey_DownArrow))};
    input.fire = held(ImGuiKey_F) || ImGui::IsMouseDown(0);
    input.salvo = key(ImGuiKey_E) || ImGui::IsMouseClicked(1);
    input.shield = key(ImGuiKey_Space);
    a.tick(dt, input, [&](auto name, float vol, float pitch) { sound.play(name, vol, pitch); });
    if (!menu && a.state == R::Won)
        a.record = book.deliver(a.hard, a.points(), !a.wounds);
}
void updateBay(Interface &ui, float dt) {
    using B = bay::Voyage;
    auto &a = ui.scenery.salvage;
    auto &book = ui.g.stormRecord;
    auto &sound = ui.g.sound;
    auto &io = ImGui::GetIO();
    float u = min(io.DisplaySize.x / 1540.f, io.DisplaySize.y / 900.f);
    if (u <= 0)
        return;
    float x = (io.MousePos.x - io.DisplaySize.x * .5f) / u, y = (io.MousePos.y - io.DisplaySize.y) / u;
    bool click = ImGui::IsMouseClicked(0);
    bool menu = a.state != B::Sailing;
    bool selecting = menu && click && y >= -119 && y <= -63;
    bool start = key(ImGuiKey_Enter) || (selecting && abs(x) <= 142);
    bool left = selecting && x >= -401 && x <= -165;
    if (key(ImGuiKey_F1) || (menu && key(ImGuiKey_Escape)) || (selecting && x >= 165 && x <= 401)) {
        a.active = false;
        if (ui.scenery.port.active && !ui.scenery.port.inRaid)
            ui.scenery.port.resume(1, book);
        ui.scenery.raid.gear = book.gear;
        ui.blockClick = true;
        sound.play("menu", .36f);
        return;
    }
    if ((!menu && (key(ImGuiKey_P) || key(ImGuiKey_Escape))) ||
        (a.state == B::Paused && (key(ImGuiKey_P) || start))) {
        a.pause();
        sound.play("menu", .31f);
        return;
    }
    if (menu) {
        if (a.state != B::Paused) {
            bool chartClick = click && io.MousePos.y / u >= 490 && io.MousePos.y / u <= 598 &&
                              io.MousePos.x / u >= 57 && io.MousePos.x / u <= 398;
            int change =
                (key(ImGuiKey_D) || key(ImGuiKey_RightArrow) || (chartClick && io.MousePos.x / u >= 270)) -
                int(key(ImGuiKey_A) || key(ImGuiKey_LeftArrow) || (chartClick && io.MousePos.x / u < 270));
            if (change) {
                a.open(a.hard, (a.layout + change + 15) % 15, book.reinforced());
                sound.play("facet", .39f);
                return;
            }
            if ((key(ImGuiKey_Tab) || left) && book.salvage[0].wins) {
                a.open(!a.hard, a.layout, book.reinforced());
                sound.play("facet", .36f);
                return;
            }
            for (int j = 1; j <= 3; ++j) {
                float top = io.MousePos.y / u;
                if (key(ImGuiKey(ImGuiKey_0 + j)) ||
                    (click && x >= io.DisplaySize.x / (2 * u) - 393 && x <= io.DisplaySize.x / (2 * u) - 58 &&
                     top >= 213 + j * 56 && top < 269 + j * 56)) {
                    if (book.equip(j))
                        sound.play("ratchet", .51f);
                    return;
                }
            }
        }
        if (start || key(ImGuiKey_R) || (left && a.state == B::Paused)) {
            if (a.state == B::Won)
                a.layout = (a.layout + 1) % 15;
            a.start();
            sound.play("belfry", .51f, 1.23f);
            return;
        }
    }
    bay::Input input;
    input.move = {float(held(ImGuiKey_D) || held(ImGuiKey_RightArrow)) -
                      float(held(ImGuiKey_A) || held(ImGuiKey_LeftArrow)),
                  0,
                  float(held(ImGuiKey_W) || held(ImGuiKey_UpArrow)) -
                      float(held(ImGuiKey_S) || held(ImGuiKey_DownArrow))};
    input.boost = io.KeyShift;
    input.hook = key(ImGuiKey_F) || click;
    input.scan = key(ImGuiKey_E) || ImGui::IsMouseClicked(1);
    input.ward = key(ImGuiKey_Space);
    for (int k = 1; k <= 3; ++k)
        if (key(ImGuiKey(ImGuiKey_0 + k)))
            input.select = k;
    int previous = a.mask;
    a.tick(dt, input, [&](auto name, float vol, float pitch) { sound.play(name, vol, pitch); });
    a.bank(book, previous);
}
void updateStorm(Interface &ui, float dt) {
    using Raid = storm::Raid;
    auto &tour = ui.scenery;
    auto &g = ui.g;
    auto &fight = tour.raid;
    auto &ledger = g.stormRecord;
    auto &io = ImGui::GetIO();
    float u = min(io.DisplaySize.x / 1540.f, io.DisplaySize.y / 900.f);
    if (u <= 0)
        return;
    float x = (io.MousePos.x - io.DisplaySize.x * .5f) / u, y = (io.MousePos.y - io.DisplaySize.y) / u;
    bool click = ImGui::IsMouseClicked(0);
    bool menu = fight.state != Raid::Battle;
    bool startButton = menu && click && abs(x) < 142 && y >= -119 && y <= -63;
    bool changeButton = menu && click && x >= -401 && x <= -165 && y >= -119 && y <= -63;
    bool exitButton = menu && click && x >= 165 && x <= 401 && y >= -119 && y <= -63;
    if (menu && fight.state != Raid::Paused) {
        float right = (io.DisplaySize.x - io.MousePos.x) / u, top = io.MousePos.y / u;
        if (key(ImGuiKey_H) || (click && abs(x) <= 155 && top >= 49 && top <= 105)) {
            if (tour.port.inRaid)
                tour.port.resume(3, ledger);
            else
                tour.port.open(ledger);
            g.sound.play("harborFoam", .45f, 1.12f);
            ui.blockClick = true;
            return;
        }
        if (key(ImGuiKey_N) || (click && right >= 61 && right <= 347 && top >= 574 && top <= 626)) {
            tour.fishing.open(ledger.fishing);
            g.sound.play("lakeSplash", .51f, 1.27f);
            ui.blockClick = true;
            return;
        }
        if (key(ImGuiKey_C) || (click && right >= 61 && right <= 347 && top >= 502 && top <= 560)) {
            tour.escort.open(false, ledger.gear, ledger.fishing.allWaters());
            g.sound.play("belfry", .48f, .79f);
            ui.blockClick = true;
            return;
        }
        if (key(ImGuiKey_T) || (click && right >= 61 && right <= 347 && top >= 430 && top <= 488)) {
            tour.salvage.open(false, 0, ledger.reinforced());
            g.sound.play("bayPing", .51f, .91f);
            ui.blockClick = true;
            return;
        }
        for (int j = 0; j <= 3; ++j) {
            float y0 = 472 + j * 30.f;
            if (key(ImGuiKey(ImGuiKey_0 + j)) || (click && io.MousePos.x / u >= 56 &&
                                                  io.MousePos.x / u <= 456 && top >= y0 && top < y0 + 30)) {
                if (ledger.equip(j)) {
                    fight.gear = j;
                    g.sound.play("ratchet", .55f, 1.05f);
                } else
                    g.sound.play("menu", .3f, .7f);
                return;
            }
        }
    }
    bool sailButton = click && x >= io.DisplaySize.x / (2 * u) - 329 &&
                      x <= io.DisplaySize.x / (2 * u) - 79 && io.MousePos.y / u >= 354 &&
                      io.MousePos.y / u <= 398;
    if (!tour.port.active && fight.canSail() && (key(ImGuiKey_L) || sailButton)) {
        fight.active = false;
        tour.begin(true);
        tour.archipelago();
        ui.blockClick = true;
        g.sound.play("sluice", .42f, 1.03f);
        return;
    }
    if (key(ImGuiKey_F1) || exitButton || (key(ImGuiKey_Escape) && menu)) {
        if (tour.port.active && tour.port.inRaid) {
            fight.open(fight.returning, fight.hard, fight.beacons, ledger.gear, ledger.charged(),
                       ledger.fishing.master());
            tour.port.resume(3, ledger);
            ui.blockClick = true;
            g.sound.play("menu", .29f);
            return;
        }
        tour.active = fight.returning;
        fight.active = false;
        ui.blockClick = true;
        g.sound.play("menu", .29f);
        if (!tour.active)
            g.sound.update(ui.mode == Mode::Create ? V{} : g.hero.p, g.room.id);
        return;
    }
    if ((fight.state == Raid::Battle && (key(ImGuiKey_P) || key(ImGuiKey_Escape))) ||
        (fight.state == Raid::Paused && (key(ImGuiKey_P) || key(ImGuiKey_Enter) || startButton))) {
        fight.pause();
        g.sound.play("menu", .31f);
        return;
    }
    if ((key(ImGuiKey_Tab) || changeButton) && menu && fight.state != Raid::Paused && ledger.bonus()) {
        fight.open(fight.returning, !fight.hard, fight.beacons, ledger.gear, ledger.charged(), ledger.fishing.master());
        g.sound.play("facet", .39f);
        return;
    }
    if ((menu && (key(ImGuiKey_Enter) || startButton)) || (key(ImGuiKey_R) && menu) ||
        (fight.state == Raid::Paused && changeButton)) {
        fight.start();
        g.sound.play("belfry", .55f, 1.25f);
        return;
    }
    storm::Input in;
    in.move = {float(held(ImGuiKey_D) || held(ImGuiKey_RightArrow)) -
                   float(held(ImGuiKey_A) || held(ImGuiKey_LeftArrow)),
               0,
               float(held(ImGuiKey_W) || held(ImGuiKey_UpArrow)) -
                   float(held(ImGuiKey_S) || held(ImGuiKey_DownArrow))};
    in.fire = held(ImGuiKey_F) || ImGui::IsMouseDown(0);
    in.dash = key(ImGuiKey_Space);
    in.burst = key(ImGuiKey_E) || ImGui::IsMouseClicked(1);
    bool playing = fight.state == Raid::Battle;
    fight.tick(dt, in, [&](auto name, float volume, float pitch) { g.sound.play(name, volume, pitch); });
    if (playing && fight.state == Raid::Won) {
        int bonus = ledger.bonus();
        fight.record = ledger.win(fight.hard, fight.elapsed(), fight.hits == 0);
        if (ui.mode == Mode::Game || ui.mode == Mode::Bag)
            g.health = min(float(g.maxHP()), g.health + ledger.bonus() - bonus);
        g.sound.play("accept", .52f);
    }
}
#include "HighlandInput.inl"
void update(Interface &ui, float dt) {
    if (ui.view.fitting) {
        auto &v = ui.view;
        auto &io = ImGui::GetIO();
        v.displayTime += dt;
        v.displayTurn += (held(ImGuiKey_RightArrow) - held(ImGuiKey_LeftArrow)) * dt * 1.84f;
        if (ImGui::IsMouseDragging(0) || ImGui::IsMouseDragging(1))
            v.displayTurn += io.MouseDelta.x * .009f;
        v.displayDistance = clamp(v.displayDistance - io.MouseWheel * .19f, .61f, 5.2f);
        if (key(ImGuiKey_R))
            v.inspectPlayer();
        if (key(ImGuiKey_Escape) || key(ImGuiKey_H) || key(ImGuiKey_Y)) {
            v.fitting = false;
            if (key(ImGuiKey_H))
                ui.practice(true);
        }
        return;
    }
    if (!ui.scenery.active && !ui.view.dressing && !ui.replace && !ImGui::GetIO().WantTextInput &&
        key(ImGuiKey_Y)) {
        if (ImGui::GetIO().KeyCtrl) {
            ui.view.yangyang = !ui.view.yangyang;
            return;
        }
        if (ui.mode == Mode::Create && !ui.g.trek.active && !ui.g.raid.active) {
            ui.view.inspectPlayer();
            return;
        }
    }
    if (ui.g.trek.active) {
        rangeInput(ui, dt);
        return;
    }
    auto &g = ui.g;
    auto &io = ImGui::GetIO();
    auto &tour = ui.scenery;
    if (tour.fishing.active) {
        updateAngling(ui, dt);
        return;
    }
    if (tour.escort.active) {
        updateConvoy(ui, dt);
        return;
    }
    if (tour.salvage.active) {
        updateBay(ui, dt);
        return;
    }
    if (tour.port.active && !tour.port.inRaid) {
        updateHarbor(ui, dt);
        return;
    }
    if (tour.raid.active) {
        updateStorm(ui, dt);
        return;
    }
    bool challengeClick = tour.active && tour.route.active && tour.route.browsing && !tour.hidden &&
                          ImGui::IsMouseClicked(0) && ui.u > 0 &&
                          abs(io.MousePos.x - io.DisplaySize.x * .5f) <= 142 * ui.u &&
                          io.MousePos.y >= 43 * ui.u && io.MousePos.y <= 94 * ui.u;
    if ((key(ImGuiKey_F1) || challengeClick) && ui.stormAvailable()) {
        ui.openStorm();
        return;
    }
    if (tour.active) {
        auto &d = tour.director;
        d.notice = max(0.f, d.notice - dt);
        d.pollFilm(dt);
        if (d.worker && WaitForSingleObject(d.worker, 0) == WAIT_OBJECT_0) {
            DWORD exitCode = 1;
            GetExitCodeProcess(d.worker, &exitCode);
            CloseHandle(d.worker);
            d.worker = nullptr;
            d.say(exitCode ? "영상 저장 오류   ·   Saved/Films 로그 확인"
                           : "저장 완료   ·   Saved/Films/" + d.job + ".mp4");
            d.notice = 6;
        }
        if (tour.route.active && !key(ImGuiKey_F4)) {
            if (tour.studio.active) {
                updateStudio(ui, dt);
                return;
            }
            if (!tour.route.busy() && key(ImGuiKey_F9)) {
                tour.studio.open(tour.route, tour.skiff);
                g.sound.play("menu", .22f);
                return;
            }
        }
        if (tour.route.active && !key(ImGuiKey_F4) && !(tour.route.browsing && key(ImGuiKey_Escape))) {
            updateAtlas(ui, dt);
            return;
        }
        if (key(ImGuiKey_M) && !d.open && !d.preview && !tour.route.active) {
            tour.openAtlas(g.testing ? "Saved/Validation/AtlasInput.json" : "Saved/StarAtlas.json");
            return;
        }
        if (key(ImGuiKey_Escape) && d.preview) {
            d.preview = d.hold = false;
            tour.hidden = false;
            return;
        }
        if (key(ImGuiKey_F4) || key(ImGuiKey_Escape)) {
            tour.route.saveCurrent(tour.skiff);
            tour.studio.active = false;
            tour.reel.opened = tour.reel.playing = tour.reel.choosing = false;
            tour.active = tour.route.active = false;
            ui.view.boom = -1;
            ui.blockClick = true;
            g.sound.update(ui.mode == Mode::Create ? V{} : g.hero.p, g.room.id);
            return;
        }
        if (key(ImGuiKey_8)) {
            tour.board(g.testing, g.world);
            return;
        }
        if (key(ImGuiKey_9) && !tour.pilot.active) {
            tour.helm(g.testing, g.world);
            return;
        }
        if (!d.open && !d.preview && (!tour.skiff.active || !tour.skiff.trail.active) &&
            (key(ImGuiKey_O) || (key(ImGuiKey_F) && tour.skiff.active && tour.skiff.walk.active &&
                                 !tour.skiff.frozen && tour.skiff.walk.unfold(tour.skiff.time) >= 1))) {
            tour.enterCanopy();
            return;
        }
        if (!d.open && !d.preview && (!tour.skiff.active || !tour.skiff.walk.active) &&
            (key(ImGuiKey_I) || (key(ImGuiKey_F) && tour.skiff.active && tour.skiff.sea.active &&
                                 dawn::finale(tour.skiff) >= 9))) {
            tour.enterPalace();
            return;
        }
        if (key(ImGuiKey_L) && !d.open && !d.preview && (!tour.skiff.active || !tour.skiff.sea.active)) {
            tour.archipelago();
            return;
        }
        if (key(ImGuiKey_J) && !(tour.skiff.active && tour.skiff.chart.active)) {
            tour.examine();
            return;
        }
        if (key(ImGuiKey_B) && tour.skiff.active && tour.skiff.chart.active) {
            auto &a = tour.skiff;
            a.chart.active = false;
            a.frozen = a.guide = false;
            a.view = 0;
            tour.hidden = false;
            return;
        }
        if (key(ImGuiKey_B) && (!tour.skiff.active || !tour.skiff.cavern)) {
            tour.sail(true);
            return;
        }
        if (key(ImGuiKey_0) &&
            (!tour.skiff.active || tour.skiff.cavern || tour.skiff.sea.active ||
             tour.skiff.walk.active || tour.skiff.trail.active)) {
            tour.sail();
            return;
        }
        if (tour.skiff.active) {
            auto &a = tour.skiff;
            if (key(ImGuiKey_F8))
                tour.hidden = !tour.hidden;
            if (key(ImGuiKey_F11) && (!g.testing || d.testExport)) {
                tour.hidden = false;
                if (d.worker)
                    d.say("영상을 저장하고 있습니다");
                else if (tour.riverTape.frames.size() < 30)
                    d.say("1초 이상 진행한 뒤 저장할 수 있습니다");
                else if (!cinema::launch(d, nullptr, &tour.riverTape))
                    d.say("영상 저장 실패");
                return;
            }
            if (a.walk.active || a.trail.active) {
                if (key(ImGuiKey_R)) {
                    if (a.trail.active)
                        tour.enterCanopy();
                    else
                        tour.enterPalace();
                    return;
                }
                if (key(ImGuiKey_P))
                    a.frozen = !a.frozen;
                if (a.frozen)
                    return;
                palace::Input in;
                in.forward = float(held(ImGuiKey_W)) - float(held(ImGuiKey_S));
                in.side = float(held(ImGuiKey_D)) - float(held(ImGuiKey_A));
                in.run = io.KeyShift;
                in.guide = held(ImGuiKey_G);
                in.use = key(ImGuiKey_F) || key(ImGuiKey_Space);
                in.yaw = dt * 1.88f * (int(held(ImGuiKey_RightArrow)) - int(held(ImGuiKey_LeftArrow)));
                in.tilt = dt * 1.24f * (int(held(ImGuiKey_UpArrow)) - int(held(ImGuiKey_DownArrow)));
                if (ImGui::IsMouseDown(1)) {
                    in.yaw += io.MouseDelta.x * .0044f;
                    in.tilt -= io.MouseDelta.y * .0044f;
                }
                if (a.trail.active) {
                    if (key(ImGuiKey_Enter))
                        a.autoVisit = !a.autoVisit;
                    if (in.side || in.forward || in.yaw || in.tilt || in.use || in.guide)
                        a.autoVisit = false;
                    in.guide = in.guide || a.autoVisit;
                }
                water::Sample before = a;
                a.explore(dt, in);
                water::effects(before, a,
                               [&](auto name, float gain, float rate) { g.sound.play(name, gain, rate); });
                return;
            }
            if (a.sea.active) {
                if (key(ImGuiKey_R)) {
                    tour.archipelago();
                    return;
                }
                if (key(ImGuiKey_P))
                    a.frozen = !a.frozen;
                if (key(ImGuiKey_V))
                    a.view = (a.view + 1) % 3;
                a.zoom = clamp(a.zoom - io.MouseWheel * .46f, -1.34f, 1.43f);
                if (a.frozen)
                    return;
                water::Sample before = a;
                float drive = float(held(ImGuiKey_W)) - float(held(ImGuiKey_S));
                float helm = float(held(ImGuiKey_D)) - float(held(ImGuiKey_A));
                dawn::advance(a, dt, drive, helm, io.KeyShift, held(ImGuiKey_G), key(ImGuiKey_Space));
                water::effects(before, a,
                               [&](auto name, float gain, float rate) { g.sound.play(name, gain, rate); });
                return;
            }
            if (a.chart.active) {
                if (key(ImGuiKey_R)) {
                    a.chart = {};
                    a.openChart();
                    return;
                }
                if (key(ImGuiKey_P))
                    a.frozen = !a.frozen;
                if (key(ImGuiKey_V) && a.chart.complete())
                    a.view = (a.view + 1) % 3;
                if (a.frozen)
                    return;
                orrery::Input input;
                for (int k = 0; k < 3; k++)
                    if (key(ImGuiKey(ImGuiKey_1 + k)))
                        input.choice = k;
                if (ImGui::IsMouseClicked(0)) {
                    input.choice = orrery::pick(io.MousePos.x, io.MousePos.y, io.DisplaySize.x, io.DisplaySize.y);
                    if (!tour.hidden && io.MousePos.x / ui.u >= 45 && io.MousePos.x / ui.u < 306) {
                        float y = io.MousePos.y / ui.u - ui.h * .5f + 113;
                        if (y >= 0 && y < 222)
                            input.choice = int(y / 74);
                    }
                }
                input.turn = int(ImGui::IsKeyPressed(ImGuiKey_D) || ImGui::IsKeyPressed(ImGuiKey_RightArrow) ||
                                 io.MouseWheel < 0) -
                             int(ImGui::IsKeyPressed(ImGuiKey_A) || ImGui::IsKeyPressed(ImGuiKey_LeftArrow) ||
                                 io.MouseWheel > 0);
                input.seal = key(ImGuiKey_Space) || ImGui::IsMouseClicked(1);
                input.autoAlign = held(ImGuiKey_G);
                auto before = a.chart;
                a.turnChart(dt, input);
                orrery::effects(before, a.chart,
                                [&](auto name, float volume, float rate) { g.sound.play(name, volume, rate); });
                return;
            }
            if (key(ImGuiKey_R)) {
                tour.sail(a.cavern);
                return;
            }
            if (key(ImGuiKey_P))
                a.frozen = !a.frozen;
            if (key(ImGuiKey_V))
                a.view = (a.view + 1) % 3;
            if (!a.cavern && key(ImGuiKey_F5))
                tour.weather.toggleWinter();
            if (!a.cavern && key(ImGuiKey_F7))
                tour.weather.cycle();
            if (!a.cavern && key(ImGuiKey_F10))
                a.light = (a.light + 1) % 5;
            a.zoom = clamp(a.zoom - io.MouseWheel * .43f, -.86f, 1.35f);
            if (a.frozen)
                return;
            water::Sample before = a;
            float drive = float(held(ImGuiKey_W)) - float(held(ImGuiKey_S));
            float rudder = float(held(ImGuiKey_D)) - float(held(ImGuiKey_A));
            if (a.cavern)
                vault::advance(a, dt, drive, rudder, io.KeyShift, held(ImGuiKey_G), key(ImGuiKey_Space));
            else
                a.advance(dt, drive, rudder, io.KeyShift, held(ImGuiKey_G));
            water::effects(before, a, [&](auto name, float gain, float rate) { g.sound.play(name, gain, rate); });
            if (!a.cavern)
                tour.weather.tick(dt, g.sound, a.time, false);
            return;
        }
        if (tour.pilot.active) {
            auto &a = tour.pilot;
            if (key(ImGuiKey_F8))
                tour.hidden = !tour.hidden;
            if (key(ImGuiKey_F11) && (!g.testing || d.testExport)) {
                tour.hidden = false;
                if (d.worker)
                    d.say("영상을 저장하고 있습니다");
                else if (tour.tape.frames.size() < 30)
                    d.say("비행 장면을 1초 이상 모아 주세요");
                else if (!cinema::launch(d, &tour.tape))
                    d.say("비행 영상 저장 실패");
                return;
            }
            if (key(ImGuiKey_P))
                a.frozen = !a.frozen;
            if (key(ImGuiKey_V)) {
                a.view = (a.view + 1) % 3;
                a.orbit = 0;
            }
            if (key(ImGuiKey_F5))
                tour.weather.toggleWinter();
            if (key(ImGuiKey_F7))
                tour.weather.cycle();
            if (key(ImGuiKey_F10))
                a.light = (a.light + 1) % 4;
            if (ImGui::IsMouseDragging(1))
                a.orbit = remainder(a.orbit + io.MouseDelta.x * .005f, tau);
            a.range = clamp(a.range - 2 * io.MouseWheel, -5.f, 13.f);
            if (a.frozen)
                return;
            auto before = a.stage;
            int passed = a.passed;
            if (key(ImGuiKey_R))
                a.landNow();
            if (key(ImGuiKey_Space) || key(ImGuiKey_W)) {
                if (a.stage == a.Roaming && a.distance() < 15 && a.done() && key(ImGuiKey_Space))
                    a.landNow();
                else
                    a.castOff();
            }
            aerie::Controls pilotKeys{float(held(ImGuiKey_W)) - float(held(ImGuiKey_S)),
                                      float(held(ImGuiKey_D)) - float(held(ImGuiKey_A)),
                                      float(held(ImGuiKey_E)) - float(held(ImGuiKey_Q)), io.KeyShift,
                                      held(ImGuiKey_G)};
            a.advance(dt, pilotKeys);
            if (a.stage == a.Rising && before != a.Rising)
                g.sound.play("glide", .34f);
            if (a.stage == a.Complete && before != a.Complete)
                g.sound.play("windchime", .35f);
            if (a.passed > passed)
                g.sound.play(a.done() ? "resonance" : "align", .46f, 1.f + .022f * a.passed);
            tour.weather.tick(dt, g.sound, a.time, false);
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
    if (g.raid.active && !ui.view.photo) {
        if (g.raid.lobby) {
            g.clock += dt;
            if (key(ImGuiKey_Escape) || key(ImGuiKey_X))
                ui.closeSanctum();
            else if (key(ImGuiKey_Enter))
                ui.launchSanctum();
            else if (key(ImGuiKey_V))
                ui.switchDungeon();
            else if (key(ImGuiKey_Tab))
                ui.launchSanctum(true, true);
            else
                for (int k = 0; k < 3; ++k)
                    if (key(ImGuiKey(ImGuiKey_1 + k))) {
                        g.hero.job = k;
                        g.health = float(g.maxHP());
                        g.sound.play("menu", .26f);
                    }
            return;
        }
        if (ui.mode == Mode::Pause) {
            if (key(ImGuiKey_X) || (g.trial.result && key(ImGuiKey_Escape)))
                ui.closeSanctum();
            else if (key(ImGuiKey_R))
                ui.launchSanctum();
            else if (key(ImGuiKey_M))
                ui.launchSanctum(true);
            else if (key(ImGuiKey_Escape))
                ui.mode = Mode::Game;
            return;
        }
    }
    if(key(ImGuiKey_O) && !g.trial.active && !g.dialog && !g.room.inside() && !ui.view.photo &&
       !ui.view.dressing && !ui.replace && (ui.mode==Mode::Create || ui.mode==Mode::Game)){
        ui.openRange();return;
    }
    if (key(ImGuiKey_F11) && !g.trial.active && !g.dialog && !g.room.inside() &&
        !ui.view.photo && !ui.view.dressing && !ui.replace &&
        (ui.mode == Mode::Create || ui.mode == Mode::Game)) {
        ui.openSanctum();
        return;
    }
    if (key(ImGuiKey_0) && ui.mode == Mode::Game && !ui.view.dressing && !ui.view.photo && !g.dialog &&
        !g.trial.active && !g.room.inside() && water::nearLanding(g.hero.p)) {
        tour.begin();
        tour.weather.winter = ui.weather.winter;
        tour.sail();
        return;
    }
    if ((key(ImGuiKey_8) || key(ImGuiKey_9)) && ui.mode == Mode::Game && !ui.view.dressing && !ui.view.photo &&
        !g.dialog && !g.trial.active && !g.room.inside() && dist(g.hero.p, aerie::dock) < 17) {
        tour.begin();
        tour.weather.winter = ui.weather.winter;
        if (key(ImGuiKey_9))
            tour.helm(g.testing, g.world);
        else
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
    if (key(ImGuiKey_P) && !g.room.playing && !g.raid.active) {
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
    if (!g.room.inside() && !g.dialog && !g.raid.active) {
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
    if (!g.raid.active && key(ImGuiKey_F10))
        g.solar += pi * .5f;
    if (!g.raid.active && key(ImGuiKey_F9) && !g.dialog && !ui.view.photo && !g.room.inside())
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
    in.trade = !g.raid.active && key(ImGuiKey_E);
    in.interrupt = g.raid.active && key(ImGuiKey_E);
    in.guard = g.raid.frost.on && key(ImGuiKey_F);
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
        if (g.raid.frost.on && !ui.hidden && x >= 373 && x <= 473 && y >= -103 && y <= -30)
            in.guard |= ImGui::IsMouseClicked(0);
        else if (g.raid.active && !ui.hidden && x >= 265 && x <= (g.raid.frost.on ? 365 : 392) &&
                 y >= -103 && y <= -30)
            in.interrupt |= ImGui::IsMouseClicked(0);
        else if (!ui.hidden && abs(x) < 241 && y > -106) {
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
    if (g.raid.active && g.target >= 0 && (held(ImGuiKey_T) || in.tab)) {
        V delta = flat(g.enemies[g.target].p - g.hero.p);
        if (delta.length() > .93f) {
            float turn = remainderf(heading(delta) - g.yaw, tau);
            g.yaw += in.tab ? turn : clamp(turn, -5.f * dt, 5.f * dt);
        }
    }
    if (g.trial.result) {
        ui.mode = Mode::Pause;
        ui.hidden = false;
    }
}
#include "HighlandCheck.h"
#include "ZephyrCheck.h"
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
    bool helmFilm = !job && wcsstr(cmd, L"--pilot") != nullptr;
    bool studioFilm = !job && wcsstr(cmd,L"--studio-film") != nullptr;
    bool compassFilm = !job && wcsstr(cmd, L"--atlas-compass") != nullptr;
    bool atlasFilm = compassFilm || (!job && wcsstr(cmd, L"--atlas-film") != nullptr);
    bool canopyFilm = !job && wcsstr(cmd, L"--canopy") != nullptr;
    bool palaceFilm = !job && wcsstr(cmd, L"--palace") != nullptr;
    bool dawnFilm = !job && wcsstr(cmd, L"--dawn") != nullptr;
    bool chartFilm = !job && wcsstr(cmd, L"--orrery") != nullptr;
    bool vaultFilm = chartFilm || (!job && wcsstr(cmd, L"--grotto") != nullptr);
    bool riverFilm =
        canopyFilm || palaceFilm || dawnFilm || vaultFilm || (!job && wcsstr(cmd, L"--river") != nullptr);
    bool snowyRiver = riverFilm && wcsstr(cmd, L"--river-winter") != nullptr;
    bool filming = job || demo || harbor || helmFilm || riverFilm || atlasFilm || studioFilm;
    string base = studioFilm ? "Saved/Validation/StarStudio"
                  : compassFilm  ? "Saved/Validation/StarCompass"
                  : atlasFilm    ? "Saved/Validation/StarAtlas"
                  : canopyFilm ? "Saved/Validation/Canopy"
                  : palaceFilm ? "Saved/Validation/Palace"
                  : dawnFilm   ? "Saved/Validation/Dawn"
                  : chartFilm  ? "Saved/Validation/Orrery"
                  : vaultFilm  ? "Saved/Validation/Grotto"
                  : snowyRiver ? "Saved/Validation/RiverWinter"
                  : riverFilm  ? "Saved/Validation/River"
                  : helmFilm   ? "Saved/Validation/Pilot"
                  : harbor     ? "Saved/Validation/Harbor"
                               : "Saved/Validation/Director";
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
    bool prints = !reel && !soak && !validate && wcsstr(cmd,L"--studio-prints") != nullptr;
    bool raidCheck = wcsstr(cmd, L"--storm-check") != nullptr;
    bool bayCheck = wcsstr(cmd, L"--bay-check") != nullptr;
    bool convoyCheck = wcsstr(cmd, L"--convoy-check") != nullptr;
    bool modelCheck = wcsstr(cmd, L"--yang-check") != nullptr;
    bool rangeCheck = wcsstr(cmd, L"--highlands-check") != nullptr;
    bool belfryCheck = wcsstr(cmd, L"--belfry-check") != nullptr;
    bool sanctumCheck = wcsstr(cmd, L"--sanctum-check") != nullptr;
    bool harborCheck = wcsstr(cmd, L"--beacon-check") != nullptr;
    bool anglingCheck = wcsstr(cmd, L"--angling-check") != nullptr;
    bool test = reel || soak || validate || prints || raidCheck || bayCheck || convoyCheck || anglingCheck ||
                harborCheck || sanctumCheck || belfryCheck || rangeCheck || modelCheck;
    try {
        wchar_t file[MAX_PATH];
        GetModuleFileNameW(nullptr, file, MAX_PATH);
        fs::current_path(fs::path(file).parent_path());
        if (job && (fs::exists(base + ".mp4") || fs::exists(base + ".part.mp4")))
            return 2;
        fs::create_directories("Saved/Validation");
        // Configure before choosing the window size. Keep benchmark state separate from player saves.
        auto renderer = make_unique<star::Renderer>();
        auto &profiler = renderer->profiler;
        profiler.configure(test);
        const bool benchmark = profiler.benchmark;
        if (benchmark && test)
            return 2;
        test = test || benchmark;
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
        ofstream report(benchmark      ? "Saved/Validation/Profiling/Benchmark.log"
                        : modelCheck     ? "Saved/Validation/Yangyang.log"
                        : rangeCheck   ? "Saved/Validation/Highlands.log"
                        : belfryCheck  ? "Saved/Validation/Belfry.log"
                        : sanctumCheck ? "Saved/Validation/Sanctum.log"
                        : harborCheck  ? "Saved/Validation/BeaconIsles.log"
                        : anglingCheck ? "Saved/Validation/Angling.log"
                        : convoyCheck  ? "Saved/Validation/Convoy.log"
                        : bayCheck     ? "Saved/Validation/Moonbay.log"
                        : raidCheck    ? "Saved/Validation/Storm.log"
                        : prints       ? "Saved/Validation/Studio.log"
                        : filming      ? base + ".log"
                        : winterReel   ? "Saved/Validation/winter.log"
                        : winterSoak   ? "Saved/Validation/winter-soak.log"
                        : gardenReel   ? "Saved/Validation/garden.log"
                        : gardenSoak   ? "Saved/Validation/garden-soak.log"
                        : weatherReel  ? "Saved/Validation/weather.log"
                        : scenerySoak  ? "Saved/Validation/scenery-soak.log"
                        : soak         ? "Saved/Validation/soak.log"
                        : scenery      ? "Saved/Validation/scenery.log"
                        : portraits    ? "Saved/Validation/portraits.log"
                        : song         ? "Saved/Validation/song.log"
                        : combat       ? "Saved/Validation/combat.log"
                        : reel         ? "Saved/Validation/reel.log"
                        : test         ? "Saved/Validation/test.log"
                                       : "Saved/runtime.log");
        SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
        WNDCLASSW wc{};
        wc.hInstance = instance;
        wc.lpfnWndProc = process;
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.lpszClassName = L"MofuraStarfall";
        check(RegisterClassW(&wc) != 0, "Window class");
        unsigned w = prints ? 3840 : test ? 1600 : min(1680, GetSystemMetrics(SM_CXSCREEN) - 88),
                 h = prints ? 2160 : test ? 900 : min(int(w * 9 / 16), GetSystemMetrics(SM_CYSCREEN) - 127);
        if (benchmark) {
            w = profiler.width;
            h = profiler.height;
        }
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
            upland::buildPlumes(meshes);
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
                verifyPilot(g, report);
                verifySkiff(g, report);
                verifyVault(g, report);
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
            auto &r = *renderer;
            auto setupStart = chrono::steady_clock::now();
            r.init(wnd, w, h, meshes);
            report << "D3D12 setup "
                   << chrono::duration<double>(chrono::steady_clock::now() - setupStart).count()
                   << " s, embedded " << r.packedStages << ", compiled " << r.compiledStages << endl;
            g.sound.init(test);
            if (validate) {
                verifyOrrery(g, report);
                verifyDawn(g, report);
                verifyPalace(g, report);
                verifyCanopy(g, report);
                verifyAtlas(g, report);
                verifyBookmarks(report);
                verifyStudio(report);
                verifyReel(report);
                verifyStorm(g, report);
                verifyBay(report);
                verifyConvoy(report);
                verifyAngling(report);
                verifyBeaconIsles(g, report);
                verifySanctum(g, report);
                verifyBelfry(g, report);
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
            if (!test)
                g.stormRecord.load("Saved/Storm.json");
            if (!test)
                g.sanctum.load("Saved/Sanctum.json");
            if (!test)
                g.belfry.load("Saved/Belfry.json");
            vector<SanctumFrame> sanctumFrames;
            if(rangeCheck)
                verifyRange(g,report);
            if (belfryCheck)
                verifyBelfry(g, report, &sanctumFrames);
            if (sanctumCheck)
                verifySanctum(g, report, &sanctumFrames);
            vector<harbor::Voyage> harborFrames;
            if (harborCheck)
                verifyBeaconIsles(g, report, &harborFrames);
            vector<angling::Session> fishingFrames;
            if (anglingCheck)
                verifyAngling(report, &fishingFrames);
            vector<convoy::Run> escortFrames;
            if (convoyCheck)
                verifyConvoy(report, &escortFrames);
            vector<bay::Voyage> bayFrames;
            if (bayCheck)
                verifyBay(report, &bayFrames);
            vector<storm::Raid> raidFrames;
            if (raidCheck)
                verifyStorm(g, report, &raidFrames);
            auto &cut = ui.scenery.reel;
            if (validate) {
                check(atlas::Reel{}.write("Saved/Validation/TestReel.json", true), "Reset test timeline");
                cut.load("Saved/Validation/TestReel.json");
            } else if (!test)
                cut.load("Saved/StarReel.json");
            bool startReel = !test && wcsstr(cmd, L"--star-reel");
            if (benchmark) {
                ui.mode = Mode::Game;
                ui.reviewing = ui.replace = false;
                if (profiler.route == "belfry")
                    g.enterSanctum(true, false, false, true);
                else if (profiler.route == "east-watch")
                    g.openEastWatch({}, false);
                else {
                    g.openRange({});
                    if (profiler.route == "capital")
                        g.approachCapital();
                    else if (!upland::plate(g.hero.p))
                        g.changePlate(false);
                }
            } else if (prints || startReel || (!test && wcsstr(cmd, L"--star-studio"))) {
                if (prints)
                    fs::create_directories("Saved/Validation/Prints");
                ui.scenery.openAtlas(prints ? "" : "Saved/StarAtlas.json");
                ui.scenery.route.focus = 5;
                ui.scenery.studio.open(ui.scenery.route, ui.scenery.skiff);
                if (startReel) {
                    if (!cut.blocked && !fs::exists(cut.file))
                        cut.example();
                    cut.enter(ui.scenery.studio);
                }
            } else if (!test && wcsstr(cmd, L"--east-watch")) {
                const fs::path record = "Saved/EastWatch.json";
                g.openEastWatch(record, fs::exists(record));
                ui.reviewing = ui.replace = false;
                ui.mode = Mode::Game;
                SetWindowTextW(wnd, L"STARFALL   |   동쪽 초소  ·  별도 여정");
            } else if (!test && wcsstr(cmd, L"--yangyang")) {
                view.inspectPlayer();
            } else if (!test && wcsstr(cmd, L"--flotilla")) {
                g.openRange("Saved/Highlands.json");
                g.goFleet();
            } else if (!test && wcsstr(cmd, L"--vanguard")) {
                g.openRange("Saved/Highlands.json");
                g.goFort(g.trek.log.nextFort());
            } else if (!test && wcsstr(cmd, L"--ember")) {
                g.openRange("Saved/Highlands.json");
                g.goHeart();
            } else if (!test && wcsstr(cmd, L"--redmoon")) {
                g.openRange("Saved/Highlands.json");
                if (!upland::plate(g.hero.p))
                    g.changePlate(false);
            } else if (!test && wcsstr(cmd, L"--capital")) {
                g.openRange("Saved/Highlands.json");
                g.approachCapital();
            } else if (!test && wcsstr(cmd, L"--moonlight")) {
                g.openRange("Saved/Highlands.json");
                g.trek.sky.set(2);
                g.pitch = .036f;
                g.zoom = 5.65f;
            } else if (!test && wcsstr(cmd, L"--highlands")) {
                g.openRange("Saved/Highlands.json");
            } else if (!test && wcsstr(cmd, L"--belfry")) {
                ui.openSanctum(true);
            } else if (!test && wcsstr(cmd, L"--sanctum")) {
                ui.openSanctum();
            } else if (harborCheck || (!test && wcsstr(cmd, L"--beacon-isles"))) {
                ui.openStorm();
                ui.scenery.port.open(g.stormRecord);
                if (harborCheck)
                    check(ui.scenery.active && ui.scenery.port.active && ui.scenery.port.port() == 4,
                          "Beacon Isles startup");
            } else if (!test && wcsstr(cmd, L"--angling")) {
                ui.openStorm();
                ui.scenery.fishing.open(g.stormRecord.fishing);
            } else if (!test && wcsstr(cmd, L"--convoy")) {
                ui.openStorm();
                ui.scenery.escort.open(false, g.stormRecord.gear, g.stormRecord.fishing.allWaters());
            } else if (!test && wcsstr(cmd, L"--moonbay")) {
                ui.openStorm();
                ui.scenery.salvage.open(false, 0, g.stormRecord.reinforced());
            } else if (!test && wcsstr(cmd, L"--storm-raid"))
                ui.openStorm();
            else if (!test && wcsstr(cmd, L"--star-atlas"))
                ui.scenery.openAtlas("Saved/StarAtlas.json");
            else if (!test && wcsstr(cmd, L"--sky-garden")) {
                ui.scenery.begin();
                ui.scenery.enterCanopy();
            }
            ui.scenery.director.testExport = validate && wcsstr(cmd, L"--test-export");
            cinema::Movie movie;
            bool flightJob = job && fs::exists(base + ".flight.json");
            bool riverJob = job && fs::exists(base + ".river.json");
            bool reelJob = job && fs::exists(base + ".reel.json");
            if (reelJob) {
                ui.scenery.openAtlas({});
                cut.load(base + ".reel.json");
                check(!cut.blocked && !cut.shots.empty(), "Read film timeline");
                captureFrames = cut.length();
                movie.begin(base + ".mp4", captureFrames, cut.canvas());
                report << "Star Reel · " << captureFrames << " frames · " << movie.width << " x "
                       << movie.height << " · " << cut.canvas().key << endl;
            } else if (studioFilm) {
                ui.scenery.openAtlas({});
                ui.scenery.studio.active = true;
                captureFrames = atlas::Studio::totalFrames;
                movie.begin(base + ".mp4", captureFrames);
                report << "Studio · " << captureFrames << " frames" << endl;
            } else if (atlasFilm) {
                ui.scenery.openAtlas({});
                ui.scenery.route.reel = !compassFilm;
                if (compassFilm)
                    ui.scenery.route.previewPoints();
                captureFrames = compassFilm ? atlas::Route::previewFrames : atlas::Route::filmFrames();
                movie.begin(base + ".mp4", captureFrames);
                report << "Atlas · " << captureFrames << " frames" << endl;
            } else if (riverFilm || riverJob) {
                ui.scenery.begin();
                ui.scenery.sail(vaultFilm);
                if (canopyFilm)
                    ui.scenery.enterCanopy();
                if (palaceFilm)
                    ui.scenery.enterPalace();
                if (dawnFilm)
                    ui.scenery.archipelago();
                if (chartFilm)
                    ui.scenery.examine();
                if (snowyRiver) {
                    ui.scenery.weather.toggleWinter();
                    ui.scenery.hidden = true;
                }
                if (riverJob) {
                    ui.scenery.hidden = true;
                    ui.scenery.riverTape.load(base + ".river.json", g.world);
                }
                captureFrames = riverJob ? int(ui.scenery.riverTape.frames.size()) : 36 * cinema::Movie::fps;
                movie.begin(base + ".mp4", captureFrames);
                report << ((canopyFilm || (riverJob && ui.scenery.riverTape.frames.front().state.trail.active))
                               ? "Canopy journey "
                           : (palaceFilm || (riverJob && ui.scenery.riverTape.frames.front().state.walk.active))
                               ? "Palace visit "
                           : (dawnFilm || (riverJob && ui.scenery.riverTape.frames.front().state.sea.active))
                               ? "Dawn voyage "
                           : (vaultFilm || (riverJob && ui.scenery.riverTape.frames.front().state.cavern))
                               ? "Grotto voyage "
                               : "River voyage ")
                       << captureFrames << " frames" << endl;
            } else if (flightJob || helmFilm) {
                ui.scenery.begin();
                ui.scenery.helm(true, g.world);
                auto &tape = ui.scenery.tape;
                if (flightJob) {
                    ui.scenery.hidden = true;
                    tape.load(base + ".flight.json");
                }
                captureFrames = flightJob ? int(tape.frames.size()) : 36 * cinema::Movie::fps;
                movie.begin(base + ".mp4", captureFrames);
                report << "Pilot gameplay " << captureFrames << " frames" << endl;
            } else if (filming) {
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
            json sceneryBefore,studioBefore;
            float studioClock=0;
            int studioStamps=0;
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
                    profiler.Stats.Discontinuity();
                    Sleep(40);
                    continue;
                }
                // Scripted game checks use 1600 x 900 mouse coordinates. Windows can clamp
                // even a hidden window to the size of a remote or headless desktop.
                const bool fixedViewport = test && !soak && !reel && !prints;
                if (fixedViewport)
                    r.resize(w, h);
                else if (reelJob)
                    r.resize(movie.width, movie.renderHeight);
                else if (prints)
                    r.resize(i < atlas::count ? w : h, i < atlas::count ? h : w);
                else
                    r.resize(rect.right, rect.bottom);
                auto now = chrono::steady_clock::now();
                const auto beforeLimit = now;
                if ((!test || soak) && i > 0 && now - then < chrono::milliseconds(8)) {
                    this_thread::sleep_until(then + chrono::milliseconds(8));
                    now = chrono::steady_clock::now();
                }
                float dt = min(.065f, chrono::duration<float>(now - then).count());
                then = now;
                ImGui_ImplDX12_NewFrame();
                ImGui_ImplWin32_NewFrame();
                if (reelJob || fixedViewport)
                    ImGui::GetIO().DisplaySize = {float(r.w), float(r.h)};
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
                    for (auto [frame, key] : array<pair<int, ImGuiKey>, 12>{{{596, ImGuiKey_9},
                                                                             {598, ImGuiKey_Space},
                                                                             {615, ImGuiKey_V},
                                                                             {622, ImGuiKey_P},
                                                                             {624, ImGuiKey_F5},
                                                                             {626, ImGuiKey_F7},
                                                                             {628, ImGuiKey_P},
                                                                             {630, ImGuiKey_R},
                                                                             {634, ImGuiKey_F4},
                                                                             {636, ImGuiKey_F4},
                                                                             {638, ImGuiKey_9},
                                                                             {676, ImGuiKey_F4}}})
                        if (i == frame || i == frame + 1)
                            io.AddKeyEvent(key, i == frame);
                    if (i == 600)
                        for (int j = 0; j < 52; j++)
                            ui.scenery.pilot.advance(.06f, {});
                    if (i == 601 || i == 621)
                        for (auto code : {ImGuiKey_W, ImGuiKey_D, ImGuiKey_E})
                            io.AddKeyEvent(code, i == 601);
                    if (i == 631)
                        for (int j = 0; j < 166; j++)
                            ui.scenery.pilot.advance(.06f, {});
                    for (auto [frame, code] : array<pair<int, ImGuiKey>, 10>{{{678, ImGuiKey_F4},
                                                                              {680, ImGuiKey_0},
                                                                              {692, ImGuiKey_V},
                                                                              {696, ImGuiKey_P},
                                                                              {698, ImGuiKey_F5},
                                                                              {700, ImGuiKey_F7},
                                                                              {702, ImGuiKey_P},
                                                                              {704, ImGuiKey_R},
                                                                              {706, ImGuiKey_F10},
                                                                              {744, ImGuiKey_F4}}})
                        if (i == frame || i == frame + 1)
                            io.AddKeyEvent(code, i == frame);
                    for (auto [frame, code] : array<pair<int, ImGuiKey>, 12>{{{846, ImGuiKey_F4},
                                                                              {848, ImGuiKey_J},
                                                                              {850, ImGuiKey_Space},
                                                                              {852, ImGuiKey_2},
                                                                              {854, ImGuiKey_D},
                                                                              {856, ImGuiKey_P},
                                                                              {858, ImGuiKey_P},
                                                                              {860, ImGuiKey_R},
                                                                              {902, ImGuiKey_B},
                                                                              {904, ImGuiKey_J},
                                                                              {906, ImGuiKey_V},
                                                                              {908, ImGuiKey_Escape}}})
                        if (i == frame || i == frame + 1)
                            io.AddKeyEvent(code, i == frame);
                    if (i == 862 || i == 865)
                        io.AddKeyEvent(ImGuiKey_G, i == 862);
                    for (auto [frame, code] : array<pair<int, ImGuiKey>, 18>{{{910, ImGuiKey_F4},
                                                                              {912, ImGuiKey_L},
                                                                              {917, ImGuiKey_V},
                                                                              {919, ImGuiKey_P},
                                                                              {921, ImGuiKey_P},
                                                                              {923, ImGuiKey_R},
                                                                              {962, ImGuiKey_J},
                                                                              {964, ImGuiKey_L},
                                                                              {966, ImGuiKey_J},
                                                                              {968, ImGuiKey_0},
                                                                              {970, ImGuiKey_B},
                                                                              {972, ImGuiKey_L},
                                                                              {974, ImGuiKey_Escape},
                                                                              {976, ImGuiKey_F4},
                                                                              {978, ImGuiKey_J},
                                                                              {982, ImGuiKey_L},
                                                                              {984, ImGuiKey_J},
                                                                              {986, ImGuiKey_Escape}}})
                        if (i == frame || i == frame + 1)
                            io.AddKeyEvent(code, i == frame);
                    if (i == 914 || i == 917)
                        for (auto code : {ImGuiKey_W, ImGuiKey_D})
                            io.AddKeyEvent(code, i == 914);
                    if (i == 925 || i == 927)
                        io.AddKeyEvent(ImGuiKey_G, i == 925);
                    if (i == 980) {
                        auto &a = ui.scenery.skiff;
                        for (int k = 0; k < 680; k++)
                            a.example(1.f / 30);
                    }
                    for (auto [frame, code] : array<pair<int, ImGuiKey>, 13>{{{988, ImGuiKey_F4},
                                                                              {990, ImGuiKey_I},
                                                                              {995, ImGuiKey_P},
                                                                              {997, ImGuiKey_P},
                                                                              {999, ImGuiKey_R},
                                                                              {1040, ImGuiKey_L},
                                                                              {1043, ImGuiKey_F},
                                                                              {1045, ImGuiKey_R},
                                                                              {1047, ImGuiKey_L},
                                                                              {1049, ImGuiKey_Escape},
                                                                              {1051, ImGuiKey_F4},
                                                                              {1053, ImGuiKey_I},
                                                                              {1055, ImGuiKey_Escape}}})
                        if (i == frame || i == frame + 1)
                            io.AddKeyEvent(code, i == frame);
                    for (auto [frame, code] : array<pair<int, ImGuiKey>, 14>{{{1057, ImGuiKey_F4},
                                                                              {1059, ImGuiKey_O},
                                                                              {1061, ImGuiKey_F},
                                                                              {1065, ImGuiKey_P},
                                                                              {1067, ImGuiKey_P},
                                                                              {1069, ImGuiKey_R},
                                                                              {1110, ImGuiKey_I},
                                                                              {1113, ImGuiKey_F},
                                                                              {1115, ImGuiKey_R},
                                                                              {1117, ImGuiKey_I},
                                                                              {1119, ImGuiKey_L},
                                                                              {1121, ImGuiKey_O},
                                                                              {1123, ImGuiKey_L},
                                                                              {1125, ImGuiKey_Escape}}})
                        if (i == frame || i == frame + 1)
                            io.AddKeyEvent(code, i == frame);
                    if (i == 1127) {
                        ofstream("Saved/Validation/AtlasInput.json") << R"({"version":1,"places":0})";
                        fs::create_directories("Saved/Validation/AtlasInput");
                        for (int k = 1; k <= 6; ++k)
                            ofstream(format("Saved/Validation/AtlasInput/{}.json", k))
                                << json{{"version", 1}, {"place", k}, {"state", nullptr}};
                    }
                    if (i == 1127 || i == 1181) {
                        sceneryBefore = g.hero;
                        clockBefore = g.clock;
                    }
                    for (auto [frame, code] : array<pair<int, ImGuiKey>, 19>{{{1127, ImGuiKey_F4},
                                                                              {1129, ImGuiKey_M},
                                                                              {1131, ImGuiKey_6},
                                                                              {1137, ImGuiKey_F},
                                                                              {1140, ImGuiKey_W},
                                                                              {1142, ImGuiKey_P},
                                                                              {1144, ImGuiKey_P},
                                                                              {1146, ImGuiKey_M},
                                                                              {1148, ImGuiKey_M},
                                                                              {1151, ImGuiKey_R},
                                                                              {1153, ImGuiKey_Enter},
                                                                              {1155, ImGuiKey_Escape},
                                                                              {1157, ImGuiKey_1},
                                                                              {1159, ImGuiKey_Enter},
                                                                              {1171, ImGuiKey_F8},
                                                                              {1173, ImGuiKey_F8},
                                                                              {1175, ImGuiKey_R},
                                                                              {1179, ImGuiKey_Escape},
                                                                              {1181, ImGuiKey_F4}}})
                        if (i == frame || i == frame + 1)
                            io.AddKeyEvent(code, i == frame);
                    if (i == 1183 || i == 1184)
                        io.AddKeyEvent(ImGuiKey_M, i == 1183);
                    if (i == 1187 || i == 1188)
                        io.AddKeyEvent(ImGuiKey_F4, i == 1187);
                    for (auto [frame, code] : array<pair<int, ImGuiKey>, 13>{{{1190, ImGuiKey_F4},
                                                                              {1192, ImGuiKey_M},
                                                                              {1194, ImGuiKey_6},
                                                                              {1196, ImGuiKey_Enter},
                                                                              {1200, ImGuiKey_F4},
                                                                              {1202, ImGuiKey_F4},
                                                                              {1204, ImGuiKey_M},
                                                                              {1206, ImGuiKey_F},
                                                                              {1210, ImGuiKey_Tab},
                                                                              {1212, ImGuiKey_Tab},
                                                                              {1214, ImGuiKey_P},
                                                                              {1216, ImGuiKey_M},
                                                                              {1219, ImGuiKey_Escape}}})
                        if (i == frame || i == frame + 1)
                            io.AddKeyEvent(code, i == frame);
                    for (auto [frame, code] : array<pair<int, ImGuiKey>, 26>{
                             {{1222, ImGuiKey_F4},     {1224, ImGuiKey_M},     {1226, ImGuiKey_F},
                              {1230, ImGuiKey_F9},     {1232, ImGuiKey_G},     {1234, ImGuiKey_V},
                              {1236, ImGuiKey_C},      {1238, ImGuiKey_E},     {1242, ImGuiKey_F12},
                              {1244, ImGuiKey_4},      {1246, ImGuiKey_Space}, {1254, ImGuiKey_Period},
                              {1256, ImGuiKey_F8},     {1258, ImGuiKey_F8},    {1260, ImGuiKey_Home},
                              {1262, ImGuiKey_Escape}, {1265, ImGuiKey_M},     {1267, ImGuiKey_F9},
                              {1271, ImGuiKey_C},      {1273, ImGuiKey_C},     {1275, ImGuiKey_F12},
                              {1278, ImGuiKey_R},      {1280, ImGuiKey_F9},    {1282, ImGuiKey_Escape},
                              {1276, ImGuiKey_C},      {1269, ImGuiKey_3}}})
                        if (i == frame || i == frame + 1)
                            io.AddKeyEvent(code, i == frame);
                    for (auto [frame, button] : initializer_list<pair<int, ImGuiKey>>{
                             {1391, ImGuiKey_F4},     {1393, ImGuiKey_M},      {1395, ImGuiKey_F1},
                             {1399, ImGuiKey_Enter},  {1404, ImGuiKey_Space},  {1427, ImGuiKey_P},
                             {1431, ImGuiKey_P},      {1433, ImGuiKey_Escape}, {1436, ImGuiKey_R},
                             {1439, ImGuiKey_F1},     {1442, ImGuiKey_Escape}, {1445, ImGuiKey_F1},
                             {1447, ImGuiKey_L},      {1451, ImGuiKey_F1},     {1454, ImGuiKey_Enter},
                             {1457, ImGuiKey_F1},     {1460, ImGuiKey_F4},     {1462, ImGuiKey_F1},
                             {1464, ImGuiKey_Escape}, {1466, ImGuiKey_B},      {1468, ImGuiKey_F1},
                             {1470, ImGuiKey_F1},     {1472, ImGuiKey_B},      {1475, ImGuiKey_F1},
                             {1477, ImGuiKey_T},      {1479, ImGuiKey_Enter},  {1481, ImGuiKey_E},
                             {1483, ImGuiKey_Space},  {1493, ImGuiKey_P},      {1497, ImGuiKey_R},
                             {1500, ImGuiKey_F},      {1503, ImGuiKey_F1},     {1506, ImGuiKey_0},
                             {1508, ImGuiKey_1},      {1510, ImGuiKey_Enter},  {1513, ImGuiKey_F1},
                             {1515, ImGuiKey_F1},     {1517, ImGuiKey_T},      {1519, ImGuiKey_A},
                             {1521, ImGuiKey_D},      {1523, ImGuiKey_Escape}, {1525, ImGuiKey_Escape},
                             {1528, ImGuiKey_F1},     {1530, ImGuiKey_C},      {1532, ImGuiKey_Enter},
                             {1534, ImGuiKey_Space},  {1550, ImGuiKey_P},      {1553, ImGuiKey_R},
                             {1557, ImGuiKey_1},      {1560, ImGuiKey_2},      {1567, ImGuiKey_Tab},
                             {1569, ImGuiKey_F1},     {1571, ImGuiKey_T},      {1573, ImGuiKey_Enter},
                             {1575, ImGuiKey_F1},     {1577, ImGuiKey_Escape},
                             {1580, ImGuiKey_F1},     {1582, ImGuiKey_N},      {1584, ImGuiKey_D},
                             {1586, ImGuiKey_A},      {1611, ImGuiKey_P},      {1613, ImGuiKey_P},
                             {1623, ImGuiKey_J},      {1625, ImGuiKey_DownArrow}, {1627, ImGuiKey_Enter},
                             {1629, ImGuiKey_2},      {1631, ImGuiKey_F1},     {1633, ImGuiKey_Escape},
                             {1636, ImGuiKey_F1},     {1638, ImGuiKey_H},
                             {1644, ImGuiKey_R},      {1647, ImGuiKey_Space},
                             {1669, ImGuiKey_M},      {1671, ImGuiKey_X},      {1674, ImGuiKey_F},
                             {1676, ImGuiKey_F1},     {1678, ImGuiKey_E},      {1680, ImGuiKey_F1},
                             {1682, ImGuiKey_H},      {1686, ImGuiKey_Enter},  {1688, ImGuiKey_2},
                             {1690, ImGuiKey_F},      {1692, ImGuiKey_F1},     {1694, ImGuiKey_3},
                             {1696, ImGuiKey_F},      {1698, ImGuiKey_F1},     {1700, ImGuiKey_4},
                             {1702, ImGuiKey_F},      {1704, ImGuiKey_F1},     {1706, ImGuiKey_F1},
                             {1708, ImGuiKey_Escape}, {1712, ImGuiKey_F11},    {1714, ImGuiKey_2},
                             {1716, ImGuiKey_Enter},  {1718, ImGuiKey_Tab},    {1720, ImGuiKey_3},
                             {1722, ImGuiKey_H},      {1724, ImGuiKey_Escape}, {1728, ImGuiKey_E},
                             {1732, ImGuiKey_M},      {1734, ImGuiKey_Tab},    {1736, ImGuiKey_Enter},
                             {1738, ImGuiKey_Escape}, {1740, ImGuiKey_R},      {1742, ImGuiKey_Escape},
                             {1744, ImGuiKey_X},      {1747, ImGuiKey_F11},    {1749, ImGuiKey_V},
                             {1751, ImGuiKey_Tab},    {1753, ImGuiKey_3},      {1755, ImGuiKey_Enter},
                             {1758, ImGuiKey_E},      {1761, ImGuiKey_F},      {1765, ImGuiKey_Escape},
                             {1767, ImGuiKey_Escape}, {1772, ImGuiKey_M},      {1774, ImGuiKey_Tab},
                             {1776, ImGuiKey_Enter},  {1778, ImGuiKey_Escape}, {1780, ImGuiKey_R},
                             {1782, ImGuiKey_Escape}, {1784, ImGuiKey_M},      {1786, ImGuiKey_V},
                             {1788, ImGuiKey_Escape}}) {
                        if (i == frame || i == frame + 1)
                            io.AddKeyEvent(button, i == frame);
                    }
                    if (i == 1640 || i == 1642) {
                        float scale = min(io.DisplaySize.x / 1540.f, io.DisplaySize.y / 900.f);
                        if (i == 1640)
                            io.AddMousePosEvent(160 * scale, io.DisplaySize.y - 45 * scale);
                        else
                            io.AddMousePosEvent(io.DisplaySize.x * .5f + 145 * scale,
                                                io.DisplaySize.y * .5f - 201 * scale);
                    }
                    if (i >= 1640 && i <= 1643)
                        io.AddMouseButtonEvent(0, i % 2 == 0);
                    if (i == 1646 || i == 1666)
                        io.AddKeyEvent(ImGuiKey_W, i == 1646);
                    if (i == 1588 || i == 1610)
                        io.AddKeyEvent(ImGuiKey_F, i == 1588);
                    if (i == 1618 || i == 1621)
                        io.AddMouseButtonEvent(0, i == 1618);
                    if (i == 1534 || i == 1546)
                        io.AddKeyEvent(ImGuiKey_W, i == 1534);
                    if (i == 1562 || i == 1564)
                        io.AddMouseButtonEvent(0, i == 1562);
                    if (i == 1481 || i == 1491)
                        io.AddKeyEvent(ImGuiKey_W, i == 1481);
                    if (i == 1401 || i == 1425) {
                        io.AddKeyEvent(ImGuiKey_D, i == 1401);
                        io.AddMouseButtonEvent(0, i == 1401);
                    }
                    if (i == 1285)
                        ui.scenery.director.testExport = wcsstr(cmd, L"--test-reel-export") != nullptr;
                    for (auto [frame, code] : initializer_list<pair<int, ImGuiKey>>{
                             {1286, ImGuiKey_F4},     {1288, ImGuiKey_M},     {1290, ImGuiKey_F9},
                             {1292, ImGuiKey_K},      {1294, ImGuiKey_Tab},   {1296, ImGuiKey_Delete},
                             {1298, ImGuiKey_F6},     {1300, ImGuiKey_F10},   {1302, ImGuiKey_DownArrow},
                             {1306, ImGuiKey_Enter},  {1310, ImGuiKey_F11},   {1312, ImGuiKey_3},
                             {1314, ImGuiKey_Equal},  {1316, ImGuiKey_V},     {1318, ImGuiKey_T},
                             {1322, ImGuiKey_Delete}, {1326, ImGuiKey_Space}, {1348, ImGuiKey_Escape},
                             {1352, ImGuiKey_P},      {1358, ImGuiKey_Space}, {1360, ImGuiKey_2},
                             {1362, ImGuiKey_Enter},  {1364, ImGuiKey_5},     {1366, ImGuiKey_U},
                             {1368, ImGuiKey_Tab},    {1380, ImGuiKey_F10},   {1382, ImGuiKey_UpArrow},
                             {1384, ImGuiKey_Escape}, {1386, ImGuiKey_Tab},   {1388, ImGuiKey_F4}})
                        if (i == frame || i == frame + 1)
                            io.AddKeyEvent(code, i == frame);
                    for (auto [frame, x, y] :
                         initializer_list<tuple<int, float, float>>{{1320, 448.f, 800.f},
                                                                    {1324, 1434.f, 800.f},
                                                                    {1350, 800.f, 598.f},
                                                                    {1372, 1409.f, 695.f},
                                                                    {1374, 1090.f, 60.f},
                                                                    {1376, 1290.f, 397.f}})
                        if (i == frame || i == frame + 1) {
                            io.AddMousePosEvent(x, y);
                            io.AddMouseButtonEvent(0, i == frame);
                        }
                    if (i == 1240 || i == 1241 || i == 1251 || i == 1252) {
                        if (i < 1250)
                            io.AddMousePosEvent(750, 456);
                        else
                            io.AddMousePosEvent(1010, 754);
                        io.AddMouseButtonEvent(0, i == 1240 || i == 1251);
                    }
                    if (i == 1238)
                        io.AddMouseWheelEvent(0, 2);
                    if (i == 1133 || i == 1134) {
                        auto p = atlas::anchor(1, 1600, 900);
                        io.AddMousePosEvent(p.x, p.y);
                        io.AddMouseButtonEvent(0, i == 1133);
                    }
                    if (i >= 1127) {
                        auto &s = ui.scenery;
                        auto fast = [&]() { s.route.tick(s.skiff, s.riverTape, 1.f / 30, {}, [](auto...) {}); };
                        if (i == 1199)
                            for (int j = 0; j < 275; ++j)
                                fast();
                        if (i == 1139 || i == 1150 || i == 1160 || i == 1198 || i == 1208 || i == 1228)
                            for (int j = 0; j < 60 && s.route.busy(); j++)
                                fast();
                        if (i >= 1161 && i <= 1166) {
                            for (int j = 0; j < 1350 && (s.route.chapter != i - 1161 || s.route.play < 9.5f);
                                 j++)
                                fast();
                            check(s.route.chapter == i - 1161 && !s.route.browsing,
                                  "Atlas manual to automatic route");
                        }
                        if (i == 1167)
                            for (int j = 0; j < 1130 && s.route.finale < 1.2f; j++)
                                fast();
                        if (i == 1168 || i == 1169 || i == 1170 || i == 1177)
                            for (int j = 0; j < 100; j++)
                                fast();
                    }
                    if (i == 1073 || i == 1074)
                        io.AddKeyEvent(ImGuiKey_Enter, i == 1073);
                    if (i == 1062 || i == 1065)
                        io.AddKeyEvent(ImGuiKey_A, i == 1062);
                    if (i == 1071 || i == 1073)
                        io.AddKeyEvent(ImGuiKey_G, i == 1071);
                    if (i == 1112 || i == 1120)
                        for (int k = 0; k < 1050; k++)
                            ui.scenery.skiff.example(1.f / 30);
                    if (i == 992 || i == 995)
                        for (auto code : {ImGuiKey_W, ImGuiKey_RightArrow})
                            io.AddKeyEvent(code, i == 992);
                    if (i == 1001 || i == 1003)
                        io.AddKeyEvent(ImGuiKey_G, i == 1001);
                    if (i == 1042)
                        for (int k = 0; k < 1050; k++)
                            ui.scenery.skiff.example(1.f / 30);
                    if (i == 786 || i == 846 || i == 910 || i == 976 || i == 988 || i == 1051 || i == 1057) {
                        positionBefore = g.hero.p;
                        sceneryBefore = g.hero;
                        clockBefore = g.clock;
                    }
                    for (auto [frame, code] : array<pair<int, ImGuiKey>, 10>{{{786, ImGuiKey_F4},
                                                                              {788, ImGuiKey_B},
                                                                              {792, ImGuiKey_Space},
                                                                              {795, ImGuiKey_P},
                                                                              {797, ImGuiKey_V},
                                                                              {799, ImGuiKey_P},
                                                                              {801, ImGuiKey_R},
                                                                              {840, ImGuiKey_0},
                                                                              {842, ImGuiKey_B},
                                                                              {844, ImGuiKey_Escape}}})
                        if (i == frame || i == frame + 1)
                            io.AddKeyEvent(code, i == frame);
                    if (i == 790) {
                        for (int j = 0; j < 88; j++)
                            vault::advance(ui.scenery.skiff, .05f, 1, 0, true, false, false);
                    }
                    if (i == 746) {
                        g.travel(land(29, 32));
                        positionBefore = g.hero.p;
                        sceneryBefore = g.hero;
                        clockBefore = g.clock;
                    }
                    for (auto [frame, code] : array<pair<int, ImGuiKey>, 3>{
                             {{746, ImGuiKey_0}, {780, ImGuiKey_F8}, {784, ImGuiKey_Escape}}})
                        if (i == frame || i == frame + 1)
                            io.AddKeyEvent(code, i == frame);
                    if (i == 748 || i == 782)
                        io.AddKeyEvent(ImGuiKey_G, i == 748);
                    if (i == 682 || i == 696)
                        for (auto code : {ImGuiKey_W, ImGuiKey_D})
                            io.AddKeyEvent(code, i == 682);
                    if (i == 678 || i == 440 || i == 514 || i == 552 || i == 586 || i == 596 || i == 636) {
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
                if (modelCheck && i >= 20) {
                    auto &io = ImGui::GetIO();
                    if (i == 20 || i == 21)
                        io.AddKeyEvent(ImGuiKey_Y, i == 20);
                    if (i == 22 || i == 23)
                        io.AddKeyEvent(ImGuiKey_H, i == 22);
                    if (i == 24 || i == 26) {
                        io.AddKeyEvent(ImGuiMod_Ctrl, true);
                        io.AddKeyEvent(ImGuiKey_Y, true);
                    }
                    if (i == 25 || i == 27) {
                        io.AddKeyEvent(ImGuiKey_Y, false);
                        io.AddKeyEvent(ImGuiMod_Ctrl, false);
                    }
                }
                if(rangeCheck)highlandsKeys(i);
                ImGui::NewFrame();
                using Timing = star::FrameHistory;
                profiler.start(r.r, uint64_t(i) + 1, r.w, r.h, Timing::Ms(beforeLimit, now));
                const auto tickStart = Timing::Clock::now();
                string capture;
                if (benchmark) {
                    // Fixed simulation steps keep the route identical across faster and slower builds.
                    constexpr float step = 1.f / 60;
                    if (g.trek.active) {
                        upland::Input movement;
                        movement.up = 1;
                        movement.run = true;
                        movement.turn = .002f * cosf(i * .026f);
                        g.rangeTick(step, movement);
                    } else if (g.raid.active)
                        g.tick(step, belfryPilot(g));
                    else {
                        Controls movement;
                        movement.forward = true;
                        g.tick(step, movement);
                    }
                    capture = profiler.screenshot(i);
                } else if (filming) {
                    if (reelJob) {
                        cut.sample(ui.scenery.studio, i, i > 0, [&](auto name, float volume, float rate) {
                            movie.cue(g.sound, i, name, volume, rate);
                        });
                        if (i == cut.start(cut.selected))
                            report << "Frame " << i << " · " << atlas::names[ui.scenery.studio.chapter]
                                   << endl;
                    } else if (studioFilm) {
                        auto &s = ui.scenery.studio;
                        s.movie(i, [&](auto name, float volume, float rate) {
                            movie.cue(g.sound, i, name, volume, rate);
                        });
                        if (i % atlas::Studio::takeFrames == 0)
                            report << "Frame " << i << " · " << atlas::names[s.chapter] << endl;
                    } else if (atlasFilm) {
                        auto &s = ui.scenery;
                        auto &r = s.route;
                        int old = r.chapter;
                        bool map = r.browsing;
                        auto cue = [&](auto name, float volume, float rate) {
                            movie.cue(g.sound, i, name, volume, rate);
                        };
                        if (compassFilm)
                            r.preview(i, s.skiff, s.riverTape, cue);
                        else
                            r.movie(s.skiff, s.riverTape, cue);
                        if (old != r.chapter || map != r.browsing)
                            report << "Frame " << i << " · " << (r.browsing ? "Atlas" : atlas::names[r.chapter])
                                   << " · " << r.journal.progress() << " stamps" << endl;
                    } else if (riverFilm || riverJob) {
                        auto &a = ui.scenery.skiff;
                        water::Sample before = a;
                        if (riverJob)
                            ui.scenery.riverTape.apply(i, a);
                        else {
                            a.example(1.f / 30);
                            if (snowyRiver)
                                ui.scenery.weather.tick(1.f / 30, g.sound, a.time, false);
                        }
                        if (i)
                            water::effects(before, a, [&](auto name, float gain, float rate) {
                                movie.cue(g.sound, i, name, gain, rate);
                            });
                        if (a.trail.active && (a.trail.count() != before.trail.count() ||
                                               a.trail.done() != before.trail.done()))
                            report << i << " · feathers " << a.trail.count() << " bloom " << a.trail.done() << endl;
                        if (a.walk.active && a.walk.target() != before.walk.target())
                            report << i << " · court stage " << a.walk.target() << endl;
                        if (before.chart.locks != a.chart.locks)
                            report << i << " · constellation " << a.chart.locks << endl;
                        if (before.caught != a.caught)
                            report << i
                                   << (a.sea.active ? " · beacon "
                                       : a.cavern   ? " · seal "
                                                    : " · lotus ")
                                   << a.caught << " z " << a.z << endl;
                    } else if (helmFilm || flightJob) {
                        auto &a = ui.scenery.pilot;
                        auto before = a.stage;
                        int passed = a.passed;
                        if (flightJob) {
                            ui.scenery.tape.apply(i, a);
                            if (i == 0) {
                                before = a.stage;
                                passed = a.passed;
                            }
                        } else
                            a.example(1.f / 30);
                        if (before != a.stage && a.stage == a.Rising)
                            movie.cue(g.sound, i, "glide", .34f);
                        if (before != a.stage && a.stage == a.Complete)
                            movie.cue(g.sound, i, "windchime", .35f);
                        if (a.passed > passed)
                            movie.cue(g.sound, i, a.done() ? "resonance" : "align", .46f, 1.f + .022f * a.passed);
                        if (a.stage != before || a.passed != passed)
                            report << i << " · phase " << int(a.stage) << " marks " << a.passed << " time "
                                   << a.run << endl;
                    } else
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
                } else if (prints) {
                    auto &s = ui.scenery.studio;
                    s.print(i % atlas::count, i >= atlas::count);
                    capture = format("Saved/Validation/Prints/{:02}-{}.png", s.chapter + 1,
                                     s.crop ? "Vertical" : "Landscape");
                } else if (modelCheck) {
                    playerCheck(ui, i, report);
                    capture = format("Saved/Validation/yangyang-{}.ppm", i);
                } else if (rangeCheck) {
                    if (i >= 208)
                        capitalFrame(ui, i);
                    else if (i >= 178)
                        skyFrame(ui, i, report);
                    else if (i < 21)
                        rangeFrame(ui, i);
                    else if(i>=60&&i<80)redmoonFrame(ui,i);
                    else if(i>=90&&i<100)heartFrame(ui,i);
                    else if(i>=148&&i<162)fleetFrame(ui,i);
                    else if(i>=117&&i<136)siegeFrame(ui,i);
                    else{
                        if(i==21){g.leaveRange();ui.mode=Mode::Create;}
                        if(i==80){g.trek.hidden=false;g.rangeWarp(90);}
                        if(i==100){g.trek.hidden=false;g.goHeart();}
                        if(i>=162)fleetFrame(ui,i);
                        update(ui,1.f/60);
                        checkRangeInput(ui,i,report);
                    }
                    capture=format("Saved/Validation/highlands-{}.ppm",i);
                } else if (sanctumCheck || belfryCheck) {
                    const auto &frame = sanctumFrames.at(i);
                    static_cast<JourneyState &>(g) = frame.combat;
                    g.raid = frame.fight;
                    g.raidBook() = frame.archive;
                    ui.mode = g.trial.result ? Mode::Pause : Mode::Game;
                    view.boom = -1;
                    capture = format("Saved/Validation/{}-{}.ppm", belfryCheck ? "belfry" : "sanctum", i);
                } else if (harborCheck) {
                    ui.scenery.active = true;
                    ui.scenery.port = harborFrames.at(i);
                    capture = format("Saved/Validation/harbor-{}.ppm", i);
                } else if (anglingCheck) {
                    ui.scenery.active = true;
                    ui.scenery.fishing = fishingFrames.at(i);
                    capture = format("Saved/Validation/angling-{}.ppm", i);
                } else if (convoyCheck) {
                    ui.scenery.active = true;
                    auto &a = ui.scenery.escort;
                    a = escortFrames.at(i);
                    if (a.state == convoy::Run::Won && !a.sinking())
                        a.record = g.stormRecord.deliver(a.hard, a.points(), !a.wounds);
                    capture = format("Saved/Validation/convoy-{}.ppm", i);
                } else if (bayCheck) {
                    ui.scenery.active = true;
                    auto &a = ui.scenery.salvage;
                    a = bayFrames.at(i);
                    if (a.mask)
                        a.bank(g.stormRecord, 0);
                    capture = format("Saved/Validation/bay-{}.ppm", i);
                } else if (raidCheck) {
                    ui.scenery.active = true;
                    auto &a = ui.scenery.raid;
                    a = raidFrames.at(i);
                    if (a.state == storm::Raid::Won) {
                        a.record = g.stormRecord.win(a.hard, a.elapsed(), a.hits == 0);
                        a.tick(.6f, {}, [](auto...) {});
                    }
                    capture = format("Saved/Validation/storm-{}.ppm", i);
                } else if (test && i < 68)
                    sample(ui, i, capture);
                else if (test)
                    update(ui, 1.f / 60);
                else if (GetForegroundWindow() == wnd) {
                    update(ui, dt);
                    if (key(ImGuiKey_F12) && !ui.scenery.studio.active)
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
                    if (i == 597)
                        capture = "Saved/Validation/pilot-controls.ppm";
                    if (i == 614)
                        capture = "Saved/Validation/pilot-steer.ppm";
                    if (i == 620)
                        capture = "Saved/Validation/pilot-deck.ppm";
                    if (i == 627)
                        capture = "Saved/Validation/pilot-pause.ppm";
                    if (i == 632)
                        capture = "Saved/Validation/pilot-recall.ppm";
                    if (i == 849)
                        capture = "Saved/Validation/chart-controls.ppm";
                    if (i == 851)
                        capture = "Saved/Validation/chart-miss.ppm";
                    if (i == 855)
                        capture = "Saved/Validation/chart-turn.ppm";
                    if (i == 857)
                        capture = "Saved/Validation/chart-pause.ppm";
                    if (i == 865)
                        capture = "Saved/Validation/chart-guide.ppm";
                    if (i == 903)
                        capture = "Saved/Validation/chart-boat.ppm";
                    if (i == 907)
                        capture = "Saved/Validation/chart-view.ppm";
                    if (i >= 866 && i < 902) {
                        auto &a = ui.scenery.skiff;
                        a.reset(true);
                        a.openChart();
                        for (int j = 0; j < (i - 866) * 30 + 15; j++)
                            a.example(1.f / 30);
                        if (i % 2 == 0)
                            capture = format("Saved/Validation/chart-{:02}.ppm", (i - 866) / 2);
                    }
                    if (i == 991)
                        capture = "Saved/Validation/palace-deck.ppm";
                    if (i == 996)
                        capture = "Saved/Validation/palace-pause.ppm";
                    if (i == 1002)
                        capture = "Saved/Validation/palace-guide.ppm";
                    if (i == 1044)
                        capture = "Saved/Validation/palace-landing.ppm";
                    if (i == 1048)
                        capture = "Saved/Validation/palace-return.ppm";
                    if (i >= 1004 && i < 1040 && i % 2 == 0) {
                        auto &a = ui.scenery.skiff;
                        a.landPalace();
                        for (int j = 0; j < (i - 1003) * 30; j++)
                            a.example(1.f / 30);
                        capture = format("Saved/Validation/palace-{:02}.ppm", (i - 1004) / 2);
                    }
                    if (i == 1130 || i == 1132 || i == 1134 || i == 1139 || i == 1143 || i == 1147 ||
                        i == 1154 || (i >= 1160 && i <= 1172) || i == 1177 || i == 1184)
                        capture = format("Saved/Validation/atlas-{}.ppm", i);
                    if (i==1199 || i==1205 || i==1209 || i==1211 || i==1215 || i==1217)
                        capture = format("Saved/Validation/resume-{}.ppm",i);
                    if (i == 1060 || i == 1066 || i == 1072 || i == 1114 || i == 1118)
                        capture = format("Saved/Validation/cloud-input-{}.ppm", i);
                    if (i >= 1074 && i < 1110 && i % 2 == 0) {
                        auto &a = ui.scenery.skiff;
                        a.takeWing();
                        for (int j = 0; j < (i - 1073) * 30; j++)
                            a.example(1.f / 30);
                        capture = format("Saved/Validation/cloud-{:02}.ppm", (i - 1074) / 2);
                    }
                    if (i == 913)
                        capture = "Saved/Validation/dawn-helm.ppm";
                    if (i == 918)
                        capture = "Saved/Validation/dawn-bow.ppm";
                    if (i == 920)
                        capture = "Saved/Validation/dawn-pause.ppm";
                    if (i == 926)
                        capture = "Saved/Validation/dawn-guide.ppm";
                    if (i >= 928 && i < 962 && i % 2 == 0) {
                        auto &a = ui.scenery.skiff;
                        a.depart();
                        for (int j = 0; j < (i - 927) * 30; j++)
                            a.example(1.f / 30);
                        capture = format("Saved/Validation/dawn-{:02}.ppm", (i - 928) / 2);
                    }
                    if (i == 789)
                        capture = "Saved/Validation/vault-controls.ppm";
                    if (i == 791)
                        capture = "Saved/Validation/vault-lock.ppm";
                    if (i == 798)
                        capture = "Saved/Validation/vault-pause.ppm";
                    if (i >= 804 && i < 840) {
                        auto &a = ui.scenery.skiff;
                        a.reset(true);
                        for (int j = 0; j < (i - 804) * 30 + 15; j++)
                            a.example(1.f / 30);
                        if (i % 2 == 0)
                            capture = format("Saved/Validation/vault-{:02}.ppm", (i - 804) / 2);
                    }
                    if (i == 781)
                        capture = "Saved/Validation/boat-quiet.ppm";
                    if (i == 681)
                        capture = "Saved/Validation/boat-controls.ppm";
                    if (i == 694)
                        capture = "Saved/Validation/boat-bow.ppm";
                    if (i == 701)
                        capture = "Saved/Validation/boat-pause.ppm";
                    if (i == 707)
                        capture = "Saved/Validation/boat-sundown.ppm";
                    if (i >= 708 && i < 744) {
                        auto &a = ui.scenery.skiff;
                        a.reset();
                        for (int j = 0; j < (i - 708) * 30 + 15; j++)
                            a.example(1.f / 30);
                        if (i % 2 == 0)
                            capture = format("Saved/Validation/boat-{:02}.ppm", (i - 708) / 2);
                    }
                    if (i >= 640 && i < 676) {
                        auto &a = ui.scenery.pilot;
                        a.reset();
                        for (int j = 0; j < (i - 640) * 30 + 15; j++)
                            a.example(1.f / 30);
                        if (i % 2 == 0)
                            capture = format("Saved/Validation/pilot-circuit-{:02}.ppm", (i - 640) / 2);
                    }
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
                if (validate && (i == 1231 || i == 1241 || i == 1245 || i == 1255 || i == 1257 || i == 1268 ||
                                 i == 1274 || i == 1279))
                    capture = format("Saved/Validation/studio-{}.ppm", i);
                if (validate && (i == 1293 || i == 1297 || i == 1304 || i == 1308 || i == 1321 || i == 1346 ||
                                 i == 1351 || i == 1375 || i == 1379))
                    capture = format("Saved/Validation/reel-{}.ppm", i);
                if (validate && (i == 1397 || i == 1424 || i == 1429 || i == 1440 || i == 1450 || i == 1452 ||
                                 i == 1456 || i == 1463))
                    capture = format("Saved/Validation/storm-input-{}.ppm", i);
                if (validate && (i == 1478 || i == 1490 || i == 1494 || i == 1500 || i == 1504 || i == 1511))
                    capture = format("Saved/Validation/bay-input-{}.ppm", i);
                if (validate && (i == 1530 || i == 1545 || i == 1551 || i == 1556 || i == 1565 || i == 1574))
                    capture = format("Saved/Validation/convoy-input-{}.ppm", i);
                if (validate && (i == 1582 || i == 1608 || i == 1612 || i == 1619 || i == 1622 || i == 1624 || i == 1630))
                    capture = format("Saved/Validation/angling-input-{}.ppm", i);
                if (validate && (i == 1636 || i == 1639 || i == 1641 || i == 1664 || i == 1673 || i == 1677 ||
                                 i == 1679 || i == 1685 || i == 1703))
                    capture = format("Saved/Validation/harbor-input-{}.ppm", i);
                if (validate && (i == 1713 || i == 1717 || i == 1723 || i == 1727 || i == 1729 || i == 1731 ||
                                 i == 1735 || i == 1739))
                    capture = format("Saved/Validation/sanctum-input-{}.ppm", i);
                if (validate && (i == 1750 || i == 1757 || i == 1760 || i == 1762 || i == 1766 ||
                                 i == 1771 || i == 1775 || i == 1787))
                    capture = format("Saved/Validation/belfry-input-{}.ppm", i);
                auto &studio = ui.scenery.studio;
                const auto sceneStart = Timing::Clock::now();
                profiler.elapsed(Timing::Tick, tickStart, sceneStart);
                // Resolve at most one missing card per frame. Keep previews out of the audio and save paths.
                if (studio.active && cut.opened && !cut.playing) {
                    for (int j = 0; j < int(cut.shots.size()); ++j) {
                        if (cut.images[j])
                            continue;
                        auto previous = move(studio);
                        studio = cut.shots[j].source;
                        Scene thumbnail{};
                        ui.scenery.render(g, meshes, thumbnail, 1600, 900, false);
                        r.render(thumbnail, meshes, {}, {}, j);
                        cut.images[j] = r.strips[j].srv.GpuHandle;
                        studio = move(previous);
                        break;
                    }
                }
                if (studio.active && studio.shutter && !prints)
                    capture = studio.outputName(test);
                if (view.fitting)
                    view.displayPlayer(float(r.w), float(r.h));
                else if (g.trek.active)
                    view.rangeView(float(r.w),float(r.h));
                else if (ui.scenery.active)
                    ui.scenery.render(g, meshes, view.scene, float(r.w), float(r.h), !test);
                else {
                    view.camera(float(r.w), float(r.h), ui.mode == Mode::Create);
                    view.submit(ui.mode == Mode::Create);
                    if (ui.mode != Mode::Create && !g.raid.active)
                        g.garden.submit(view.scene, meshes, g.hero.mirrors, g.lunarMotion,
                                        g.hero.gardenGuide);
                }
                if (!view.fitting && !g.trek.active && !ui.scenery.active && ui.mode != Mode::Create &&
                    !g.raid.active) {
                    ui.weather.submit(view.scene, meshes, true);
                    g.trailSnow.apply(view.scene);
                }
                if (!test)
                    g.sound.precipitation(view.scene.weather.y, view.scene.winter.x > 0, view.scene.cloud.y);
                if (!test) {
                    auto &d = ui.scenery.director;
                    auto &a = ui.scenery.pilot;
                    g.sound.airship(ui.scenery.active && (a.active || (d.preview && d.show.voyage)),
                                    (a.active ? a.frozen : d.hold) || GetForegroundWindow() != wnd,
                                    a.active ? fmodf(a.time, 36.f) : d.playhead);
                }
                if (filming || scenery || scenerySoak) {
                    auto eye = view.scene.pos();
                    check(
                        (studioFilm || reelJob)
                            ? studio.subject.active && studio.chapter == atlas::location(studio.subject) &&
                                  dist(eye, studio.subject.camera({}).p) < .001f &&
                                  studio.camera({}).lens >= 13
                        : atlasFilm && ui.scenery.route.browsing
                            ? (eye - V{0, 11, -32}).length() < .01f && view.scene.dawn.x == 3
                        : ui.scenery.skiff.active && ui.scenery.skiff.trail.active
                            ? ui.scenery.skiff.trail.safe(ui.scenery.director.current, ui.scenery.skiff.time)
                        : ui.scenery.skiff.active && ui.scenery.skiff.walk.active
                            ? ui.scenery.skiff.walk.safe(ui.scenery.director.current, ui.scenery.skiff.time)
                        : ui.scenery.skiff.active && ui.scenery.skiff.sea.active
                            ? dawn::safe(ui.scenery.director.current)
                        : ui.scenery.skiff.active && ui.scenery.skiff.chart.active
                            ? orrery::safe(ui.scenery.director.current)
                        : ui.scenery.skiff.active && ui.scenery.skiff.cavern
                            ? vault::cameraClear(ui.scenery.director.current)
                            : eye.y > max(0.f, field(eye.x, eye.z)) + .28f && !g.world.blocked(eye, .18f),
                        format("Landscape crossing at frame {}", i));
                    for (auto &[name, b] : meshes.batches)
                        if (name != "wishlight" && !name.starts_with("fx"))
                            check(b.items.size() == b.scenery, format("Unexpected object {}", name));
                }
                const auto uiStart = Timing::Clock::now();
                profiler.elapsed(Timing::Scene, sceneStart, uiStart);
                ui.draw();
                if (capture.empty() || benchmark || test)
                    profiler.draw();
                ImGui::Render();
                profiler.elapsed(Timing::Ui, uiStart);
                if (i > 57)
                    cpu += chrono::duration<double>(chrono::steady_clock::now() - now).count();
                if (riverFilm)
                    ui.scenery.riverTape.capture(ui.scenery.skiff, ui.scenery.director.current, true);
                if (helmFilm)
                    ui.scenery.tape.capture(ui.scenery.pilot, ui.scenery.director.current, true);
                r.render(view.scene, meshes, capture, studio.bounds(r.w, r.h));
                if (profiler.finished(i)) {
                    check(capture.empty() || r.photoSaved, "Benchmark screenshot");
                    break;
                }
                if (filming) {
                    const auto &subject = studio.active ? studio.subject : ui.scenery.skiff;
                    movie.write(i, r.filmFrame, ui.scenery.director.current, g.sound,
                                helmFilm || flightJob || ui.scenery.director.show.voyage,
                                subject.active && subject.cavern, subject.active && subject.sea.active,
                                subject.active && subject.walk.active,
                                (subject.active && subject.trail.active) ||
                                    (atlasFilm && ui.scenery.route.browsing));
                    if (i % 30 == 0)
                        report << i << " / " << captureFrames << endl;
                }
                if (capture.ends_with(".png")) {
                    if (test)
                        check(r.photoSaved, "PNG capture failed");
                    if (studio.active) {
                        studio.shutter = false;
                        studio.success = r.photoSaved;
                        studio.notice = 2.2f;
                        if (!test)
                            g.sound.play(r.photoSaved ? "ratchet" : "menu", .42f, 1.25f);
                        if (prints) {
                            auto b = studio.bounds(r.w, r.h);
                            report << capture << "   " << b.w << " x " << b.h << endl;
                            if (i == atlas::count * 2 - 1) {
                                report << "PASS · Twelve studio prints" << endl;
                                break;
                            }
                        }
                    } else if (view.dressing) {
                        ui.portraitSaved = r.photoSaved;
                        ui.portraitNoticeUntil = view.studioTime + 2.4f;
                    } else if (!test)
                        g.say(r.photoSaved ? "사진을 Saved 폴더에 저장했습니다" : "사진 저장 실패");
                }
                if (modelCheck) {
                    check(meshes.posed.active == (i != 24 && i != 25 && !(i >= 84 && i < 94)),
                          "Unexpected player submission");
                    if (i >= 84 && i < 94)
                        check(any_of(meshes.cast.begin(), meshes.cast.end(),
                                     [&](auto &s) { return s.speaking && s.id == g.speakerLook().model; }),
                              "Missing dialogue rig");
                    if (i == 94 || i == 95 || i == 96 || i == 97 || i == 104)
                        for (int k = 0; k < 3; k++)
                            check(any_of(meshes.cast.begin(), meshes.cast.end(),
                                         [&](auto &s) { return s.id == k && s.mounted == (i == 97); }),
                                  "Missing companion rig");
                    if (i >= 98 && i <= 103) {
                        for (int j = 0; j < 4; j++) {
                            int id = 3 + ((i - 98) * 4 + j) % 22;
                            check(any_of(meshes.cast.begin(), meshes.cast.end(),
                                         [&](auto &s) { return s.id == id; }),
                                  "NPC roster coverage");
                        }
                    }
                    if (i == 106) {
                        check(any_of(meshes.cast.begin(), meshes.cast.end(),
                                     [](auto &s) { return s.id < 3 && s.attack > 0; }),
                              "No active party attack");
                        report << "PASS · All 22 resident rigs and live combat near the seal" << endl;
                        report << "PASS · Ten talking portraits and the three recruits on foot, running, "
                                  "fighting and mounted"
                               << endl;
                        report << "PASS · Fifty-six castle, bridge, quay, watch, seal and terrain views"
                               << endl;
                        report << "PASS · Ctrl+Y switches both ways in practice" << endl;
                        report << "PASS · 28 views from character inspection through boss combat" << endl;
                        break;
                    }
                }
                if(rangeCheck && i+1==rangeScreens){
                    report<<"PASS · "<<rangeScreens<<" continental views, "<<meshes.land.size()<<" active terrain vertices"<<endl;
                    break;
                }
                if ((belfryCheck || sanctumCheck) && i + 1 == int(sanctumFrames.size())) {
                    report << "PASS · " << sanctumFrames.size()
                           << (belfryCheck ? " belfry views" : " sanctum views") << endl;
                    break;
                }
                if (harborCheck && i + 1 == int(harborFrames.size())) {
                    report << "PASS · " << harborFrames.size() << " harbor views" << endl;
                    break;
                }
                if (anglingCheck && i + 1 == int(fishingFrames.size())) {
                    report << "PASS · " << fishingFrames.size() << " fishing views" << endl;
                    break;
                }
                if (convoyCheck && i + 1 == int(escortFrames.size())) {
                    report << "PASS · " << escortFrames.size() << " convoy views" << endl;
                    break;
                }
                if (bayCheck && i + 1 == int(bayFrames.size())) {
                    report << "PASS · " << bayFrames.size() << " bay views" << endl;
                    break;
                }
                if (raidCheck && i + 1 == int(raidFrames.size())) {
                    report << "PASS · " << raidFrames.size() << " storm battle views" << endl;
                    break;
                }
                if (validate && i == 57)
                    start = chrono::steady_clock::now();
                if (reel && i == captureFrames - 1) {
                    if (compassFilm)
                        check(ui.scenery.route.browsing && ui.scenery.route.chapter == 5, "Compass itinerary");
                    else if (atlasFilm)
                        check(ui.scenery.route.finished(), "Missing atlas chapter");
                    if (riverFilm) {
                        check(ui.scenery.skiff.done(), "Boat course unfinished");
                        if (chartFilm)
                            check(ui.scenery.skiff.chart.complete(), "Unfinished orrery");
                        check(ui.scenery.riverTape.save(base + ".river.json", true), "Archive boat");
                    }
                    if (helmFilm)
                        check(ui.scenery.tape.save(base + ".flight.json", true), "Archive helm flight");
                    if (helmFilm)
                        check(ui.scenery.pilot.done() && ui.scenery.pilot.stage == aerie::Pilot::Complete,
                              "Flight did not finish");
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
                    }
                    auto &pilot = ui.scenery.pilot;
                    if (i == 597 || i == 639)
                        check(ui.scenery.active && pilot.active && !editor.preview && pilot.stage == pilot.Moored,
                              "Direct helm access");
                    if (i == 620)
                        check(pilot.velocity > 4 && pilot.ship.yaw > .12f && pilot.view == 1 &&
                                  pilot.ship.p.y > 29,
                              "Helm inputs");
                    if (i == 627)
                        check(pilot.frozen && !ui.scenery.weather.winter &&
                                  ui.scenery.weather.kind == Weather::Mist,
                              "Helm pause, winter and weather");
                    if (i == 632)
                        check(pilot.stage == pilot.Complete && !pilot.done(), "Early return");
                    if (i == 675)
                        check(pilot.stage == pilot.Complete && pilot.done(), "Completed flight");
                    if (i == 634 || i == 676) {
                        check(!ui.scenery.active && g.clock == clockBefore && json(g.hero) == sceneryBefore &&
                                  ui.weather.winter && editor.seq.count() == 2,
                              "Helm isolation");
                        report << "PASS · "
                               << (i == 634 ? "9, space, W D E, V, P, F5 F7, R, F4"
                                            : "F4, 9, full guided flight, six rings, landing and return")
                               << endl;
                    }
                    auto &boat = ui.scenery.skiff;
                    if (i == 681)
                        check(boat.active && ui.scenery.active && boat.z == water::start, "Boat entry");
                    if (i == 694)
                        check(boat.x > 0 && boat.speed > 0 && boat.view == 1, "Boat steering");
                    if (i == 701)
                        check(boat.frozen && ui.scenery.weather.winter && ui.scenery.weather.kind == Weather::Mist,
                              "Boat weather");
                    if (i == 707)
                        check(boat.light == 1 && boat.z == water::start && boat.view == 0, "Boat reset");
                    if (i == 743)
                        check(boat.done() && boat.z > 52, "Boat finish");
                    if (i == 744) {
                        check(!ui.scenery.active && g.clock == clockBefore && json(g.hero) == sceneryBefore &&
                                  ui.weather.winter && editor.seq.count() == 2,
                              "Boat isolation");
                        report << "PASS · F4, 0, W D, V, P, F5 F7, R, F10, six lamps, exit and restore" << endl;
                    }
                    if (i == 781) {
                        check(ui.scenery.active && boat.active && ui.scenery.weather.winter && boat.guide &&
                                  boat.speed > 1 && ui.scenery.hidden,
                              "Direct winter boarding");
                    }
                    if (i == 784) {
                        check(!ui.scenery.active && json(g.hero) == sceneryBefore && g.clock == clockBefore &&
                                  dist(g.hero.p, positionBefore) < .001f,
                              "River bank exit");
                        report << "PASS · Board on bridge, G, F8, Esc, return to original position" << endl;
                    }
                    if (i == 789)
                        check(boat.active && boat.cavern && boat.caught == 0, "Enter grotto");
                    if (i == 791)
                        check(boat.caught == 0 && abs(boat.z - 70.8f) < .01f, "Closed first door");
                    if (i == 798)
                        check(boat.frozen && boat.view == 1 && boat.caught == 1, "Open and pause");
                    if (i == 802)
                        check(boat.cavern && !boat.done() && boat.z == vault::entry, "Grotto restart");
                    if (i == 839)
                        check(boat.done() && boat.cavern, "Guided arrival");
                    if (i == 841)
                        check(boat.active && !boat.cavern, "Return to river");
                    if (i == 843)
                        check(boat.active && boat.cavern, "Enter from river");
                    if (i == 844) {
                        check(!ui.scenery.active && json(g.hero) == sceneryBefore && g.clock == clockBefore &&
                                  ui.weather.winter && editor.seq.count() == 2,
                              "Grotto isolation");
                        report
                            << "PASS · F4, B, Space, P, V, R, finish, 0, B, Esc, restore game and camera sequence"
                            << endl;
                    }
                    auto &c = boat.chart;
                    if (i == 849)
                        check(boat.active && boat.cavern && boat.done() && c.active && c.locks == 0,
                              "Enter orrery");
                    if (i == 851)
                        check(c.miss > 0 && !c.locks, "Wrong position");
                    if (i == 855)
                        check(c.focus == 1 && c.marks[1] == 11, "Choose ring two and turn right");
                    if (i == 857)
                        check(boat.frozen, "Freeze chart");
                    if (i == 861)
                        check(c.active && c.focus == 0 && c.marks[1] == 10 && !boat.frozen, "Reset chart");
                    if (i == 864)
                        check(c.marks[0] == 0 && boat.guide, "G auto align");
                    if (i == 901)
                        check(c.complete() && c.win > 20, "Bloom");
                    if (i == 903)
                        check(!c.active && c.complete() && boat.cavern && boat.done(), "Return to boat");
                    if (i == 907)
                        check(c.active && c.complete() && boat.view == 1, "Revisit and change view");
                    if (i == 908) {
                        check(!ui.scenery.active && json(g.hero) == sceneryBefore && g.clock == clockBefore &&
                                  ui.weather.winter && editor.seq.count() == 2,
                              "Orrery isolation");
                        report << "PASS · F4, J, wrong seal, 2, D, P, R, G, flower, boat return, revisit and Esc"
                               << endl;
                    }
                    if (i == 913)
                        check(boat.active && boat.sea.active && !boat.cavern && !boat.done(),
                              "Start open sea");
                    if (i == 918)
                        check(boat.view == 1 && boat.speed > 0 && boat.yaw > -.7854f, "Dawn helm input");
                    if (i == 920)
                        check(boat.frozen, "Dawn pause key");
                    if (i == 924)
                        check(!boat.frozen && boat.view == 0 && boat.speed == 0, "Dawn reset");
                    if (i == 926)
                        check(boat.guide && boat.speed > 0, "Dawn assist");
                    if (i == 961)
                        check(boat.done() && dawn::vista(boat), "Dawn palace reveal");
                    if (i == 963 || i == 967)
                        check(boat.cavern && boat.chart.active && !boat.sea.active, "Visit chart");
                    if (i == 969)
                        check(!boat.cavern && !boat.sea.active && boat.active, "Visit river");
                    if (i == 971)
                        check(boat.cavern && !boat.sea.active && !boat.chart.active, "Visit caves");
                    if (i == 973 || i == 983)
                        check(boat.sea.active && !boat.chart.active && !boat.cavern, "Departure");
                    if (i == 981 || i == 985)
                        check(boat.chart.active && boat.chart.complete() && boat.chart.win > 8,
                              "Restore flower");
                    if (i == 974 || i == 986)
                        check(!ui.scenery.active && json(g.hero) == sceneryBefore && g.clock == clockBefore &&
                                  ui.weather.winter && editor.seq.count() == 2,
                              "Dawn isolation");
                    if (i == 986) {
                        report << "PASS · F4, L, W D, V, P, R, G, palace, J, 0, B, completed chart "
                                  "round-trip and Esc"
                               << endl;
                    }
                    if (i == 991 || i == 1054)
                        check(boat.walk.active && !boat.sea.active && !boat.frozen, "Palace shortcut");
                    if (i == 996)
                        check(boat.frozen && boat.walk.pos.z > palace::startZ && boat.walk.yaw > 0,
                              "Palace input");
                    if (i == 1000)
                        check(boat.walk.active && boat.walk.pos.z == palace::startZ && boat.walk.yaw == 0,
                              "Restart visit");
                    if (i == 1002)
                        check(boat.guide && boat.walk.pos.z > palace::startZ, "Guided visit");
                    if (i == 1039)
                        check(boat.walk.active && boat.walk.done(), "Sun window");
                    if (i == 1041)
                        check(boat.sea.active && !boat.done(), "Sail after shortcut");
                    if (i == 1044 || i == 1046)
                        check(boat.walk.active && ui.scenery.mooring && ui.scenery.mooring->done(),
                              "Land from sea");
                    if (i == 1048)
                        check(!boat.walk.active && boat.sea.active && boat.done() && boat.time > 34,
                              "Return from palace");
                    if (i == 1049 || i == 1055)
                        check(!ui.scenery.active && json(g.hero) == sceneryBefore && g.clock == clockBefore &&
                                  ui.weather.winter && editor.seq.count() == 2,
                              "Palace isolation");
                    if (i == 1055) {
                        report << "PASS · F4 I, W, look, P, R, G, L, F from sea, restore all three lights "
                                  "and escape"
                               << endl;
                    }
                    if (i == 1060 || i == 1070 || i == 1114 || i == 1116)
                        check(boat.trail.active && !boat.walk.active && boat.trail.launch < 0, "Garden arrival");
                    if (i == 1066)
                        check(boat.frozen && boat.trail.lane < 0, "Sky input");
                    if (i == 1072)
                        check(boat.guide && boat.trail.launch >= 0, "Sky guide");
                    if (i == 1073)
                        check(boat.autoVisit && boat.guide, "Automatic sky garden");
                    if (i == 1109)
                        check(boat.trail.active && boat.done(), "Cloud bloom");
                    if (i == 1111)
                        check(boat.walk.active && !boat.done(), "Fresh palace");
                    if (i == 1118)
                        check(boat.walk.active && boat.done() && boat.walk.unfold(boat.time) == 1,
                              "Garden to balcony");
                    if (i == 1122)
                        check(boat.trail.active && ui.scenery.mooring && ui.scenery.mooring->done(),
                              "Garden from the sea");
                    if (i == 1124)
                        check(boat.sea.active && boat.done(), "Garden to sea");
                    if (i == 1125) {
                        check(!ui.scenery.active && json(g.hero) == sceneryBefore && g.clock == clockBefore &&
                                  ui.weather.winter && editor.seq.count() == 2,
                              "Sky garden isolation");
                        report << "PASS · F4 O, F, A, pause, reset, G, Enter, palace portal, I and L restores, "
                                  "escape"
                               << endl;
                    }
                    auto &route = ui.scenery.route;
                    if (i == 1130)
                        check(route.browsing && route.active && route.focus == 0, "Atlas shortcut");
                    if (i == 1132)
                        check(route.focus == 5, "Atlas number");
                    if (i == 1134)
                        check(route.focus == 1, "Atlas mouse");
                    if (i == 1143)
                        check(boat.frozen && boat.cavern && boat.time > 0, "Atlas pause input");
                    if (i == 1147)
                        check(route.hasReturn() && route.chapter == 1, "Atlas bookmark");
                    if (i == 1150)
                        check(!route.browsing && boat.cavern && boat.time > 0, "Atlas keyboard resume");
                    if (i == 1152)
                        check(!boat.frozen && boat.time < .03f, "Atlas reset");
                    if (i == 1154)
                        check(route.guided, "Atlas switch");
                    if (i == 1167)
                        check(route.finished(), "Atlas completed in UI");
                    if (i == 1172)
                        check(ui.scenery.hidden, "Atlas clean view");
                    if (i == 1176)
                        check(route.finale >= 0 && route.finale < .07f, "Atlas finale replay");
                    if (i == 1184)
                        check(route.active && route.browsing && route.journal.stamps == atlas::full,
                              "Reload atlas journal");
                    // Compare on the exit frame. Normal play resumes on the next frame.
                    if (i == 1179 || i == 1187) {
                        check(!ui.scenery.active && !route.active, "Atlas exit");
                        check(json(g.hero) == sceneryBefore && g.clock == clockBefore,
                              "Atlas hero and clock isolation");
                        check(ui.weather.winter && editor.seq.count() == 2, "Atlas editor isolation");
                    }
                    if (i == 1180 || i == 1188)
                        check(g.clock > clockBefore, "Gameplay clock resumes after atlas");
                    if (i == 1188) {
                        report << "PASS · F4 M, number, click, manual, pause, map resume, restart, Enter "
                                  "through six places, finale, reload and exit"
                               << endl;
                    }
                    if (i == 1199)
                        check(route.guided && boat.trail.count() == 2, "Mid-flight checkpoint");
                    if (i == 1200)
                        check(!route.active && route.saved(5) && route.saved(5)->time == boat.time,
                              "Exit checkpoint");
                    if (i == 1205)
                        check(route.browsing && route.focus == 5 && route.saved(5) &&
                                  route.saved(5)->trail.count() == 2,
                              "Reload point on map");
                    if (i == 1209)
                        check(!route.guided && route.restored > 0 && boat.trail.count() == 2 &&
                                  boat.time > 9 && boat.time < 9.5f,
                              "Resume flight from disk");
                    if (i == 1211 || i == 1213)
                        check(route.compass == (i == 1213), "Compass visibility");
                    if (i == 1215)
                        check(boat.frozen && route.saved(5) && boat.time == route.saved(5)->time,
                              "Paused resume");
                    if (i == 1217)
                        check(route.browsing && route.hasReturn(), "Map resumed");
                    if (i == 1220) {
                        check(!route.active && !ui.scenery.active, "Exit after resume");
                        report << "PASS · F4 checkpoint during flight, reload, F, Tab on/off, P, M and exit"
                               << endl;
                    }
                    if (i == 1229) {
                        studioBefore = atlas::snapshot(boat);
                        studioClock = route.play;
                        studioStamps = route.journal.stamps;
                    }
                    if (i >= 1230 && i <= 1262) {
                        check(atlas::snapshot(boat) == studioBefore && route.play == studioClock &&
                                  route.journal.stamps == studioStamps && boat.active,
                              "Live route changed while composing");
                    }
                    if (i == 1231)
                        check(studio.active && studio.live && studio.subject.time == boat.time,
                              "F9 live view");
                    if (i == 1241)
                        check(studio.grid && studio.grade == 1 && studio.crop == 1 && studio.zoom > 1 &&
                                  studio.ev > 0 && studio.depth == 2 && studio.fx < .49f,
                              "Studio camera inputs");
                    if (i == 1242 || i == 1275)
                        check(studio.success && r.photoSaved && !studio.shutter, "Studio shutter");
                    if (i == 1249)
                        check(!studio.live && studio.chapter == 3 && studio.playing &&
                                  studio.frame > studio.hero[3],
                              "Gallery playback");
                    if (i == 1255)
                        check(!studio.playing && studio.frame == 811, "Gallery pointer seek and frame step");
                    if (i == 1257)
                        check(studio.hidden, "Studio preview");
                    if (i == 1261)
                        check(studio.live && atlas::snapshot(studio.subject) == studioBefore,
                              "Home live snapshot");
                    if (i == 1263)
                        check(!studio.active && route.play > studioClock, "Studio exit and clock");
                    if (i == 1268)
                        check(studio.active && !studio.live && route.browsing && studio.chapter == 5,
                              "Map studio");
                    if (i == 1275)
                        check(studio.crop == 2 && studio.chapter == 2, "Square framing");
                    if (i == 1279)
                        check(studio.crop == 0 && studio.zoom == 1 && studio.ev == 0, "Studio reset");
                    if (i == 1281)
                        check(!studio.active && route.browsing, "Return to map");
                    if (i == 1284) {
                        check(!ui.scenery.active && !studio.active, "Studio exit to original game");
                        report << "PASS · Live flight freeze, point focus, lens, grid, palette, scrub, frame "
                                  "step, F12 and Home"
                               << endl;
                        report << "PASS · Atlas studio from the map, square PNG, lens reset, F9 and Esc"
                               << endl;
                    }
                    if (i == 1295)
                        check(cut.opened && cut.shots.size() == 1 && cut.images[0], "Reel first take");
                    if (i == 1297)
                        check(cut.opened && cut.shots.empty(), "Reel clear");
                    if (i == 1304)
                        check(cut.choosing && cut.cursor == 2 && cut.output == 1 && studio.crop == 0,
                              "Output preview");
                    if (i == 1308)
                        check(cut.output == 2 && !cut.choosing && cut.length() == 1080 &&
                                  all_of(cut.images.begin(), cut.images.end(), [](auto t) { return t != 0; }),
                              "Reel eight thumbnails");
                    if (i == 1310 && editor.testExport) {
                        check(editor.worker != nullptr, "Reel background job");
                        report << "Reel job " << editor.job << endl;
                    }
                    if (i == 1321)
                        check(cut.selected == 1 && cut.length() == 1110 && cut.shots[1].motion == 0 &&
                                  !cut.shots[1].dissolve && studio.chapter == 2,
                              "Reel duration, zoom, cut, move");
                    if (i == 1323)
                        check(cut.shots.size() == 7, "Reel remove");
                    if (i == 1325)
                        check(cut.length() == 1110 && studio.chapter == 2, "Reel undo");
                    if (i == 1346)
                        report << "Reel sample " << cut.head << endl;
                    if (i == 1346)
                        check(cut.playing && cut.head > 0 && studio.hidden && studio.chapter == 0,
                              "Reel clean playback");
                    if (i == 1351)
                        check(!cut.playing && cut.head == 555, "Reel pointer");
                    if (i == 1357)
                        check(cut.playing && cut.head > 555, "Reel playback from pointer");
                    if (i == 1363)
                        check(!cut.opened && studio.chapter == 2 && !studio.hidden, "Reel recall");
                    if (i == 1375) {
                        atlas::Reel read;
                        read.load(cut.file);
                        check(cut.selected == 7 && read.shots.size() == 8 && read.length() == 1110 &&
                                  read.shots[1].source.chapter == 4 && read.shots[1].seconds == 6,
                              "Reel replace and persistence");
                    }
                    if (i == 1379) {
                        atlas::Reel read;
                        read.load(cut.file);
                        check(!cut.choosing && cut.output == 4 && read.output == 4 && studio.crop == 4 &&
                                  cut.shots[7].source.crop == 1,
                              "Portrait selection without source changes");
                    }
                    if (i == 1385)
                        check(cut.opened && !cut.choosing && cut.output == 4 && studio.crop == 4,
                              "Cancel output preview");
                    if (i == 1387)
                        check(!cut.opened && studio.active && studio.chapter == 4, "Reel return to photo");
                    if (i == 1389) {
                        report << "PASS · Resolution list keyboard and pointer, aspect preview, cancellation "
                                  "and saved portrait mode"
                               << endl;
                        check(!ui.scenery.active && !studio.active && !cut.opened, "Reel exit");
                        report << "PASS · Star Reel thumbnails, eight takes, length, zoom, fade, reorder, "
                                  "remove and undo"
                               << endl;
                        report << "PASS · Clean playback, seek, playback from pointer, recall, replacement "
                                  "and disk reload"
                               << endl;
                    }
                    auto &fight = ui.scenery.raid;
                    if (i == 1394) {
                        studioClock = route.clock;
                        studioStamps = route.journal.stamps;
                        studioBefore = json(g.hero);
                    }
                    if (i == 1397)
                        check(fight.active && fight.state == storm::Raid::Ready && route.browsing,
                              "Storm entry");
                    if (i == 1424)
                        check(fight.boat.x > 4 && fight.cooldown && fight.hp < fight.capacity() &&
                                  fight.charge > 0,
                              "Storm real controls");
                    if (i == 1429)
                        check(fight.state == storm::Raid::Paused && fight.ticks == 54, "Storm pause key");
                    if (i == 1437)
                        check(fight.state == storm::Raid::Battle && fight.ticks == 2 && !fight.cooldown &&
                                  fight.hp == fight.capacity(),
                              "Storm restart key");
                    if (i == 1439)
                        check(!fight.active && route.browsing && route.clock == studioClock &&
                                  route.journal.stamps == studioStamps && json(g.hero) == studioBefore,
                              "Storm atlas return");
                    if (i == 1443) {
                        check(!ui.scenery.active && !fight.active, "Storm exit");
                        report << "PASS · Storm map entry, mouse fire, movement, dodge, pause, retry and map "
                                  "return"
                               << endl;
                        // The journey clock stops while an atlas or sea encounter is open.
                        g.rest = max(g.rest, .15f);
                        ui.openStorm();
                        check(!fight.active && !ui.scenery.active, "Storm cannot interrupt combat");
                        for (int step = 0; step < 270 && g.rest > 0; ++step)
                            g.tick(1.f / 60, {});
                        check(g.rest == 0, "Storm outdoor recovery");
                        report << "PASS · Outdoor launch locked until combat recovery ends" << endl;
                    }
                    if (i == 1445)
                        check(fight.active && fight.canSail(), "Storm direct entry");
                    if (i == 1448) {
                        check(!fight.active && boat.active && boat.sea.active && !boat.sea.count(),
                              "Storm L to sea");
                        for (int k = 0; k < 600 && !boat.done(); ++k)
                            dawn::advance(boat, .1f, 0, 0, true, true, false);
                        check(boat.done() && boat.sea.count() == 3, "Storm guided lighthouse tour");
                    }
                    if (i == 1450)
                        studioBefore = atlas::snapshot(boat);
                    if (i == 1452)
                        check(fight.active && fight.beacons == 3 && fight.guard && !fight.canSail(),
                              "Storm lit launch");
                    if (i == 1456)
                        check(fight.state == storm::Raid::Battle && fight.charge == 5 && fight.guard,
                              "Storm lit battle");
                    if (i == 1457)
                        check(!fight.active && ui.scenery.active && atlas::snapshot(boat) == studioBefore,
                              "Storm return to exact mooring");
                    if (i == 1463)
                        check(fight.active && fight.canSail() && !fight.beacons && !fight.guard,
                              "Storm standalone after voyage");
                    if (i == 1465) {
                        check(!ui.scenery.active && !fight.active, "Storm standalone exit");
                        report << "PASS · L from storm, sailing, three lights, blessed battle, same mooring, "
                                  "standalone reset"
                               << endl;
                    }
                    if (i == 1468)
                        check(ui.mode == Mode::Bag && fight.active, "Storm inventory shortcut");
                    if (i == 1470)
                        check(ui.mode == Mode::Bag && !fight.active, "Storm inventory return");
                    if (i == 1473) {
                        check(ui.mode == Mode::Game && !ui.scenery.active, "Storm field return");
                        report << "PASS · Inventory shortcut and return to field" << endl;
                    }
                    auto &expedition = ui.scenery.salvage;
                    if (i == 1476)
                        studioBefore = json(g.hero);
                    if (i == 1478)
                        check(fight.active && expedition.active && expedition.state == bay::Voyage::Briefing,
                              "T to salvage");
                    if (i == 1490)
                        check(expedition.ward && expedition.ping && expedition.boat.z > .45f,
                              "Bay movement, ward and sonar keys");
                    if (i == 1494)
                        check(expedition.state == bay::Voyage::Paused, "Bay pause key");
                    if (i == 1498) {
                        check(expedition.state == bay::Voyage::Sailing && !expedition.ping &&
                                  !expedition.wait && expedition.ticks == 2,
                              "Bay retry key");
                        for (int n = 0; n < 600 && !salvagePilot(expedition).hook; ++n)
                            expedition.tick(1.f / 60, salvagePilot(expedition), [](auto...) {});
                        check(expedition.boxes[0].seen && expedition.tow < 0, "Bay approach");
                    }
                    if (i == 1500) {
                        check(expedition.tow == 0, "Bay F");
                        for (int n = 0; n < 1600 && !expedition.mask; ++n) {
                            auto input = salvagePilot(expedition);
                            auto prev = expedition.mask;
                            expedition.tick(1.f / 60, input, [](auto...) {});
                            expedition.bank(g.stormRecord, prev);
                        }
                        check(expedition.mask == 1 && g.stormRecord.gear == 1, "Bay partial equipment");
                    }
                    if (i == 1504)
                        check(fight.active && !expedition.active && fight.gear == 1,
                              "Bay return to equipped ship");
                    if (i == 1506)
                        check(!fight.gear && !g.stormRecord.gear, "Unequip");
                    if (i == 1511)
                        check(fight.gear == 1 && fight.state == storm::Raid::Battle, "Reequip and start");
                    if (i == 1514) {
                        check(!ui.scenery.active && !fight.active && !expedition.active &&
                                  studioBefore == json(g.hero),
                              "Bay field isolation");
                        report << "PASS · T, movement, scan, shield, pause, retry, F, delivery, equip, "
                                  "battle and return"
                               << endl;
                    }
                    if (i == 1520)
                        check(expedition.active && expedition.layout == 14, "Previous salvage course");
                    if (i == 1522)
                        check(expedition.layout == 0 && g.stormRecord.gear == 1, "Next salvage course");
                    if (i == 1526) {
                        check(!expedition.active && !fight.active && !ui.scenery.active, "Nested exit");
                        report << "PASS · 15-course wrap, equipment preserved and return to field" << endl;
                    }
                    using Escort = convoy::Run;
                    auto &escort = ui.scenery.escort;
                    if (i == 1530)
                        check(escort.active && fight.active && escort.state == Escort::Ready &&
                                  escort.gear == 1,
                              "C from storm to convoy");
                    if (i == 1545)
                        check(escort.state == Escort::Sailing && escort.ward && escort.boat.z > -1.2f,
                              "Convoy steering and shield keys");
                    if (i == 1551)
                        check(escort.state == Escort::Paused, "Convoy pause");
                    if (i == 1554 || i == 1558) {
                        check(escort.state == Escort::Sailing && escort.stage == int(i == 1558) &&
                                  !escort.ward && escort.power == escort.stage,
                              "Convoy retry and first upgrade");
                        for (int n = 0; n < 1500 && escort.state == Escort::Sailing; ++n)
                            escort.tick(1.f / 60, escortPilot(escort), [](auto...) {});
                        check(escort.state == Escort::Refit, "Convoy upgrade prompt");
                    }
                    if (i == 1561) {
                        check(escort.stage == 2 && escort.field == 1, "Convoy second upgrade");
                        // Leave the final shot to the live mouse input and victory handler.
                        escort.boat.z = 5;
                        escort.foes.at(0).hp = 1;
                    }
                    if (i == 1565)
                        check(escort.state == Escort::Won && g.stormRecord.convoys[0].wins == 1,
                              "Convoy click and one award");
                    if (i == 1566)
                        escort.tick(1.1f, {}, [](auto...) {});
                    if (i == 1567)
                        check(escort.state == Escort::Ready && escort.hard, "Convoy abyss unlocked");
                    if (i == 1574)
                        check(!escort.active && fight.active && expedition.active && expedition.hull == 5,
                              "Convoy victory to bay reward");
                    if (i == 1578) {
                        check(!expedition.active && !fight.active && !ui.scenery.active &&
                                  studioBefore == json(g.hero),
                              "Convoy return to field");
                        report << "PASS · C, shield, steering, pause, retry, two refits, fire, victory, Tab, "
                                  "F1, upgraded salvage and return"
                               << endl;
                    }
                    using Fish = angling::Session;
                    auto &fishing = ui.scenery.fishing;
                    if (i == 1582)
                        check(fishing.active && fight.active && fishing.phase == Fish::Aim, "N to lake");
                    if (i == 1584)
                        check(fishing.id() == 2, "Choose locked shoal");
                    if (i == 1608)
                        check(fishing.id() == 0 && fishing.phase == Fish::Charging, "F cast power");
                    if (i == 1612)
                        check(fishing.paused && fishing.phase == Fish::Flight, "Pause during cast");
                    if (i == 1615) {
                        check(!fishing.paused, "Resume rod");
                        for (int n = 0; n < 200 && fishing.phase != Fish::Bite; ++n)
                            fishing.tick(1.f / 60, {}, [](auto...) {});
                        check(fishing.phase == Fish::Bite, "Land and wait for bite");
                    }
                    if (i == 1619) {
                        check(fishing.phase == Fish::Fight, "Mouse hook");
                        bool wind = true;
                        for (int n = 0; n < 1800 && fishing.phase == Fish::Fight; ++n)
                            fishing.tick(1.f / 60, fishingPilot(fishing, wind), [](auto...) {});
                    }
                    if (i == 1622)
                        check(g.stormRecord.fishing.fish[0].count == 1 && fishing.phase == Fish::Landed,
                              "Fishing commit");
                    if (i == 1624)
                        check(fishing.journal, "Journal opened");
                    if (i == 1628)
                        check(!fishing.journal && fishing.id() == 1, "Travel to journal catch");
                    if (i == 1630)
                        check(fishing.spot == 1 && fishing.id() == 3, "Fishing grounds key");
                    if (i == 1634) {
                        check(!fishing.active && !ui.scenery.active && !fight.active &&
                                  studioBefore == json(g.hero),
                              "Angling return and journey isolation");
                        report << "PASS · N, lane, F cast, pause, mouse hook, one award, journal, fishing "
                                  "grounds, return"
                               << endl;
                    }
                    using H = harbor::Voyage;
                    auto &port = ui.scenery.port;
                    if (i == 1639)
                        check(port.active && port.port() == 4 && fight.active, "H to harbor");
                    if (i == 1641)
                        check(port.chart, "Sailing chart by pointer");
                    if (i == 1643)
                        check(!port.chart && port.target == 0, "Click chart destination");
                    if (i == 1665)
                        check(port.mode == H::Course && port.run == 4 && port.ticks && port.ward &&
                                  port.boat.speed > 0,
                              "Regatta launch, helm and block");
                    if (i == 1672 || i == 1688 || i == 1694 || i == 1700) {
                        int dest = i == 1672 ? 0 : i == 1688 ? 1 : i == 1694 ? 2 : 3;
                        check(port.mode == H::Explore && !port.chart && port.target == dest, "Select island");
                        for (int n = 0; n < 1800 && port.port() != dest; ++n)
                            port.tick(1.f / 60, harborPilot(port), [](auto...) {});
                        check(port.port() == dest, "Reach selected island");
                    }
                    if (i == 1675)
                        check(fishing.active, "Harbor fishing dock");
                    if (i == 1677)
                        check(!fishing.active && port.port() == 0 && port.ready(0), "Leave lake");
                    if (i == 1679)
                        check(port.mode == H::Course && g.stormRecord.port.cargo == 0, "Load lantern");
                    if (i == 1681)
                        check(!port.active && fight.active, "Leave cargo");
                    if (i == 1683) {
                        check(port.active && port.mode == H::Course && port.port() == 0, "Reload cargo");
                        for (int n = 0; n < 1800 && port.mode == H::Course; ++n)
                            port.tick(1.f / 60, harborPilot(port), [](auto...) {});
                    }
                    if (i == 1685)
                        check(port.mode == H::Result && port.raised && g.stormRecord.port.lights() == 1 &&
                                  g.stormRecord.port.cargo == -1, "Light delivery");
                    if (i == 1691)
                        check(ui.scenery.salvage.active, "Salvage island");
                    if (i == 1697)
                        check(ui.scenery.escort.active, "Escort island");
                    if (i == 1703)
                        check(port.inRaid && fight.active, "Raid island");
                    if (i == 1705)
                        check(!port.inRaid && port.active && port.port() == 3, "Leave raid island");
                    if (i == 1709) {
                        check(!port.active && !ui.scenery.active && !fight.active && studioBefore == json(g.hero),
                              "Harbor return and journey isolation");
                        report << "PASS · H, chart clicks, regatta, shield, cancel, four islands, cargo resume, "
                                  "lighthouse and journey return" << endl;
                        g.rest = 0;
                    }
                    if (i == 1713)
                        check(g.raid.active && g.raid.lobby && g.raid.field, "F11 from field");
                    if (i == 1717)
                        check(g.hero.job == 1 && g.trial.active && !g.raid.lobby, "Sanctum job and launch");
                    if (i == 1723)
                        check(ui.mode == Mode::Help && g.cd[2] > 0 && g.target == 2, "Sanctum tab, skill and help");
                    if (i == 1726) {
                        for (int n = 0; n < 2600 && g.raid.pattern != eclipse::Run::Chant; ++n)
                            g.tick(1.f / 60, sanctumPilot(g));
                        check(g.raid.pattern == eclipse::Run::Chant, "Reach interrupt");
                    }
                    if (i == 1729) {
                        check(g.raid.interrupts == 1 && g.raid.stun > 0, "E interrupts");
                        for (int n = 0; n < 10800 && !g.trial.result; ++n)
                            g.tick(1.f / 60, sanctumPilot(g));
                    }
                    if (i == 1731)
                        check(ui.mode == Mode::Pause && g.trial.result == 1 && g.sanctum.earned(0), "Raid win");
                    if (i == 1735)
                        check(g.raid.lobby && g.raid.hard, "Heroic unlocked");
                    if (i == 1739)
                        check(ui.mode == Mode::Pause && !g.trial.result, "Pause sanctum");
                    if (i == 1741)
                        check(g.trial.time < .1f && ui.mode == Mode::Game && g.raid.hard, "Retry heroic");
                    if (i == 1745) {
                        check(!g.raid.active && !g.trial.active && ui.mode == Mode::Game &&
                                  json(g.hero) == studioBefore, "Sanctum journey restored");
                        report << "PASS · F11, job switch, Tab, skill, help, E, win, heroic, retry and field return"
                               << endl;
                        g.rest = 0;
                    }
                    if (i == 1752)
                        check(g.raid.lobby && g.raid.frost.on && !g.raid.hard, "Belfry independent lock");
                    if (i == 1756) {
                        check(g.hero.job == 2 && !g.raid.lobby, "Ranger belfry");
                        for (int n = 0; n < 300 && !g.raid.lance(); ++n)
                            g.tick(1.f / 60, {});
                        check(g.raid.frost.locked == 2, "Belfry healer aggro");
                    }
                    if (i == 1759) {
                        check(g.raid.frost.locked == 0, "E taunt");
                        for (int n = 0; n < 200 && g.raid.wind > .71f; ++n)
                            g.tick(1.f / 60, {});
                    }
                    if (i == 1762) {
                        check(g.raid.frost.brace > 0, "F shield");
                        for (int n = 0; n < 70 && g.raid.wind > 0; ++n)
                            g.tick(1.f / 60, {});
                        check(g.raid.frost.parries == 1, "Ice lance reflected");
                    }
                    if (i == 1766)
                        check(ui.mode == Mode::Pause, "Belfry pause");
                    if (i == 1769)
                        for (int n = 0; n < 10500 && !g.trial.result; ++n)
                            g.tick(1.f / 60, belfryPilot(g));
                    if (i == 1771)
                        check(g.trial.result == 1 && g.belfry.earned(0), "Belfry victory");
                    if (i == 1775)
                        check(g.raid.frost.on && g.raid.lobby && g.raid.hard, "Heroic belfry");
                    if (i == 1781)
                        check(g.raid.hard && g.raid.frost.on && g.trial.time < .1f, "Heroic restart");
                    if (i == 1787)
                        check(!g.raid.frost.on && g.raid.lobby && g.sanctum.earned(0), "Return to sanctum");
                    if (i == 1789) {
                        check(!g.raid.active && !g.trial.active && ui.mode == Mode::Game &&
                                  json(g.hero) == studioBefore, "Belfry journey restored");
                        report << "PASS · F11, V, separate tier locks, E taunt, F parry, pause, rescue, win, "
                                  "heroic retry, dungeon switch and field return" << endl;
                        break;
                    }
                }
                if (validate && i == 67) {
                    report << "PASS · 32 views and PNG photo exported" << endl;
                    report << "CPU " << cpu << "s. 10 frames "
                           << chrono::duration<float>(chrono::steady_clock::now() - start).count() << "s"
                           << endl;
                }
            }
            if (!benchmark)
                ui.scenery.route.saveCurrent(ui.scenery.skiff);
            if (g.trek.active && !test)
                g.leaveRange();
            if (g.raid.active && !test)
                ui.closeSanctum();
            if (!benchmark && ui.mode != Mode::Create)
                g.save();
            check(profiler.finish(r.r, report), "Frame profile export");
        }
        renderer.reset();
        DestroyWindow(wnd);
        return 0;
    } catch (const exception &e) {
        ofstream(filming ? base + ".error.log" : "Saved/error.log") << e.what() << endl;
        if (!test)
            MessageBoxA(nullptr, e.what(), "Starfall", MB_OK | MB_ICONERROR);
        return 1;
    }
}
