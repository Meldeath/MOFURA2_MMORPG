float actorFloor(float x, float z) const {
    return g.trek.active ? max(0.f, g.continent.height(x, z)) : floorY(x, z);
}
#include "EmberWorld.inl"
#include "VanguardWorld.inl"
#include "FlotillaWorld.inl"
void rangeView(float w, float h) {
    auto &r = g.trek;
    auto &landscape = g.continent;
    auto &a = g.hero;
    V p = a.p;
    float t = g.clock;
    float battle = smooth(r.fleet.panorama);
    float angle = min(1.37f, g.pitch + battle * .24f);
    V forward = dir(g.yaw) * cos(angle) + V{0, -sin(angle), 0};
    V focus = p + V{0, g.glide ? 2.16f : g.riding ? 2.33f : 1.59f, 0};
    float orbit = g.zoom + (g.glide ? 4.15f : g.riding ? 1.95f : 0);
    // Raise the framing point as the two combatants separate, keeping both clear of the HUD.
    if (r.heart.active) {
        focus.y += min(3.3f + .18f * dist(p, upland::altar), .35f * orbit);
    }
    if (r.siege.active)
        focus.y += min(3.6f, .32f * orbit);
    if (r.fleet.aboard) {
        orbit += battle * 20;
        focus += V{0, 2.3f, 0} + dir(g.yaw) * ((.225f + .07f * battle) * orbit);
    }
    V camera = focus - forward * orbit;
    for (float u = .04f; u < 1.01f; u += .04f) {
        V v = mix(focus, camera, u);
        if (v.y < landscape.ground(v.x, v.z).y + .55f) {
            camera = focus - forward * (orbit * max(.02f, u - .044f));
            break;
        }
    }
    boom = (focus - camera).length();
    float day = r.light == 0 ? .988f : .69f;
    scene.camera(camera, focus, p, t, day, r.light == 0 ? .7f : 2.6f,
                 r.fleet.aboard ? 61.f
                 : r.inCombat() ? 69.f
                 : g.glide      ? 67.f
                                : 59.f,
                 w, h, 13400);
    scene.transit.w = -33;
    if (r.fleet.aboard) {
        const auto &s = r.fleet;
        scene.transit.w = -34;
        scene.tracks[0] = {p.x, p.z, s.course, sat(abs(s.throttle) / 26)};
        scene.tracks[1] = {s.tender.x, s.tender.z, s.bearing(),
                           s.active && !s.enemies() && !s.waiting ? .85f : 0.f};
    }
    // Grow shadow coverage with the height above the local ground.
    {
        Mofura::Renderer::CameraView light;
        V sunDir{scene.sun.x, scene.sun.y, scene.sun.z};
        float clearance = max(0.f, p.y - landscape.ground(p.x, p.z).y);
        float span = clamp(149.f + 3.66f * clearance, 149.f, 1800.f);
        V anchor = landscape.ground(p.x, p.z) + flat(forward) * (.24f * span);
        light.Position = anchor + sunDir * span * 1.42f;
        light.Target = anchor;
        light.Projection = Mofura::Renderer::CameraProjection::Orthographic;
        light.OrthographicHeight = span;
        light.NearPlane = .1f;
        light.FarPlane = span * 2.84f;
        scene.lv = light.BuildViewProjectionMatrix(1);
    }
    m.start();
    landscape.tessellate(m, p);
    auto visible = [&](V q, float rad) {
        V v = q - camera;
        float d = dot(v, forward);
        return d + rad > 0 && d * 1.85f + rad > v.length();
    };
    auto prop = [&](const upland::Land::Prop &object) {
        V center = object.p + V{0, object.height * .5f, 0};
        if (!visible(center, max(31.f * object.size, object.height)))
            return;
        if (object.radius > 0 && dist(p, object.p) < orbit + object.radius + 5) {
            V dirCamera = flat(camera - focus);
            float k = sat(dot(dirCamera, flat(object.p - focus)) / max(.001f, dot(dirCamera, dirCamera)));
            V sight = mix(focus, camera, k);
            if (k > .005f && dist(sight, object.p) < max(object.radius, 2.86f * object.size) &&
                sight.y < object.p.y + object.height)
                return;
        }
        if (string_view(object.key) == "windRuin" || string_view(object.key) == "windArc") {
            bool arch = string_view(object.key) == "windArc";
            for (float n : {0.f, .25f, .5f, .75f, 1.f}) {
                V v = point(mix(focus, camera, n) - object.p, Y(-object.yaw)) * (1 / object.size);
                if (v.y > -5 && abs(v.z) < 3.4f &&
                    (arch ? (abs(v.x) < 12 && v.y < 25 && (abs(v.x) > 6 || v.y > 12))
                          : (v.x > -3 && v.x < 15 && v.y < 11)))
                    return;
            }
        }
        string_view key = object.key;
        float reach = dist(object.p, camera);
        if ((key == "lamp" || key == "banner") && reach > 330)
            return;
        if ((key.starts_with("inn") || key == "mill" || key == "tower0") && reach > 860)
            return;
        Mat local = S(object.size) * Y(object.yaw) * T(object.p);
        if (key.starts_with("inn") || key == "mill" || key == "tower0") {
            m.draw("block", S({7.03f, 3.7f, 6.3f}) * T({0, -1.7f, 0}) * local);
            if (key == "mill") {
                Mat rotor = Z(t * .55f) * T({0, 7.6f, 4.07f}) * local;
                m.draw("sail", rotor);
                if (reach < 155) {
                    m.draw("sailTrim", rotor);
                    m.draw("millTrim", local);
                }
            } else if (key.starts_with("inn") && reach < 124) {
                m.draw("rearWork", local);
                m.draw("joinery" + string(1, key.back()), local);
                V shaft = point({2.34f, 9.91f, -1.73f}, local);
                for (int k = 0; k < 9; k++) {
                    float u = fmodf(t * .22f + k / 9.f, 1.f);
                    m.draw("fxmist", S(.66f + u) * T(shaft + V{u * 2.f, u * 5.6f, 0}), rgb(0xffffff),
                           .17f * (1 - u));
                }
            }
        }
        if (key == "lamp" && reach < 110)
            m.draw("fxmist", S(1.72f) * T(point({0, 3.16f, 0}, local)), rgb(0xffbb51), .42f);
        bool wheel = string_view(object.key) == "windWheel";
        Mat orient = wheel ? Z(t * .055f + object.yaw) * Y(object.yaw) : Y(object.yaw);
        m.draw(object.key, S(object.size) * orient * T(object.p), object.dye);
        if (wheel) {
            m.draw("windWheel", S(object.size * .61f) * Z(-t * .095f) * Y(object.yaw + .15f) * T(object.p));
            m.draw("crystal", S(V{1.47f, 5.5f, 1.47f} * object.size) * Y(t * .44f) * T(object.p),
                   rgb(0x35ffe6));
        }
    };
    for (const auto &object : landscape.ruins)
        prop(object);
    for (int k = 0; k < upland::gates; k++) {
        V q = upland::arch(k);
        if (dist(camera, q) > 2500 || !visible(q, 52))
            continue;
        bool next = r.lane != 0 && (r.lane > 0 ? r.lane - 1 : upland::gates + r.lane) == k;
        V tint = rgb(next ? 0xffdf72 : 0x73fffb);
        Mat frame = Y(pi * .5f) * T(q);
        m.draw("moonGate", S(36) * Z(t * .17f + k) * frame);
        m.draw("fxring", S(34) * X(pi * .5f) * frame, tint, .82f);
        for (int n = 0; n < 12; n++) {
            float a = n * tau / 12 + t * .17f + k;
            V v = q + V{0, sin(a) * 42, cos(a) * 42};
            m.draw("fxmist", S(next ? 7.f : 4.f) * T(v), tint, .68f);
        }
    }
    emberWorld(t, camera);
    siegeWorld(t, camera);
    // Leave a corridor around the character and thin distant woods in stable world-space cells.
    landscape.trees(p, 46, [&](auto tree) {
        float d = (tree.p - camera).length();
        if (d > 840 || !visible(tree.p, tree.height))
            return;
        if (d > 274 && tree.yaw * .057f > (840 - d) / 660)
            return;
        tree.size *= min(1.f, (840 - d) / 125);
        if (d < 79 && string_view(tree.key) == "windTree")
            tree.key = "oak0";
        prop(tree);
    });
    auto noise = upland::Land::randAt;
    for (int i = int(p.x / 73) - 18; i <= int(p.x / 73) + 18; ++i)
        for (int j = int(p.z / 73) - 18; j <= int(p.z / 73) + 18; ++j) {
            float x = (i + noise(i, j, 33)) * 73, z = (j + noise(i, j, 37)) * 73;
            V q = landscape.ground(x, z);
            if (x < -4048 || x > 12240 || abs(z) > 4048 || !visible(q, 56) || q.y < 7 || dist(p, q) < 28 ||
                landscape.nearby(q).path > 20 || dist(q, upland::altar) < 70 || upland::fortNear(q, 85) >= 0)
                continue;
            V n = landscape.normal(int((x + 4096) / 4), int((z + 4096) / 4));
            if (n.y > .84f)
                continue;
            float s = (1.06f - n.y) * 41.f;
            if (dist(p, q) < 26 + 2.3f * s)
                continue;
            if (upland::plate(q)) {
                if (n.y < .49f || dist(p, q) > 650)
                    continue;
                auto z = landscape.nearby(q).zone;
                m.draw(z >= 14 && z < 17 ? "moonBasalt" : "moonMesa",
                       S(s * .61f) * Y(noise(i, j, 6) * tau) * T(q - V{0, s * .72f, 0}));
                continue;
            }
            m.draw("windCliff",
                   S({s * 1.31f, s * .72f, s}) * Y(noise(i, j, 6) * tau) * T(q - V{0, s * .85f, 0}),
                   rgb(q.y > 617 ? 0xdbe5ff : 0xaca6a8));
        }
    if (p.y - landscape.height(p.x, p.z) < 114) {
        int x0 = int(floor(p.x)), z0 = int(floor(p.z));
        for (int x = x0 - 46; x < x0 + 46; x++)
            for (int z = z0 - 46; z < z0 + 46; z++) {
                float seed = noise(x, z, 214);
                V q = landscape.ground(x + noise(x, z, 114), z + noise(x, z, 204));
                if (!visible(q, 2) || q.y < .54f || q.y > 661 || dist(q, upland::altar) < 27 ||
                    upland::fortNear(q, 27) >= 0)
                    continue;
                auto &v = landscape.nearby(q);
                float d = (q - camera).length();
                if ((v.zone == 11 || v.zone == 13 || (v.zone >= 14 && v.zone < 17)) && seed > .044f)
                    continue;
                if (d > 46 || v.path > 95)
                    continue;
                float scale = (.51f + .94f * noise(x, z, 45)) * sat((46 - d) * .095f);
                if (seed < .016f) {
                    m.draw("windStone", S({.49f * scale, .47f * scale, .65f * scale}) * Y(14 * scale) * T(q),
                           rgb(0xc7c5c0));
                    continue;
                }
                bool flower = seed < .12f + .11f * sin(x * .56f + z * .23f);
                int variant = int(noise(x, z, 37) * 3);
                m.draw(flower ? "flower" + to_string(variant) : "grass" + to_string(variant),
                       S({1, scale, 1}) * Y(tau * seed) * T(q),
                       flower ? V{1, 1, 1} : rgb(upland::tint[v.zone]) * 1.21f);
            }
    }
    for (int k = 0; k < upland::count; k++) {
        const auto &s = landscape.sites[k];
        float d = dist(p, s.p);
        if (d > 1820)
            continue;
        bool done = r.log.found[k];
        V shade = rgb(done ? 0x76ffdb : upland::marks[s.type]);
        if (s.type < 2) {
            V high = s.p + V{0, s.type ? 11.f : 34.f, 0};
            if (!done) {
                line(high, high + V{0, 134, 0}, .76f, shade, .52f);
                m.draw("fxmist", S(7.f) * T(high), shade, .8f);
            }
            if (d < 66)
                m.draw("fxring", S(s.type ? 4.6f : 9.5f) * T(s.p + V{0, .15f, 0}), shade, .48f);
        } else if (s.type == 2 && !done && d < 390) {
            m.draw("windCache", T(s.p));
            V tip = s.p + V{0, 2.66f + .22f * sin(2.3f * t), 0};
            m.draw("crystal", S({.19f, .51f, .19f}) * Y(t) * T(tip), shade);
            m.draw("fxmist", S(1.17f) * T(tip), shade, .58f);
            line(s.p + V{0, 1, 0}, tip + V{0, 6, 0}, .063f, shade, .34f);
        } else if (s.type == 3 && !done && d < 295) {
            auto &e = g.enemies[k / 10 * 2 + k % 10 - 6];
            creature(e);
        } else if (s.type == 4 && d < 680) {
            for (int n = 0; n < 7; n++) {
                float u = fmodf(n / 7.f + t * .41f, 1.f);
                m.draw("fxring", S(3.6f + u * 2) * T(s.p + V{0, .17f + u * u * 18, 0}), shade,
                       .58f * (1 - u));
            }
            for (int n = 0; n < 36; n++) {
                float u = fmodf(n * .41f + t * .5f, 1.f);
                V q = s.p + dir(n * .95f + u * 4) * (2.8f + 2 * u) + V{0, 23 * u, 0};
                m.draw("fxball", S({.087f, .4f, .087f}) * T(q), shade, 1 - u);
            }
        }
    }
    if (r.fleet.aboard) {
        fleetWorld(t);
        return;
    }
    if (r.log.marked && !r.lane) {
        auto q = r.log.pin;
        float s = clamp(dist(p, q) / 166, 1.f, 8.f);
        line(q, q + V{0, 40 * s, 0}, .105f * s, rgb(0xffd373), .53f);
        m.draw("fxring", S(2.3f) * T(q + V{0, .14f, 0}), rgb(0xffdc85), .64f);
    }
    if (boom > .86f)
        actor(p, g.face, a.race, a.body, a.job, rgb(dyes[a.dye]), 1, g.pace, g.strideBlend, g.attack,
              g.riding, g.glide, !g.grounded, r.enemy >= 0 || r.inCombat(), -1, false, -1, true);
    if (r.hitTime > 0) {
        line(p + V{0, 1.4f, 0}, r.aim, .11f, rgb(0xffdb73), r.hitTime * 3);
        m.draw("fxmist", S(1.5f) * T(r.aim), rgb(0xffc34c), r.hitTime * 3);
    }
    if (g.glide || p.y < .09f) {
        V wing = rgb(0x6defff);
        if (!g.glide) {
            m.draw("fxring", S(1.56f) * T(p + V{0, .055f, 0}), wing, .6f);
            m.draw("fxWash", S(2) * T(p + V{0, .026f, 0}), wing, .53f);
        } else
            for (float s : {-1.f, 1.f}) {
                V a = p + dir(g.face + pi / 2) * (s * 1.83f) + V{0, 1.74f, 0};
                for (int k = 0; k < 12; k++) {
                    V b = a - dir(g.face) * .61f + V{0, .08f * sin(t * 6 + k * .54f), 0};
                    line(a, b, .031f, wing, (1 - k / 12.f) * (r.boost > 0 ? .83f : .36f));
                    a = b;
                }
            }
    }
    for (int n = 0; n < 19; n++) {
        float u = t * .25f + n * 2.84f;
        V q = p + dir(u * .24f + n * .051f) * (49 + sin(n * 2.31f) * 25) + V{0, 8 + 3 * sin(u) + n * .52f, 0};
        Mat body = S(.98f) * Y(u * .24f + n * .051f + pi / 2) * T(q);
        m.draw("swallow", body);
        for (int k = 0; k < 2; k++)
            m.draw(k ? "wing0" : "wing1", Z((k ? .56f : -.56f) * sin(t * 8 + n)) * body);
    }
}