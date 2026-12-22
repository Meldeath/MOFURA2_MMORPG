#include <thread>
#include "Renderer.h"
#include <psapi.h>
#pragma comment(lib, "psapi.lib")
#include "Interface.h"
#include "Validation.h"
#include "SongTour.h"
#include "Showcase.h"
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
        if (key(ImGuiKey_Escape)) {
            if (ui.replace)
                ui.replace = false;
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
    bool combat = wcsstr(cmd, L"--combat") != nullptr;
    bool song = !combat && wcsstr(cmd, L"--song") != nullptr;
    SongTour tour;
    bool portraits = !song && !combat && wcsstr(cmd, L"--portraits") != nullptr;
    bool reel = portraits || song || combat || wcsstr(cmd, L"--reel") != nullptr;
    int captureFrames = portraits ? portraitFrames : song ? SongTour::frames : combat ? duelFrames : reelFrames;
    bool soak = !reel && wcsstr(cmd, L"--soak") != nullptr;
    bool validate = !reel && !soak && wcsstr(cmd, L"--test") != nullptr;
    bool test = reel || soak || validate;
    try {
        wchar_t file[MAX_PATH];
        GetModuleFileNameW(nullptr, file, MAX_PATH);
        fs::current_path(fs::path(file).parent_path());
        fs::create_directories("Saved/Validation");
        if (reel)
            ofstream(portraits ? "Saved/Validation/PortraitReel.ppm"
                     : song    ? "Saved/Validation/SongReel.ppm"
                     : combat  ? "Saved/Validation/CombatReel.ppm"
                               : "Saved/Validation/Reel.ppm",
                     ios::binary | ios::trunc);
        ofstream report(soak        ? "Saved/Validation/soak.log"
                        : portraits ? "Saved/Validation/portraits.log"
                        : song      ? "Saved/Validation/song.log"
                        : combat    ? "Saved/Validation/combat.log"
                        : reel      ? "Saved/Validation/reel.log"
                        : test      ? "Saved/Validation/test.log"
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
            g.init();
            report << "Mofura2 D3D12 · vertices " << meshes.data.size() << ", props " << g.world.props.size()
                   << endl;
            if (validate) {
                verify(g, report);
                testSlots(report);
                verifyHalls(g, report);
                verifyPortraits(report);
            }
            if (reel)
                g.sound.score.open(portraits ? "Saved/Validation/PortraitScore.txt"
                                   : song    ? "Saved/Validation/SongScore.txt"
                                   : combat  ? "Saved/Validation/CombatScore.txt"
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
                    report << "PASS · 27 WAV files, XAudio2 voice playback (silent)" << endl;
                } else
                    report << "SKIP · XAudio2 unavailable. 27 WAV files decoded." << endl;
            }
            View view{g, meshes};
            Interface ui{g, view};
            ui.init();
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
            for (int i = 0; !ui.quit && !closing; i++) {
                MSG msg{};
                while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
                    TranslateMessage(&msg);
                    DispatchMessageW(&msg);
                }
                if (closing)
                    break;
                bool soakSong = soak && i >= 3 * reelFrames;
                int subframe = soakSong ? i - 3 * reelFrames : i;
                int half = (soakSong ? SongTour::frames : reelFrames) / 2;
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
                if (portraits)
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
                        capture =
                            format("Saved/{}-{}.png", view.dressing ? "Portrait" : "Photo", GetTickCount64());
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
                }
                view.camera(float(r.w), float(r.h), ui.mode == Mode::Create);
                view.submit(ui.mode == Mode::Create);
                ui.draw();
                ImGui::Render();
                if (i > 57)
                    cpu += chrono::duration<double>(chrono::steady_clock::now() - now).count();
                r.render(view.scene, meshes, capture);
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
                    if (i + 1 == (reelFrames + SongTour::frames) * 3) {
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
        ofstream("Saved/error.log") << e.what() << endl;
        if (!test)
            MessageBoxA(nullptr, e.what(), "Starfall", MB_OK | MB_ICONERROR);
        return 1;
    }
}
