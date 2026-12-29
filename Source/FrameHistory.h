#pragma once
#include "Mofura/Renderer/GpuTimestampProfiler.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <deque>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <locale>
#include <map>
#include <numeric>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace star {
using Mofura::Renderer::GpuTimestampSample;
// Starfall records its own forward passes on the game thread. Timestamp batches
// are matched by original frame ID, after retiring each of its three GPU slots.
class FrameHistory {
  public:
    using Clock = std::chrono::steady_clock;
    static constexpr size_t Capacity = 600;
    enum Stage { Pace, Tick, Scene, Ui, Reset, Upload, Record, Submit, Present, StageCount };
    static constexpr std::array<const char *, StageCount> Labels{"Frame limiter", "Simulation", "Build scene",
                                                                 "Build UI",      "Slot reset", "Pose + upload",
                                                                 "Record CPU",    "Submit",     "Present CPU"};
    static constexpr std::array<const char *, StageCount> Columns{"limiter_ms", "tick_ms",       "scene_ms",
                                                                  "ui_ms",      "slot_reset_ms", "upload_ms",
                                                                  "record_ms",  "submit_ms",     "present_ms"};
    struct Pass {
        std::string Name;
        size_t Depth = 0;
        double CpuMs = -1, GpuMs = -1;
    };
    struct Frame {
        std::uint64_t Id = 0, Submission = 0, Fence = 0;
        unsigned Width = 0, Height = 0;
        double IntervalMs = 0, GpuMs = -1;
        std::array<double, StageCount> Cpu{};
        size_t Draws = 0, Instances = 0, Actors = 0, SlotWaits = 0;
        bool Supersampled = false;
        std::vector<Pass> Passes;

        Pass &Region(const std::string &name, size_t depth = 0) {
            for (auto &p : Passes)
                if (p.Name == name && p.Depth == depth)
                    return p;
            return Passes.emplace_back(Pass{name, depth});
        }
    };
    using History = std::deque<Frame>;
    struct Summary {
        double Fps = 0, MeanMs = 0, LowFps = 0, P95 = 0, P99 = 0, WorstMs = 0;
        size_t Count = 0, OverBudget = 0;
    };

    static double Ms(Clock::time_point start, Clock::time_point end = Clock::now()) {
        return std::chrono::duration<double, std::milli>(end - start).count();
    }

    // Use real present cadence, never the capped/fixed simulation delta.
    // The first presentation after a pause has no valid predecessor.
    void Begin(std::uint64_t id, unsigned width, unsigned height) {
        Active = Frame{};
        Active.Id = id;
        Active.Width = width;
        Active.Height = height;
    }
    Frame &Current() { return Active; }
    bool Recording() const { return Active.Id != 0; }
    void Discontinuity() { Previous.reset(); }
    void End(Clock::time_point now = Clock::now()) {
        if (!Recording())
            return;
        if (Previous && now > *Previous)
            Active.IntervalMs = Ms(*Previous, now);
        Previous = now;
        if (Frames.size() == Capacity)
            Frames.pop_front();
        Frames.push_back(std::move(Active));
        Active = Frame{};
    }
    void Clear() {
        Active = {};
        Previous.reset();
        Frames.clear();
        Resume();
    }
    // May arrive several presents later
    // when a frame slot retires. Never associate samples with the newest CPU frame.
    bool Resolve(std::uint64_t id, std::uint64_t submission, std::uint64_t fence,
                 std::span<const GpuTimestampSample> samples) {
        if (!id || !submission || !fence || samples.empty())
            return false;
        Frame *frame = Active.Id == id ? &Active : nullptr;
        if (!frame)
            for (auto it = Frames.rbegin(); it != Frames.rend() && it->Id >= id; ++it)
                if (it->Id == id) {
                    frame = &*it;
                    break;
                }
        if (!frame || frame->Submission)
            return false;
        double total = 0;
        bool root = false;
        for (const auto &s : samples) {
            if (!s.Resolved || s.Name.empty() || s.EndTick < s.BeginTick || !std::isfinite(s.Microseconds) ||
                s.Microseconds < 0)
                return false;
            if (s.Depth == 0) {
                total += s.Microseconds / 1000.;
                root = true;
            }
        }
        if (!root || !std::isfinite(total))
            return false;
        frame->Submission = submission;
        frame->Fence = fence;
        frame->GpuMs = total;
        for (const auto &s : samples) {
            auto &p = frame->Region(s.Name, s.Depth);
            p.GpuMs = std::max(0., p.GpuMs) + s.Microseconds / 1000.;
        }
        return true;
    }

