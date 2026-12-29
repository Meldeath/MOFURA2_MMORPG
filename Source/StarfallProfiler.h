#pragma once
#include "Common.h"
#include "FrameHistory.h"
#include <shellapi.h>
#include <future>
#include <cstdio>
#include <cwchar>

namespace star {
class StarfallProfiler {
  public:
    using Data = FrameHistory;
    using Clock = Data::Clock;
    static constexpr int warmup = 60, measured = 300;
    Data Stats;
    bool benchmark = false;
    string route = "play";
    unsigned width = 1600, height = 900;

    void configure(bool scripted) {
        std::optional<Mode> displayArg;
        int count = 0;
        auto args = CommandLineToArgvW(GetCommandLineW(), &count);
        for (int i = 1; args && i < count; ++i) {
            const wstring_view arg(args[i]);
            if (arg == L"--benchmark")
                benchmark = true;
            else if (arg == L"--profiler")
                displayArg = Details;
            else if (arg == L"--fps")
                displayArg = Compact;
            else if (arg == L"--no-fps")
                displayArg = Hidden;
            else if (arg == L"--profile-csv")
                ExportOnExit = true;
            else if (arg == L"--profile-720p") {
                width = 1280;
                height = 720;
            } else if (arg == L"--profile-hz" && i + 1 < count) {
                wchar_t *end = nullptr;
                auto hz = wcstol(args[i + 1], &end, 10);
                if (!*end && hz >= 1 && hz <= 1000) {
                    Budget = 1000. / hz;
                    ++i;
                }
            } else if (arg == L"--east-watch")
                route = "east-watch";
            else if (arg == L"--capital")
                route = "capital";
            else if (arg == L"--belfry")
                route = "belfry";
            else if (arg == L"--redmoon")
                route = "redmoon";
        }
        if (args)
            LocalFree(args);
        if (benchmark && route == "play")
            route = "capital";
        if (benchmark)
            ExportOnExit = true;
        Scripted = scripted || benchmark;
        Display = displayArg.value_or(Scripted ? Hidden : Compact);
        if (benchmark) {
            fs::create_directories(Directory);
            BenchmarkFile = output();
        }
    }
    // Use an extra frame for optional readback, outside the measured interval.
    string screenshot(int index) const {
        if (!benchmark || Display == Hidden || index != warmup + measured)
            return {};
        auto path = BenchmarkFile;
        return path.replace_extension(".png").generic_string();
    }
    bool finished(int index) const { return benchmark && index + 1 == warmup + measured + (Display != Hidden); }
    static bool shortcut(ImGuiKey k) {
        const auto &io = ImGui::GetIO();
        return io.KeyCtrl && !io.KeyAlt && !io.KeyShift && !io.KeySuper && !io.WantTextInput &&
               (k == ImGuiKey_F3 || k == ImGuiKey_F4 || k == ImGuiKey_F5 || k == ImGuiKey_F6 ||
                k == ImGuiKey_F7);
    }
    void start(Mofura::D3D12RHI &r, uint64_t id, unsigned w, unsigned h, double limiter) {
        collect(r);
        if (Export.valid() && Export.wait_for(chrono::seconds(0)) == future_status::ready)
            report(Export.get());
        if (!Scripted) {
            const auto hot = [](ImGuiKey k) { return shortcut(k) && ImGui::IsKeyPressed(k, false); };
            if (hot(ImGuiKey_F3)) {
                Display = Display == Hidden ? Compact : Display == Compact ? Details : Hidden;
                Stats.Resume();
                if (Display == Hidden && !ExportOnExit)
                    Stats.Clear();
                Refresh = {};
            }
            if (Display != Hidden) {
                if (hot(ImGuiKey_F5)) {
                    Stats.Clear();
                    Refresh = {};
                }
                if (hot(ImGuiKey_F4) || hot(ImGuiKey_F7)) {
                    Display = Details;
                    bool worst = hot(ImGuiKey_F7);
                    if (Stats.IsFrozen() && !worst)
                        Stats.Resume();
                    else
                        Stats.Freeze(worst);
                    Refresh = {};
                }
                if (Stats.IsFrozen() && !ImGui::GetIO().WantTextInput) {
                    if (ImGui::IsKeyPressed(ImGuiKey_LeftBracket))
                        Stats.Step(-1);
                    if (ImGui::IsKeyPressed(ImGuiKey_RightBracket))
                        Stats.Step(1);
                }
                if (hot(ImGuiKey_F6) && !Export.valid() && !Stats.View().empty()) {
                    try {
                        Export = async(launch::async,
                                       [file = output(), frames = Stats.View(), target = Budget, scene = route] {
                                           return save(file, frames, target, scene, false);
                                       });
                    } catch (...) {
                        report(false);
                    }
                }
            }
        }
        if (Display != Hidden || ExportOnExit) {
            Stats.Begin(id, w, h);
            Stats.Current().Cpu[Data::Pace] = limiter;
        }
    }
    void elapsed(Data::Stage stage, Clock::time_point from, Clock::time_point to = Clock::now()) {
        if (Stats.Recording())
            Stats.Current().Cpu[stage] = Data::Ms(from, to);
    }

