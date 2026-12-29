// The central landing at site 10 is also the fast travel point. Preserve the
// original plateau and soften only the approach out to the existing south road.
void paveCapital() {
    V center = sites[10].p;
    int cx = int((center.x + edge) / 4), cz = int((center.z + edge) / 4);
    for (int j = -17; j <= 12; j++)
        for (int i = -13; i <= 13; i++) {
            float x = float(i * 4), z = float(j * 4);
            auto &v = cells[(cz + j) * columns + cx + i];
            float circle = hypotf(x, z);
            float road = smooth((10.f - abs(x)) / 5.f) * smooth((z + 67) / 12.f) * smooth((-z + 3) / 7.f);
            float pad = smooth((23 - circle) / 6.f);
            v.path = max(v.path, uint8_t(round(255 * max(pad, road))));
            float courtyard = smooth((49 - circle) / 12.f);
            v.y = int16_t(round(lerp(v.y / 16.f, center.y, courtyard) * 16));
        }
}
void capitalQuarter() {
    V center = sites[10].p;
    // Keep the southern avenue and both sides of the gate open, including at glider height.
    erase_if(ruins, [&](const Prop &v) {
        V d = v.p - center;
        string_view tag = v.key;
        return tag != "gWaystone" && tag != "windWheel" &&
               (flat(d).length() < 46 + v.radius ||
                (d.z < 0 && d.z > -76 - v.radius && abs(d.x) < 21 + v.radius));
    });
    auto place = [&](const char *key, float x, float z, float scale, float angle, float radius, float ht) {
        auto q = ground(center.x + x, center.z + z);
        ruins.push_back({q, scale, angle, scale * radius, scale * ht, key, {1, 1, 1}});
    };
    place("gGate", 0, -24, 1, 0, 0, 19);
    place("gCourt", 0, 0, 1, 0, 0, .075f);
    for (float side : {-1.f, 1.f}) {
        float turn = -side * pi * .5f;
        place(side < 0 ? "gSpire0" : "gSpire1", side * 29, 2, 1.49f, turn, 5.12f, 35);
        place(side < 0 ? "gHouse2" : "gHouse1", side * 19, -11, 1.086f, turn, 4.15f, 9);
        place(side < 0 ? "gHouse0" : "gHouse2", side * 17, 14, 1.17f, turn, 4.15f, 9);
        place("gSpire2", side * 13, 32, 1.02f, pi, 4.64f, 37);
        place("gBloom", side * 20, -27, 1.42f, turn, .62f, 8);
        place("gBloom", side * 11.5f, -36, 1.18f, turn, .62f, 8);
        place("gBloom", side * 17, 3, 1.21f, turn, .62f, 8);
        place("gBloom", side * 9, 19, .93f, turn, .62f, 8);
        place("gBanner", side * 7.1f, -32, 1.16f, pi, .35f, 7.3f);
        place("gBanner", side * 9.6f, -13, 1.048f, pi, .35f, 7.3f);
        for (float z : {-40.f, -30.f, -17.f, 14.f})
            place("gLamp", side * (z == -40 ? 8.3f : 6.25f), z, 1.12f, 0, .43f, 4.33f);
    }
}
static bool gateBlock(V q, float clearance) {
    if (q.y < -4 || q.y > 18.93f)
        return false;
    bool brace = abs(q.x) > 5.12f - clearance && q.y > 6.24f;
    bool overhead = (q.y > 8.56f || brace) && abs(q.x) < 14.67f + clearance &&
                    abs(q.z) < (q.y > 10.2f ? 4.44f : 1.78f) + clearance;
    return overhead || (sq(abs(q.x) - 9) + sq(q.z) < sq(2.13f + clearance) && q.y < 10.3f);
}
static V gateSlide(V q) {
    if (!gateBlock(q, .48f))
        return q;
    if (q.y <= 6.24f) {
        V foot{q.x < 0 ? -9.f : 9.f, q.y, 0};
        V offset = q - foot;
        return foot + (offset.length() < .0001f ? V{0, 0, -1} : offset.unit()) * 2.62f;
    }
    q.z = copysignf(q.y > 10.2f ? 4.93f : 2.63f, q.z);
    return q;
}