    const History &Live() const { return Frames; }
    const History &View() const { return Frozen.empty() ? Frames : Frozen; }
    bool IsFrozen() const { return !Frozen.empty(); }
    size_t Index() const {
        if (IsFrozen())
            return Cursor;
        // Prefer a frame with matching CPU/GPU data, but never show stale
        // timings indefinitely if a backend has stopped returning queries.
        for (size_t lag = 0; lag < std::min<size_t>(Frames.size(), 8); lag++)
            if (Frames[Frames.size() - 1 - lag].Submission)
                return Frames.size() - 1 - lag;
        return Frames.empty() ? 0 : Frames.size() - 1;
    }
    void Freeze(bool worst = false) {
        if (View().empty())
            return;
        if (!IsFrozen()) {
            Cursor = Index();
            Frozen = Frames;
        }
        if (worst)
            Cursor = static_cast<size_t>(
                std::max_element(Frozen.begin(), Frozen.end(),
                                 [](const Frame &a, const Frame &b) { return a.IntervalMs < b.IntervalMs; }) -
                Frozen.begin());
    }
    void Step(int delta) {
        if (IsFrozen())
            Cursor = static_cast<size_t>(std::clamp(int(Cursor) + delta, 0, int(Frozen.size()) - 1));
    }
    void Resume() {
        Frozen.clear();
        Cursor = 0;
    }

    static Summary Analyze(const History &frames, double budgetMs) {
        Summary s;
        std::array<double, Capacity> values{};
        double recent = 0;
        size_t recentCount = 0;
        for (auto i = frames.rbegin(); i != frames.rend() && s.Count < Capacity; ++i) {
            double ms = i->IntervalMs;
            if (!(ms > 0) || !std::isfinite(ms))
                continue;
            if (recent < 500) {
                recent += ms;
                ++recentCount;
            }
            values[s.Count++] = ms;
            if (ms > budgetMs)
                ++s.OverBudget;
        }
        if (!s.Count)
            return s;
        s.MeanMs = recent / recentCount;
        s.Fps = 1000. / s.MeanMs;
        auto end = values.begin() + s.Count;
        std::sort(values.begin(), end);
        s.P95 = values[(95 * s.Count + 99) / 100 - 1];
        s.P99 = values[(99 * s.Count + 99) / 100 - 1];
        s.WorstMs = values[s.Count - 1];
        const auto slow = (s.Count + 99) / 100;
        s.LowFps = 1000. * slow / std::accumulate(end - slow, end, 0.);
        return s;
    }

    // Wide CSV keeps every pass on the row of its originating frame. A blank
    // cell means unavailable, never a fabricated zero-duration measurement.
    static bool WriteCsv(const std::filesystem::path &path, const History &history, double budget) {
        if (history.empty())
            return false;
        std::error_code ec;
        if (path.has_parent_path())
            std::filesystem::create_directories(path.parent_path(), ec);
        if (ec)
            return false;
        std::ofstream out(path, std::ios::binary);
        if (!out)
            return false;
        out.imbue(std::locale::classic());
        out << std::fixed << std::setprecision(5);
        using Key = std::pair<size_t, std::string>;
        std::map<Key, unsigned> columns;
        for (auto &f : history)
            for (auto &p : f.Passes)
                columns[{p.Depth, p.Name}] |= (p.CpuMs >= 0 ? 1u : 0u) | (p.GpuMs >= 0 ? 2u : 0u);
        out << "frame,width,height,frame_ms,fps,budget_ms";
        for (auto name : Columns)
            out << ',' << name;
        out << ",gpu_ms,scene_draws,instances,skinned_actors,slot_busy,supersampled,submission,fence";
        for (const auto &[key, mask] : columns)
            for (unsigned k : {1u, 2u})
                if (mask & k) {
                    out << ",\"" << (k == 1 ? "cpu" : "gpu") << ".d" << key.first << ".";
                    for (char c : key.second) {
                        if (c == '"')
                            out << '"';
                        out << c;
                    }
                    out << "_ms\"";
                }
        out << '\n';
        for (const Frame &f : history) {
            out << f.Id << ',' << f.Width << ',' << f.Height << ',';
            if (f.IntervalMs > 0)
                out << f.IntervalMs << ',' << 1000. / f.IntervalMs;
            else
                out << ',';
            out << ',' << budget;
            for (double stage : f.Cpu) {
                out << ',';
                if (stage >= 0)
                    out << stage;
            }
            out << ',';
            if (f.GpuMs >= 0)
                out << f.GpuMs;
            out << ',' << f.Draws << ',' << f.Instances << ',' << f.Actors << ',' << f.SlotWaits << ','
                << f.Supersampled << ',';
            if (f.Submission)
                out << f.Submission << ',' << f.Fence;
            else
                out << ',';
            for (const auto &[key, mask] : columns) {
                const auto it = std::find_if(f.Passes.begin(), f.Passes.end(), [&](auto &p) {
                    return p.Depth == key.first && p.Name == key.second;
                });
                for (unsigned k : {1u, 2u})
                    if (mask & k) {
                        out << ',';
                        if (it == f.Passes.end())
                            continue;
                        double ms = k == 1 ? it->CpuMs : it->GpuMs;
                        if (ms >= 0)
                            out << ms;
                    }
            }
            out << '\n';
        }
        out.close();
        return bool(out);
    }

  private:
    Frame Active;
    History Frames, Frozen;
    std::optional<Clock::time_point> Previous;
    size_t Cursor = 0;
};
} // namespace star