    // These slots follow the existing command allocators. Reset has already retired
    // the old fence on this slot. No graphics queue drain is needed during play.
    void beginCommands(Mofura::D3D12RHI &r, unsigned slot, Mofura::RHICommandList &commands, bool pending,
                       bool supersampling, size_t actors) {
        if (!Stats.Recording())
            return;
        collect(r);
        auto &f = Stats.Current();
        f.SlotWaits = pending;
        f.Supersampled = supersampling;
        f.Actors = actors;
        f.Passes.reserve(10);
        auto &gpu = Slots[slot];
        if (!gpu.tried) {
            gpu.tried = true;
            gpu.timer.Initialize(r, 16);
        }
        Active = &gpu;
        List = &commands;
        Query = gpu.timer.IsInitialized() && !gpu.fence;
        if (Query)
            gpu.timer.BeginFrame();
        Draws = 0;
    }
    void pass(const char *name) {
        if (!Active)
            return;
        endPass();
        if (Query)
            Query = Active->timer.BeginPass(*List, name);
        Region = &Stats.Current().Region(name);
        PassStart = Clock::now();
    }
    void resolveCommands() {
        if (!Active)
            return;
        endPass();
        if (Query)
            Query = Active->timer.Resolve(*List);
        Stats.Current().Draws = Draws;
    }
    void submitted(uint64_t fence) {
        if (!Active)
            return;
        if (Query && fence) {
            Active->fence = fence;
            Active->id = Stats.Current().Id;
            Active->serial = ++Serial;
        }
        List = nullptr;
        Active = nullptr;
    }
    unsigned Draws = 0;
    bool finish(Mofura::D3D12RHI &r, ostream &log) {
        if (Export.valid())
            report(Export.get());
        if (!ExportOnExit)
            return true;
        // Only at program exit, retire outstanding scene queries before writing.
        for (auto &s : Slots)
            if (s.fence && !r.WaitForGraphicsFence(s.fence))
                return false;
        collect(r);
        auto file = benchmark ? BenchmarkFile : output();
        const auto &live = Stats.Live();
        if (benchmark && live.size() < warmup + measured)
            return false;
        const bool ok = benchmark
                            ? save(file, Data::History(live.begin() + warmup, live.begin() + warmup + measured),
                                   Budget, route, true, Display)
                            : save(file, live, Budget, route, false);
        log << (ok ? "Profile saved " : "Profile export failed ") << file.generic_string() << endl;
        return ok;
    }

