// The stem and seed head share a root, so the wind bends both pieces together.
inline void buildPlumes(Meshes &m) {
    vector<Vertex> verts;
    for (int i = 0; i < 10; i++) {
        auto hash = [&](int j) { return Land::randAt(i, 31, j); };
        float a = tau * hash(1);
        V root = dir(a) * (.48f * hash(2)) - V{0, .051f, 0};
        float h = .57f + .65f * hash(3);
        V stride = dir(a) * .19f;
        auto knot = [&](float u) { return root + V{0, h * u, 0} + stride * (u * u); };
        for (float axis : {0.f, pi * .5f}) {
            V side = dir(a + axis);
            auto span = [&](float x, float y, float w0, float w1, V low, V high, unsigned id) {
                V p = knot(x), q = knot(y), n = {0, 1, 0};
                verts.emplace_back(p - side * w0, n, low, id);
                verts.emplace_back(p + side * w0, n, low, id);
                verts.emplace_back(q - side * w1, n, high, id);
                verts.emplace_back(q - side * w1, n, high, id);
                verts.emplace_back(p + side * w0, n, low, id);
                verts.emplace_back(q + side * w1, n, high, id);
            };
            span(.0f, .72f, .009f, .006f, rgb(0x244643), rgb(0x86b291), 102);
            span(.72f, .84f, .009f, .041f, rgb(0x7c9395), rgb(0xd8e6d1), 103);
            span(.84f, 1, .041f, .001f, rgb(0xd8e6d1), rgb(0xfff8da), 103);
        }
    }
    m.add("grassSilver", verts);
}

// One turn is four equally spaced lighting keys. Only active expedition time advances.
struct SkyClock {
    static constexpr const char *names[] = {"낮", "노을", "밤", "새벽"};
    static constexpr double secondsPerKey = 240;
    double phase = 0;
    int target = 0;
    bool automatic = false, changing = false;
    void set(int key) {
        phase = target = key & 3;
        automatic = changing = false;
    }
    void cycle() {
        target = (changing ? target + 1 : int(floor(phase)) + 1) & 3;
        automatic = false;
        changing = true;
    }
    void toggle() {
        automatic = !automatic;
        changing = false;
    }
    void tick(float dt) {
        if (automatic)
            phase = fmod(phase + dt / secondsPerKey, 4.);
        else if (changing) {
            double distance = fmod(target - phase + 4., 4.);
            if (distance <= dt / 1.65)
                set(target);
            else
                phase = fmod(phase + dt / 1.65, 4.);
        }
    }
    int label() const { return changing ? target : int(phase + .5) & 3; }
    XMFLOAT4 weights() const {
        int from = int(phase);
        float fade = smooth(float(phase - from));
        float w[4]{};
        w[from] = 1 - fade;
        w[(from + 1) & 3] = fade;
        return {w[0], w[1], w[2], w[3]};
    }
};
