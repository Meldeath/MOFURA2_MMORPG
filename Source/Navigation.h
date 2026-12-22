#pragma once
#include "Valley.h"
#include <queue>

// The terrain is immutable during a session. Cache its traversable cells once.
// Agent positions remain continuous between nodes. The same path guides the map.
class Navigation {
    static constexpr int X0 = -64, Z0 = -38, W = 159, H = 170;
    struct Cell {
        V p;
        float cost;
        unsigned exits = 0;
    };
    vector<Cell> grid;
    static constexpr int dx[8] = {1, 0, -1, 0, 1, -1, -1, 1};
    static constexpr int dz[8] = {0, 1, 0, -1, 1, 1, -1, -1};
    int index(int x, int z) const {
        return x < X0 || x >= X0 + W || z < Z0 || z >= Z0 + H ? -1 : (z - Z0) * W + x - X0;
    }
    int nearest(V p) const {
        if (grid.empty())
            return -1;
        int best = -1;
        float score = FLT_MAX;
        int x = clamp(int(round(p.x)), X0, X0 + W - 1), z = clamp(int(round(p.z)), Z0, Z0 + H - 1);
        for (int radius = 0; radius <= 14; radius++) {
            for (int row = -radius; row <= radius; row++)
                for (int col = -radius; col <= radius; col++) {
                    if (max(abs(row), abs(col)) != radius)
                        continue;
                    int i = index(x + col, z + row);
                    if (i < 0 || !grid[i].exits)
                        continue;
                    float d = dist(grid[i].p, p);
                    if (d < score) {
                        best = i;
                        score = d;
                    }
                }
            if (best >= 0 && score < radius + .5f)
                break;
        }
        return best;
    }

  public:
    void build(const Valley &world) {
        grid.resize(W * H);
        for (int n = 0; n < W * H; n++) {
            V p = land(float(X0 + n % W), float(Z0 + n / W));
            grid[n] = {p, world.walkable(p, .41f) ? (pathWidth(p.x, p.z) < 0 ? 1.f : 1.23f) : 0.f};
        }
        for (int n = 0; n < W * H; n++) {
            auto &cell = grid[n];
            if (!cell.cost)
                continue;
            for (int k = 0; k < 8; k++) {
                int j = index(X0 + n % W + dx[k], Z0 + n / W + dz[k]);
                if (j < 0 || !grid[j].cost || abs(grid[j].p.y - cell.p.y) > .93f)
                    continue;
                if (k >= 4 && (!grid[n + dx[k]].cost || !grid[n + dz[k] * W].cost))
                    continue;
                if (world.clearWalk(cell.p, grid[j].p, .32f))
                    cell.exits |= 1 << k;
            }
        }
    }
    V snap(const Valley &world, V p) const {
        p = land(p.x, p.z);
        if (world.walkable(p, .33f))
            return p;
        int i = nearest(p);
        return i >= 0 ? grid[i].p : land(0, 0);
    }
    vector<V> find(const Valley &world, V start, V goal) const {
        goal = snap(world, goal);
        if (world.clearWalk(start, goal, .31f))
            return {goal};
        int source = nearest(start), end = nearest(goal);
        if (source < 0 || end < 0)
            return {};
        // A* over eight neighbours. The heuristic ignores the extra cost of slopes.
        using Key = pair<float, int>;
        priority_queue<Key, vector<Key>, greater<Key>> open;
        vector<float> score(grid.size(), FLT_MAX);
        vector<int> from(grid.size(), -1);
        score[source] = 0;
        open.emplace(0.f, source);
        while (!open.empty()) {
            auto [estimate, n] = open.top();
            open.pop();
            if (n == end)
                break;
            auto &a = grid[n];
            if (estimate > score[n] + dist(a.p, grid[end].p) + .001f)
                continue;
            for (int k = 0; k < 8; k++) {
                if (!(a.exits & (1 << k)))
                    continue;
                int j = n + dx[k] + W * dz[k];
                auto &b = grid[j];
                float f = score[n] + (k < 4 ? 1.f : 1.414214f) * b.cost + abs(a.p.y - b.p.y) * .72f;
                if (f >= score[j])
                    continue;
                from[j] = n;
                score[j] = f;
                open.emplace(f + dist(b.p, grid[end].p), j);
            }
        }
        if (end != source && from[end] < 0)
            return {};
        vector<V> nodes;
        for (int i = end; i != -1; i = from[i])
            nodes.push_back(grid[i].p);
        reverse(nodes.begin(), nodes.end());
        if (world.clearWalk(nodes.back(), goal, .31f))
            nodes.push_back(goal);
        vector<V> result;
        for (size_t i = 0; i < nodes.size();) {
            size_t j = i;
            if (!world.clearWalk(start, nodes[i], .29f))
                return {};
            while (j + 1 < nodes.size() && j - i < 12 && world.clearWalk(start, nodes[j + 1], .31f))
                ++j;
            start = nodes[j];
            result.push_back(start);
            i = j + 1;
        }
        return result;
    }
};

struct WalkPlan {
    vector<V> nodes;
    size_t next = 0;
    V plannedGoal{};
    float nextUpdate = 0;
    // A moving destination is refreshed at most four times per second.
    V steer(const Valley &world, const Navigation &nav, V p, V goal, float now) {
        if (world.clearWalk(p, goal, .3f)) {
            nodes.clear();
            next = 0;
            nextUpdate = 0;
            return goal;
        }
        if (now >= nextUpdate &&
            (next >= nodes.size() || dist(plannedGoal, goal) > .9f || !world.clearWalk(p, nodes[next], .28f))) {
            plannedGoal = goal;
            nodes = nav.find(world, p, goal);
            next = 0;
            nextUpdate = now + .25f;
        }
        while (next < nodes.size() && dist(p, nodes[next]) < .16f)
            ++next;
        return next < nodes.size() ? nodes[next] : p;
    }
};