    void draw() {
        if (Display == Hidden)
            return;
        const auto &history = Stats.View();
        const auto now = Clock::now();
        const bool preview = benchmark && history.size() == warmup + measured;
        if (preview) {
            Summary = Data::Analyze(Data::History(history.begin() + warmup, history.end()), Budget);
            double total = 0;
            for (size_t i = warmup; i < history.size(); ++i)
                total += history[i].IntervalMs;
            if (total > 0) {
                Summary.MeanMs = total / measured;
                Summary.Fps = 1000. / Summary.MeanMs;
            }
        } else if (now >= Refresh || (!Summary.Count && history.size() > 1)) {
            Summary = Data::Analyze(history, Budget);
            Refresh = now + chrono::milliseconds(200);
        }
        auto *d = ImGui::GetForegroundDrawList();
        const auto area = ImGui::GetIO().DisplaySize;
        bool full = Display == Details && !history.empty();
        const bool status = Export.valid() || now < NoticeUntil;
        const float width = full ? 424.f : 256.f;
        // Keep the compact strip above the centered raid name and health bar.
        const float height = full ? 567.f : status ? 47.f : 24.f;
        const float scale = min({1.f, (area.x - 16) / width, (area.y - 16) / height});
        if (scale <= 0)
            return;
        float left = full ? area.x - width * scale - 12 : (area.x - width * scale) * .5f;
        auto p = [&](float x, float y) { return ImVec2{left + x * scale, (full ? 10.f : 0.f) + y * scale}; };
        constexpr auto ink = IM_COL32(239, 245, 255, 255), dim = IM_COL32(175, 194, 218, 255);
        constexpr auto mint = IM_COL32(99, 235, 207, 255), blue = IM_COL32(134, 197, 255, 255);
        constexpr auto gold = IM_COL32(255, 202, 113, 255), red = IM_COL32(255, 111, 107, 255);
        constexpr auto grid = IM_COL32(90, 121, 163, 150);
        auto label = [&](float x, float y, float size, ImU32 color, const char *fmt, auto... args) {
            char buf[160];
            snprintf(buf, sizeof(buf), fmt, args...);
            d->AddText(ImGui::GetFont(), size * scale, p(x, y), color, buf);
        };
        auto line = [&](float y) { d->AddLine(p(14, y), p(width - 14, y), grid); };
        d->AddRectFilled(p(0, 0), p(width, height), IM_COL32(9, 17, 32, 246), 7 * scale);
        d->AddRect(p(0, 0), p(width, height), grid, 7 * scale);
        if (Summary.Count) {
            label(13, full ? 6 : 2, 18, Summary.MeanMs > Budget ? gold : mint, "%.1f FPS", Summary.Fps);
            label(116, full ? 8 : 4, 15, ink, "%.2f ms", Summary.MeanMs);
        } else
            label(13, full ? 8 : 4, 15, dim, "Sampling...");
        if (status)
            label(14, height - 23, 14, Export.valid() || LastSaved ? mint : red, "%s",
                  Export.valid() ? "Saving..."
                  : LastSaved    ? "Saved   /   CSV + JSON"
                                 : "Profile export failed");
        if (!full) {
            label(194, 5, 12, dim, "Ctrl+F3");
            return;
        }
        const auto index = Stats.Index();
        const auto &f = history[index];
        label(216, 8, 15, dim, "1%% low   %.1f", Summary.LowFps);
        label(353, 9, 13, Stats.IsFrozen() ? gold : mint, "%s",
              preview            ? "RUN"
              : Stats.IsFrozen() ? "FROZEN"
                                 : "LIVE");
        line(37);
        label(14, 42, 14, ink, "P95  %.2f       P99  %.2f       Max  %.2f ms", Summary.P95, Summary.P99,
              Summary.WorstMs);
        size_t end = min(history.size(), max<size_t>(180, index + 91)), first = end > 180 ? end - 180 : 0;
        double top = max(Budget * 1.7, Summary.P95 * 1.12);
        auto yFor = [&](double ms) { return 123.f - 56.f * float(min(1., ms / top)); };
        d->AddRectFilled(p(14, 65), p(410, 124), IM_COL32(4, 10, 20, 220));
        float stride = 396.f / (end - first);
        for (size_t i = first; i < end; i++) {
            float x = 14 + (i - first) * stride;
            double ms = history[i].IntervalMs;
            if (ms > 0)
                d->AddRectFilled(p(x, yFor(ms)), p(x + stride - min(2.f, stride * .15f), 123),
                                 ms > top      ? red
                                 : ms > Budget ? gold
                                               : IM_COL32(65, 200, 178, 210));
            if (i == index)
                d->AddLine(p(x + stride * .5f, 65), p(x + stride * .5f, 124), ink, 1.5f);
        }
        d->AddLine(p(14, yFor(Budget)), p(410, yFor(Budget)), IM_COL32(255, 226, 184, 200));
        label(14, 128, 14, dim, "Budget %.2f ms      %zu / %zu over", Budget, Summary.OverBudget, Summary.Count);
        line(151);
        label(14, 158, 15, ink, "#%llu    %ux%u%s", f.Id, f.Width, f.Height, f.Supersampled ? "  2x" : "");
        if (f.IntervalMs > 0)
            label(204, 158, 15, blue, "Frame %.2f", f.IntervalMs);
        if (f.GpuMs >= 0)
            label(309, 158, 15, mint, "GPU %.2f ms", f.GpuMs);
        else
            label(309, 158, 15, dim, "GPU  --");
        label(14, 181, 14, dim, "Draws  %zu      Instances  %zu      Actors  %zu", f.Draws, f.Instances,
              f.Actors);
        for (size_t i = 0; i < Data::StageCount; i++) {
            float x = 14 + (i % 2) * 205, y = 207 + (i / 2) * 19;
            label(x, y, 14, dim, "%s", Data::Labels[i]);
            label(x + 105, y, 14, f.Cpu[i] > Budget ? gold : blue, "%.2f ms", f.Cpu[i]);
        }
        label(219, 283, 14, dim, "Slot busy              %zu", f.SlotWaits);
        line(307);
        label(14, 314, 13, dim, "RENDER PASSES    /    ms");
        label(271, 314, 13, blue, "CPU");
        label(348, 314, 13, mint, "GPU");
        vector<const Data::Pass *> sorted;
        for (const auto &pass : f.Passes)
            sorted.push_back(&pass);
        sort(sorted.begin(), sorted.end(),
             [](const auto *a, const auto *b) { return max(a->GpuMs, a->CpuMs) > max(b->GpuMs, b->CpuMs); });
        for (size_t i = 0; i < min<size_t>(9, sorted.size()); i++) {
            const auto &pass = *sorted[i];
            float y = 337 + 19 * i;
            float bar = float(clamp(max(pass.CpuMs, pass.GpuMs) / Budget, 0., 1.));
            d->AddRectFilled(p(14, y), p(14 + 239 * bar, y + 16), IM_COL32(56, 130, 174, 100));
            label(17, y, 14, ink, "%s", pass.Name.c_str());
            label(271, y, 14, blue, "%.3f", pass.CpuMs);
            if (pass.GpuMs >= 0)
                label(348, y, 14, mint, "%.3f", pass.GpuMs);
            else
                label(348, y, 14, dim, "--");
        }
        line(516);
        label(14, 521, 13, dim, "Ctrl+F3  Display      Ctrl+F4  %s      Ctrl+F7  Worst",
              Stats.IsFrozen() ? "Resume" : "Freeze");
        if (!status)
            label(14, 543, 13, dim, "[  ]  Step             Ctrl+F5  Reset         Ctrl+F6  Save");
    }

