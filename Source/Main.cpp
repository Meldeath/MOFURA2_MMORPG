#include <thread>
#include "Renderer.h"
#include "Interface.h"
#include "Validation.h"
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
    if (ui.mode == Mode::Create) {
        g.sound.reconnect();
        g.clock += dt;
        if (key(ImGuiKey_Escape)) {
            if (ui.replace)
                ui.replace = false;
            else
                ui.quit = true;
        }
        if (key(ImGuiKey_Enter) && !io.WantTextInput)
            ui.enter(ui.hasSave);
        return;
    }
    if (key(ImGuiKey_Escape)) {
        if (ui.view.photo)
            ui.view.photo = false;
        else if (g.dialog)
            g.dialog = false;
        else
            ui.mode = ui.mode == Mode::Game ? Mode::Pause : Mode::Game;
        return;
    }
    if (key(ImGuiKey_P)) {
        ui.view.photo = !ui.view.photo;
        ui.mode = Mode::Game;
        g.dialog = false;
    }
    auto toggle = [&](ImGuiKey k, Mode m) {
        if (key(k) && !g.dialog && !ui.view.photo)
            ui.mode = ui.mode == m ? Mode::Game : m;
    };
    toggle(ImGuiKey_H, Mode::Help);
    toggle(ImGuiKey_B, Mode::Bag);
    toggle(ImGuiKey_M, Mode::Map);
    if (ui.mode != Mode::Game)
        return;
    if (key(ImGuiKey_F10))
        g.solar += pi * .5f;
    Controls in;
    if (ImGui::IsMouseDown(1) || ui.view.photo && ImGui::IsMouseDown(0)) {
        in.turn = io.MouseDelta.x * .006f;
        in.pitch = io.MouseDelta.y * .0051f;
    }
    in.turn += float(held(ImGuiKey_RightArrow) - held(ImGuiKey_LeftArrow)) * dt * 1.83f;
    in.pitch += float(held(ImGuiKey_DownArrow) - held(ImGuiKey_UpArrow)) * dt;
    in.zoom = -io.MouseWheel * .72f;
    if (ui.view.photo) {
        g.yaw += in.turn;
        g.pitch = clamp(g.pitch + in.pitch, -.38f, 1.39f);
        g.zoom = clamp(g.zoom + in.zoom, 2.3f, 24.f);
        ui.view.photoFov = clamp(ui.view.photoFov + (held(ImGuiKey_S) - held(ImGuiKey_W)) * dt * 36, 23.f, 86.f);
        return;
    }
    in.forward = float(held(ImGuiKey_W) - held(ImGuiKey_S));
    in.side = float(held(ImGuiKey_D) - held(ImGuiKey_A));
    in.run = io.KeyShift;
    in.jump = key(ImGuiKey_Space);
    in.use = key(ImGuiKey_F);
    in.ride = key(ImGuiKey_R);
    in.cycle = key(ImGuiKey_T);
    in.tab = key(ImGuiKey_Tab);
    in.dash = key(ImGuiKey_Q);
    in.potion = key(ImGuiKey_5);
    for (int j = 0; j < 4; j++)
        in.skills[j] = held(ImGuiKey(ImGuiKey_1 + j));
    if (ImGui::IsMouseDown(0) && !g.dialog) {
        float x = io.MousePos.x / ui.u - ui.w * .5f, y = io.MousePos.y / ui.u - ui.h;
        if (abs(x) < 241 && y > -106) {
            int i = clamp(int((x + 239) / 68), 0, 6);
            if (i < 4)
                in.skills[i] = true;
            if (ImGui::IsMouseClicked(0)) {
                if (i == 4)
                    in.potion = true;
                if (i == 5)
                    in.dash = true;
                if (i == 6)
                    in.ride = true;
            }
        } else
            in.skills[0] = true;
    }
    g.tick(dt, in);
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
        g.hero.xp = 12*85;
        g.health = float(g.maxHP());
        g.cast(2);
    }
    if (i == 10) {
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
    if (i==23||i==25||i==27){
        g.hero.p=i==23?land(-4,82):i==25?land(-26,25):land(72,63);
        g.yaw=g.face=i==23?-.27f:i==25?-2.67f:0;
        g.pitch=i==27?.38f:.14f;
        g.zoom=i==27?8.7f:6.25f;
        g.numbers.clear();
        g.effects.clear();
        g.resetParty();
        g.hero.quest=i==23?15:i==25?4:12;
        g.target=-1;
        if(i==27){
            auto& boss=g.enemies.back();
            boss.p=boss.home;
            boss.wind=.245f;
            boss.comet=true;
            boss.strike=g.hero.p;
            boss.hp=boss.maxhp*.42f;
            g.target=int(g.enemies.size())-1;
        }
    }
    if(i==24||i==26||i==28)
        path=string("Saved/Validation/")+(i==24?"market":i==26?"mill":"comet")+".ppm";
    if (i >= 2)
        g.tick(.016f, {});
}
int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, wchar_t *cmd, int) {
    bool reel = wcsstr(cmd, L"--reel") != nullptr;
    bool test = reel || wcsstr(cmd, L"--test") != nullptr;
    try {
        wchar_t file[MAX_PATH];
        GetModuleFileNameW(nullptr, file, MAX_PATH);
        fs::current_path(fs::path(file).parent_path());
        fs::create_directories("Saved/Validation");
        if (reel)
            ofstream("Saved/Validation/Reel.ppm", ios::binary | ios::trunc);
        ofstream report(reel   ? "Saved/Validation/reel.log"
                        : test ? "Saved/Validation/test.log"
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
            if (test && !reel)
                verify(g, report);
            if (reel)
                g.sound.score.open("Saved/Validation/Score.txt");
            star::Renderer r;
            r.init(wnd, w, h, meshes);
            g.sound.init(test);
            if (test && !reel) {
                Mofura::XAudio2AudioDevice testDevice;
                if (testDevice.Initialize()) {
                    auto voice = testDevice.Play(g.sound.clips.at("haven"), {0, 1, true});
                    check(voice && testDevice.IsPlaying(voice), "Audio voice");
                    testDevice.Stop(voice);
                    report << "PASS · 12 WAV files, XAudio2 voice playback (silent)" << endl;
                } else
                    report << "SKIP · XAudio2 unavailable. 12 WAV files decoded." << endl;
            }
            View view{g, meshes};
            Interface ui{g, view};
            ui.init();
            if (test) {
                ui.hasSave = false;
                g.testing = true;
            }
            if (test && !reel)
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
                GetClientRect(wnd, &rect);
                if (!test && (IsIconic(wnd) || rect.right < 2 || rect.bottom < 2)) {
                    Sleep(40);
                    continue;
                }
                r.resize(rect.right, rect.bottom);
                auto now = chrono::steady_clock::now();
                if (!test && i > 0 && now - then < chrono::milliseconds(8)) {
                    this_thread::sleep_until(then + chrono::milliseconds(8));
                    now = chrono::steady_clock::now();
                }
                float dt = min(.065f, chrono::duration<float>(now - then).count());
                then = now;
                ImGui_ImplDX12_NewFrame();
                ImGui_ImplWin32_NewFrame();
                // Exercise the input layer in the hidden test window without desktop input.
                if (test && !reel && i >= 68) {
                    auto &io = ImGui::GetIO();
                    if (i == 68) {
                        ui.mode = Mode::Create;
                        g.hero = Profile{};
                        g.yaw = 0;
                        g.dialog = false;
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
                }
                ImGui::NewFrame();
                string capture;
                if (reel)
                    showcase(ui, i, capture);
                else if (test && i < 68)
                    sample(ui, i, capture);
                else if (test)
                    update(ui, 1.f / 60);
                else if (GetForegroundWindow() == wnd) {
                    update(ui, dt);
                    if (key(ImGuiKey_F12))
                        capture = format("Saved/Photo-{}.png", GetTickCount64());
                }
                view.camera(float(r.w), float(r.h), ui.mode == Mode::Create);
                view.submit(ui.mode == Mode::Create);
                ui.draw();
                ImGui::Render();
                if (i > 28)
                    cpu += chrono::duration<double>(chrono::steady_clock::now() - now).count();
                r.render(view.scene, meshes, capture);
                if (capture.ends_with(".png")) {
                    if (test)
                        check(r.photoSaved, "PNG capture failed");
                    else
                        g.say(r.photoSaved ? "사진을 Saved 폴더에 저장했습니다" : "사진 저장 실패");
                }
                if (test && i == 28)
                    start = chrono::steady_clock::now();
                if (reel && i == 689)
                    break;
                if (test && !reel && i >= 70) {
                    if (i == 70)
                        check(ui.mode == Mode::Game, "Start button");
                    if (i == 74)
                        check(g.hero.p.z > .1f, "Movement input");
                    if (i == 76)
                        check(ui.mode == Mode::Help, "Help overlay");
                    if (i == 79) {
                        check(ui.mode == Mode::Game, "Dismiss help");
                        report << "PASS · new game click, movement, help and escape" << endl;
                        break;
                    }
                }
                if (test && !reel && i == 67) {
                    report << "PASS · 14 views and PNG photo exported" << endl;
                    report << "CPU " << cpu << "s. 39 frames "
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
