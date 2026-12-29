#include "../Source/StarfallProfiler.h"
#include <iostream>

int main() {
    using namespace std::chrono_literals;
    using Data = star::FrameHistory;
    try {
        // Exercise the same ImGui input path without a window or a live player save.
        ImGui::CreateContext();
        auto &io = ImGui::GetIO();
        io.IniFilename = nullptr;
        io.DisplaySize = {1600, 900};
        io.DeltaTime = 1.f / 60;
        io.ConfigInputTrickleEventQueue = false;
        unsigned char *pixels;
        int w, h;
        io.Fonts->GetTexDataAsRGBA32(&pixels, &w, &h);
        Mofura::D3D12RHI r;
        star::StarfallProfiler profiler;
        profiler.configure(false);
        auto &stats = profiler.Stats;
        uint64_t id = 0;
        auto time = Data::Clock::time_point{};
        auto step = [&] {
            ImGui::NewFrame();
            profiler.start(r, ++id, 1600, 900, 0);
            profiler.draw();
            ImGui::Render();
            stats.End(time += (id == 3 ? 50ms : 10ms));
            return ImGui::GetDrawData()->TotalVtxCount;
        };
        auto press = [&](ImGuiKey key, bool ctrl = true) {
            io.AddKeyEvent(ImGuiMod_Ctrl, ctrl);
            io.AddKeyEvent(key, true);
            step();
            io.AddKeyEvent(key, false);
            io.AddKeyEvent(ImGuiMod_Ctrl, false);
            return step();
        };
        step();
        step();
        step();
        const auto compact = step();
        check(compact > 0 && press(ImGuiKey_F3, false) == compact, "Plain F3 belongs to gameplay");
        check(press(ImGuiKey_F3) > compact, "Ctrl+F3 details");
        star::GpuTimestampSample samples[] = {{"Sun", 12, 22, 750., true, 0}, {"World", 22, 55, 3250., true, 0}};
        check(stats.Resolve(3, 3, 49, samples) && !stats.Resolve(3, 3, 49, samples),
              "Late and duplicate GPU data");
        press(ImGuiKey_F7);
        check(stats.IsFrozen() && stats.Index() == 2 && stats.View()[2].GpuMs == 4, "Worst frame selection");
        press(ImGuiKey_LeftBracket, false);
        check(stats.Index() == 1, "Previous frame");
        press(ImGuiKey_RightBracket, false);
        check(stats.Index() == 2, "Next frame");
        const auto frozen = stats.View().size();
        press(ImGuiKey_F6);
        press(ImGuiKey_F4);
        check(!stats.IsFrozen() && stats.Live().size() > frozen, "Resume live view");
        press(ImGuiKey_F5);
        check(stats.Live().size() == 2 && stats.Live().front().IntervalMs == 0, "Reset cadence");
        check(press(ImGuiKey_F3) == 0 && stats.Live().empty(), "Disable recording");
        check(press(ImGuiKey_F3) > 0, "Re-enable FPS");
        check(profiler.finish(r, cout), "Finish");
        bool saved = false;
        for (auto &item : fs::directory_iterator("Saved/Validation/Profiling")) {
            auto name = item.path().filename().string();
            if (!name.starts_with("Starfall-play-") ||
                !name.ends_with(format("-{}-1.json", GetCurrentProcessId())))
                continue;
            auto summary = json::parse(ifstream(item.path()));
            check(summary["frames"] == frozen && summary["samples"]["gpu_ms"] == 1, "Frozen export snapshot");
            saved = true;
        }
        check(saved, "Ctrl+F6 export");
        for (int i = 0; i < 605; ++i) {
            stats.Begin(++id, 1600, 900);
            stats.End(time += 10ms);
        }
        check(stats.Live().size() == 600 && Data::Analyze(stats.Live(), 16.67).LowFps == 100, "Bounded history");
        ImGui::DestroyContext();
        cout << "PASS  FPS, controls, history, GPU frame join and async CSV/JSON export\n";
    } catch (const exception &e) {
        cerr << e.what() << '\n';
        return 1;
    }
}