  private:
    struct Slot {
        Mofura::Renderer::GpuTimestampProfiler timer;
        uint64_t id = 0, serial = 0, fence = 0;
        bool tried = false;
    };
    array<Slot, 3> Slots;
    Slot *Active = nullptr;
    Data::Pass *Region = nullptr;
    Mofura::RHICommandList *List = nullptr;
    bool Query = false;
    uint64_t Serial = 0;
    Clock::time_point PassStart{}, Refresh{}, NoticeUntil{};
    Data::Summary Summary;
    enum Mode { Hidden, Compact, Details } Display = Hidden;
    bool ExportOnExit = false, LastSaved = false, Scripted = false;
    double Budget = 1000. / 60.;
    unsigned Exports = 0;
    fs::path Directory = "Saved/Validation/Profiling", BenchmarkFile;
    future<bool> Export;

    void endPass() {
        if (!Region)
            return;
        Region->CpuMs = Data::Ms(PassStart);
        if (Query)
            Query = Active->timer.EndPass(*List);
        Region = nullptr;
    }
    void collect(Mofura::D3D12RHI &r) {
        const auto completed = r.GetCompletedGraphicsFenceValue();
        for (auto &s : Slots)
            if (s.fence && s.fence <= completed) {
                if (s.timer.Collect())
                    Stats.Resolve(s.id, s.serial, s.fence, s.timer.GetSamples());
                s.fence = 0;
            }
    }
    void report(bool success) {
        LastSaved = success;
        NoticeUntil = Clock::now() + chrono::seconds(3);
    }
    fs::path output() {
        SYSTEMTIME t{};
        GetLocalTime(&t);
        return Directory / format("Starfall-{}-{:04}{:02}{:02}-{:02}{:02}{:02}-{}-{}.csv", route, t.wYear,
                                  t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond, GetCurrentProcessId(),
                                  ++Exports);
    }

