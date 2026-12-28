#pragma once
namespace frost {
struct Chimes {
    // Threat indices are the player (0) followed by the three party members.
    bool on = false;
    array<float, 4> threat{18, 80, 17, 9};
    int locked = -1, redirected = 0, parries = 0, rescues = 0, fires = 0, healerSaves = 0;
    float provoke = 0, forced = 0, brace = 0, shieldCD = 0, rescue = 0, pulse = 0, frostClock = 0;
    bool reflected = false;
    V from{}, to{};
    static constexpr float warmth = 4.15f;
    static constexpr float slope = .76f;
    static constexpr float guardTime = 1.15f;
    static constexpr int cage = 4, healer = 1;
    void raise(int i, float value) { threat[i] = min(9999.f, threat[i] + value); }
    int leader() const {
        return forced > 0 ? 0 : int(max_element(threat.begin(), threat.end()) - threat.begin());
    }
    float peak() const { return max(1.f, *max_element(threat.begin(), threat.end())); }
    static bool blades(V delta, float yaw) {
        V d = flat(delta);
        return d.length() < 1.05f || abs(dot(d, dir(yaw))) > slope * d.length();
    }
};
} // namespace frost