    static bool save(fs::path file, const Data::History &frames, double budget, const string &scenario, bool run,
                     Mode overlay = Hidden) noexcept {
        try {
            if (!Data::WriteCsv(file, frames, budget))
                return false;
            auto summary = Data::Analyze(frames, budget);
            json report = {{"scenario", scenario},
                           {"benchmark", run},
                           {"schema", 1},
                           {"resolution", {frames.back().Width, frames.back().Height}},
                           {"warmup_frames", run ? warmup : 0},
                           {"frames", frames.size()},
                           {"intervals", summary.Count},
                           {"budget_ms", budget},
                           {"over_budget", summary.OverBudget},
                           {"low_1pct_fps", summary.LowFps},
                           {"p95_ms", summary.P95},
                           {"p99_ms", summary.P99},
                           {"max_ms", summary.WorstMs}};
            if (run)
                report["overlay"] = overlay == Details ? "details" : overlay == Compact ? "compact" : "off";
            struct Samples {
                double sum = 0;
                size_t count = 0;
                void add(double ms) {
                    if (ms >= 0) {
                        sum += ms;
                        count++;
                    }
                }
            };
            map<string, Samples> metrics;
            double duration = 0;
            for (const auto &f : frames) {
                duration += f.IntervalMs;
                for (size_t i = 0; i < Data::StageCount; i++)
                    metrics[Data::Columns[i]].add(f.Cpu[i]);
                metrics["gpu_ms"].add(f.GpuMs);
                metrics["scene_draws"].add(double(f.Draws));
                metrics["instances"].add(double(f.Instances));
                metrics["skinned_actors"].add(double(f.Actors));
                for (const auto &p : f.Passes) {
                    metrics["cpu." + p.Name + "_ms"].add(p.CpuMs);
                    metrics["gpu." + p.Name + "_ms"].add(p.GpuMs);
                }
            }
            if (summary.Count) {
                report["mean_fps"] = 1000. * summary.Count / duration;
                report["mean_frame_ms"] = duration / summary.Count;
            }
            for (const auto &[name, s] : metrics) {
                report["samples"][name] = s.count;
                if (s.count)
                    report["mean"][name] = s.sum / s.count;
            }
            ofstream out(file.replace_extension(".json"));
            out << report.dump(2) << '\n';
            out.close();
            return bool(out);
        } catch (...) {
            return false;
        }
    }
};
} // namespace star
