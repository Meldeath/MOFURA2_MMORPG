#pragma once
#include "Adventure.h"
struct View {
    Adventure &g;
    Meshes &m;
    Scene scene{};
    bool yangyang = true, fitting = false;
    float displayTime = 0, displayTurn = 0, displayDistance = 3.25f;
    void inspectPlayer() {
        fitting = yangyang = true;
        displayTime = displayTurn = 0;
        displayDistance = 3.25f;
    }
    void displayPlayer(float w, float h) {
        m.start();
        float zoom = sat((3.25f - displayDistance) / 2.31f);
        V target{0, .80f + .595f * zoom, 0};
        scene.camera(target - V{0, 0, displayDistance}, target, {}, displayTime, 1, 0, 30.f, w, h);
        scene.frame.z = -1; // Neutral inspection pass, no outdoor color grading.
        auto &s = m.posed;
        s.active = s.preview = s.studio = true;
        s.clock = displayTime;
        s.yaw = pi + pi / 9 + displayTurn;
    }
    float rotation = 0, photoFov = 54;
    bool photo = false, dressing = false, cleanPortrait = false;
    float turntable = 0, framing = 1, studioTime = 0;
    int mood = 0;
    Appearance preview;
    float time() const { return g.clock + (dressing ? studioTime : 0); }
    float boom = -1, cameraTime = -1, bossLift = 0, elevation = 0;
    V previousFocus{};
    void camera(float w, float h, bool creation) {
        creation |= dressing;
        auto &a = g.hero;
        if (!creation && g.room.inside()) {
            g.room.camera(scene, boom, g.clock, g.yaw, g.pitch, g.zoom, photoFov, w, h, photo && !g.room.playing);
            cameraTime = -1;
            previousFocus = {1000, 0, 0};
            return;
        }
        float pitch = g.raid.lobby ? .238f : g.pitch;
        V focus = a.p + V{0, (g.riding ? 2.16f : 1.26f), 0};
        V r = dir(g.yaw + pi / 2), f = dir(g.yaw);
        float elapsed = clamp(g.clock - cameraTime, 0.f, .125f);
        bool cut = creation || boom < 0 || dist(previousFocus, focus) > 3.4f || photo;
        float lift = (!creation && g.target >= 0 && g.enemies[g.target].type == 2) ? 1.24f : 0;
        if (lift > 0) {
            float alignment = dot(f, flat(g.enemies[g.target].p - a.p).unit());
            lift *= smooth((alignment - .38f) / .51f) * smooth((g.zoom - 2.7f) / 2.9f);
        }
        if (g.raid.active)
            lift = g.raid.lobby ? 1.83f : 1.51f;
        bossLift = lerp(bossLift, lift, cut ? 1.f : 1 - exp(-elapsed * 8));
        focus.y += bossLift;
        // As the camera tilts up, slide its pivot upward to preserve ground clearance.
        float lookUp = smooth((-pitch - .07f) / .39f);
        focus.y += lookUp * max(0.f, -g.zoom * sin(pitch) - .46f);
        previousFocus = focus;
        cameraTime = g.clock;
        V eye = focus - f * (g.zoom * cos(pitch)) + V{0, g.zoom * sin(pitch), 0};
        float fov = g.raid.active ? (g.raid.lobby ? 49.f : 61.f)
                     : photo ? photoFov : g.glide ? 63.f : 54.f + lookUp * 13;
        if (creation) {
            boom = -1;
            focus = land(0, 0) + V{0, 1.293f, 0};
            eye = focus + V{0, .296f, -4.83f};
            fov = 41;
            if (dressing) {
                float k = stature(a.race);
                focus = land(0, 0) + V{0, .29f + 1.62f * k, 0};
                eye = focus + V{0, .094f, -1.71f} * (k * framing);
                fov = 30.f;
            }
        } else if (g.portrait()) {
            V feet = g.speakerPos();
            Look look = g.speakerLook();
            float size = look.portraitHeight() / 1.6f;
            focus = feet + V{0, look.portraitHeight() - .036f, 0};
            float gaze = heading(a.p - feet);
            float span = (2.34f - .12f * smooth(g.talkTime * .54f)) * size;
            V best{};
            float clearance = -1;
            for (float side : {.26f, -.26f, 0.f, .61f, -.61f, 1.1f, -1.1f}) {
                V ray = (dir(gaze + side) + V{0, .077f, 0}).unit();
                float free = g.world.cameraLimit(focus, ray, span);
                if (free > clearance) {
                    best = ray;
                    clearance = free;
                }
                if (free >= span - .03f)
                    break;
            }
            eye = focus + best * max(.36f, clearance);
            fov = clamp(2 * atan(.52f * size / max(.36f, clearance)) * 180 / pi -
                            1.6f * smooth(g.talkTime * .4f),
                        26.f, 68.f);
            boom = -1;
            f = flat(focus - eye).unit();
        } else {
            V backwards = (eye - focus).unit();
            float limit = g.world.cameraLimit(focus, backwards, g.zoom);
            // Ease into the shallowest clear angle. Re-test after interpolation so turns cannot pass through a
            // wall.
            float desired = 0;
            if (limit < 2.9f) {
                for (int k = 1; k <= 8; k++) {
                    float angle = lerp(pitch, 1.51f, k / 8.f);
                    V dir = V{0, sin(angle), 0} - f * cos(angle);
                    float candidate = g.world.cameraLimit(focus, dir, min(g.zoom, 3.6f));
                    if (candidate > limit + .13f)
                        desired = angle - pitch;
                    if (candidate >= min(3.18f, g.zoom) - .1f)
                        break;
                }
            }
            elevation = lerp(elevation, desired, cut ? 1.f : 1 - exp(-elapsed * (desired > elevation ? 12 : 6)));
            if (elevation > .002f) {
                float angle = min(1.51f, pitch + elevation);
                backwards = V{0, sin(angle), 0} - f * cos(angle);
                limit = g.world.cameraLimit(focus, backwards, g.zoom);
            }
            boom = cut || limit < boom ? limit : lerp(boom, limit, 1 - exp(-elapsed * 6.2f));
            eye = focus + backwards * max(.11f, boom);
            eye += r * (g.shake * .19f * sin(g.clock * 97));
        }
        float s = creation ? 0 : g.solar + remainder(pi - g.solar, tau) * g.festival.blend();
        scene.camera(eye, focus, focus + f * 11, time(), smooth(.55f + .81f * cos(s)), s, fov, w, h);
        int l = 0;
        if (g.raid.active) {
            for (int i = 0; i < 4; ++i) {
                V p = eclipse::Run::center + dir(i * pi * .5f + .63f) * 8.75f;
                scene.lights[l++] = {p.x, p.y + 2.7f, p.z, 2.54f};
            }
        }
        for (auto p : g.world.lamps)
            if (dist(p, eye) < 16 && l < 7)
                scene.lights[l++] = {p.x, p.y, p.z, 2.7f - scene.sun.w * 2.45f};
        scene.frame.z = dressing ? 3.f : creation ? 1.f : g.portrait() ? 2.f : 0.f;
        if (!creation && g.portrait()) {
            V fill = mix(focus, eye, .6f) + V{0, .78f, 0};
            scene.lights[7] = {fill.x, fill.y, fill.z, 1.26f - scene.sun.w * .65f};
        }
        if (creation)
            scene.lights[7] = {2, focus.y + 1.8f, -2, 3.8f};
    }
    bool obscuresPlayer(V feet, float height) const {
        V o = scene.pos(), d = (g.hero.p + V{0, g.riding ? 1.88f : 1.05f, 0} - o).unit();
        V center = feet + V{0, height * .55f, 0};
        float along = dot(center - o, d);
        if (along < -.6f || along >= boom - .45f)
            return false;
        V gap = o + d * along - center;
        return flat(gap).length() < .93f && abs(gap.y) < height * .76f;
    }
    void line(V a, V b, float width, V color, float alpha) {
        V d = b - a;
        m.draw("fxbar",
               S({width, width, d.length()}) * X(-atan2(d.y, flat(d).length())) * Y(heading(d)) *
                   T(mix(a, b, .5f)),
               color, alpha);
    }
    void actor(V p, float face, int race, int body, int job, V tint, float size, float walk, float moving,
               float attack, bool ride = false, bool glide = false, bool airborne = false, bool ready = false,
               int outfit = -1, bool talking = false, int steed = -1, bool player = false, int model = -1) {
        float t = time();
        bool town = outfit >= 0;
        string_view words = g.merchant ? string_view(g.contact().speech) : string_view(g.quest().line);
        SpeechPose spoken = talking && g.portrait() ? syllablePose(words, g.talkTime) : SpeechPose{};
        float phrase = talking ? smooth(g.talkTime * 5) * (.56f + .29f * sin(g.talkTime * 4.17f)) *
                                     (1 - smooth((g.talkTime - 4.75f) / 1.4f))
                               : 0;
        float beat = t + race * 1.3f + body * .41f + outfit * 1.74f;
        float stride = sin(walk) * moving;
        float age = .47f - clamp(attack, 0.f, .47f);
        float swing = smooth(age / .142f) * (1 - smooth((age - .226f) / .244f));
        float draw = smooth(age / .099f) * (1 - smooth((age - .104f) / .062f));
        int combo = player ? g.stance : 1;
        float sideCut = combo == 2 ? -1.f : combo == 3 ? 0.f : 1.f;
        float cut = smooth((age - .073f) / .212f);
        float twist = job == 0 ? sideCut * (cut - .47f) * 1.56f * swing : job == 2 ? -.65f * swing : -.35f * swing;
        float hurt = player ? smooth(g.flinch / .24f) : 0;
        float dodge = player && !ride ? sin(pi * sat(g.evade / .38f)) : 0;
        bool armed = !town && !glide && !ride && (ready || attack > .001f);
        float bob = moving * (.056f * cos(walk * 2) - .037f);
        float seat = 0;
        if (ride) {
            Mat mount = Y(face) * T(p);
            seat = 1.12f + .055f * cos(2 * walk) * moving;
            if (steed < 0)
                steed = g.hero.mount;
            m.draw("mount" + to_string(steed), T({0, seat, 0}) * mount);
            V hide = rgb(array<unsigned, 6>{0xbab7a7, 0x80412a, 0x96866b, 0xce662f, 0x4d3a45, 0xddd0ba}[steed]);
            for (float side : {-1, 1})
                for (float z : {-.59f, .62f}) {
                    float phase = walk + (side * z < 0 ? pi : 0);
                    float a = sin(phase) * moving * .62f;
                    V hip{side * .229f, seat - .026f, z};
                    V foot = point(hip + V{0, 0, -sin(a) * .92f}, mount);
                    float delta = clamp(actorFloor(foot.x, foot.z) - p.y, -.26f, .28f);
                    float lift = max(0.f, cos(phase)) * moving * .31f;
                    float h = clamp(seat - .11f - delta - lift, .49f, 1.32f);
                    float bend = acos(clamp(sqrt(h * h + sq(sin(a) * .86f)) / 1.15f, 0.f, 1.f)) * (z > 0 ? -1 : 1);
                    float rotation = atan2(sin(a) * .86f, h);
                    Mat leg = X(rotation + bend) * T(hip) * mount;
                    m.draw("haunch", leg, hide);
                    m.draw("hoof", X(-2 * bend) * T({0, -.52f, -.063f}) * leg, hide);
                }
        }
        if (!player && model >= 0) {
            float rounded = sat(spoken.roundness), wide = sat((spoken.width - .57f) * 2.3f);
            V mouth = {spoken.open * (1 - rounded) * (1 - wide), spoken.open * wide * (1 - rounded),
                       spoken.open * rounded};
            m.cast.push_back({model, p, face, t + model * .719f, walk, moving, attack, seat,
                              max(0.f, g.talkTime), ride, armed, talking, mouth});
            return;
        }
        if (player && yangyang && !dressing) {
            auto &s = m.posed;
            s.active = true;
            s.preview = scene.frame.z == 1.f;
            s.ride = ride;
            s.glide = glide;
            s.airborne = airborne;
            s.running = g.speed > 7.2f;
            s.foot = p;
            s.saddle = seat;
            s.yaw = face;
            s.clock = t;
            s.stride = walk;
            s.travel = moving;
            s.attack = attack;
            s.dodge = g.evade;
            s.hurt = g.flinch;
            s.combo = g.stance;
            s.job = job;
            s.rising = g.vertical;
            if (glide)
                m.draw("kite", X(.13f) * Y(face) * T(p + V{0, 1.92f, 0} - dir(face) * .23f), tint);
            return;
        }
        float scale = size * stature(race);
        Mat root = S(scale) * Y(face) * T(p);
        float hips = ride ? (seat + .56f) / scale : .934f + bob - dodge * .23f - hurt * .085f;
        Mat pelvis = T({0, hips, 0}) * root;
        float width = (body ? 1.16f : .96f) * (race == 2 ? 1.19f : 1);
        Mat core = S({width, 1, 1}) * Y(stride * .12f + twist) *
                   X(moving * .098f + .012f * sin(2 * t) + (glide ? .35f : 0) + dodge * .39f - hurt * .27f +
                     (combo == 3 ? .22f : .093f) * swing) *
                   pelvis;
        m.draw(town       ? "tunic" + to_string(outfit)
               : job == 1 ? "vestment"
               : job == 2 ? "jerkin"
                          : "coat",
               core, tint);
        Appearance style;
        if (player)
            style = dressing ? preview : g.hero.style;
        else if (town) {
            style.diadem = false;
            style.cut = outfit == 2 ? 2 : outfit == 0 ? 1 : 3;
            style.hair = outfit == 0 && race == 0 ? 7 : race;
            style.iris = (race + outfit + 1) % 6;
            if (outfit == 0 && race == 0)
                style.iris = 1;
        } else {
            style.iris = (race * 3 + job) % 6;
            style.cut = race == 2 ? 1 : race == 4 ? 2 : 0;
        }
        int expression = player && (dressing || photo) ? mood : 0;
        FacePose pose = facePose(beat, expression, hurt, ready && !dressing && !talking ? .53f : 0, spoken);
        if (talking && g.portrait()) {
            float off = remainder(heading(scene.pos() - p) - face, tau);
            pose.x += .226f * clamp(off, -.59f, .59f);
            pose.y += .045f;
            pose.smile += g.merchant ? .22f : -.11f;
        }
        float tilt = expression == 1 ? -.113f : 0;
        Mat head = Z(tilt + .032f * sin(beat * 1.12f)) *
                   X(.019f * sin(beat * 1.45f) + phrase * .073f * sin(beat * 5.23f) + .024f * spoken.open) *
                   Y(-.12f * stride + .071f * sin(beat) + phrase * .096f - twist * .78f) *
                   S({lerp(1 / width, 1.f, .21f), 1, 1}) * T({0, .709f + .005f * sin(beat * 2), .009f}) * core;
        V hair = rgb(hairTones[style.color(race)]);
        m.draw("visage" + to_string(race), head, hair);
        m.draw("scalp", head, hair);
        m.draw("cut" + to_string(style.cut), head, hair);
        if (style.cut == 0) {
            float sway = .093f * sin(beat * 2.45f) + .14f * stride + .24f * twist;
            m.draw("tress",
                   X(.48f + moving * .156f + glide * .21f + .053f * sin(beat * 2.93f)) * Z(sway) *
                       T({0, .091f, -.192f}) * head,
                   hair);
        }
        if (style.diadem)
            m.draw("diadem", head);
        if ((scene.pos() - p).length() < 24.f) {
            m.draw("gaze", head, V{pose.x, pose.y, float(style.iris)}, pose.eyes);
            m.draw("speech", head, V{pose.mouth.width, pose.mouth.roundness, pose.smile}, pose.mouth.open);
            for (int j = 0; j < 2; j++) {
                float s = j ? 1.f : -1.f;
                m.draw("arch" + to_string(j),
                       Z(pose.tilt * s) * T({s * .06f, .056f + pose.brow, .142f + .0006f * pose.tilt}) * head,
                       hair * .37f + rgb(0x200d13));
            }
        }
        if (town && outfit != 1)
            m.draw(outfit == 0 ? "straw" : "beret",
                   S(outfit == 0 ? 1.12f : 1.027f) * T({0, outfit == 0 ? .029f : .027f, 0}) * head, tint);
        if (!town && job != 2)
            m.draw("cape",
                   S({job == 1 ? .87f : 1.f, job == 1 ? 1.28f : 1.f, 1}) *
                       X((ride    ? .62f
                          : glide ? .83f
                                  : .08f) +
                         .36f * moving + .06f * sin(3 * t) + dodge * .56f + swing * .16f) *
                       T({0, .46f, -.016f}) * core,
                   tint);
        if (!town && job == 2 && !dressing)
            m.draw("quiver", Z(-.45f) * T({.034f, .221f, -.264f}) * core, tint);
        if (glide)
            m.draw("kite", X(.13f) * T({0, .685f, -.15f}) * core, tint);
        for (float s : {-1, 1}) {
            float hip = -1.29f, knee = 1.62f, ankle = .08f;
            if (glide || airborne && !ride) {
                hip = glide ? .18f + s * .16f + .064f * sin(3 * t + s) : -.37f + s * .32f;
                knee = glide ? .56f - s * .17f : .93f + s * .29f;
                ankle = .38f;
            } else if (!ride) {
                // Solve the thigh and shin to a terrain sample, keeping the sole horizontal during stance.
                constexpr float upper = .457f, lower = .411f;
                float forward = -s * stride * .394f;
                float lift = sat(-s * cos(walk)) * moving;
                V foot = point({s * (.131f * width + .06f), 0, forward}, root);
                float terrain = g.room.inside() || dressing
                                    ? 0
                                    : clamp((actorFloor(foot.x, foot.z) - actorFloor(p.x, p.z)) / scale, -.12f, .17f);
                float height = hips - .092f - terrain - .225f * lift;
                float reach = clamp(sqrt(sq(height) + sq(forward)), .28f, upper + lower - .001f);
                knee = acos(clamp((sq(reach) - sq(upper) - sq(lower)) / (2 * upper * lower), -1.f, 1.f));
                hip = -atan2(forward, height) - atan2(lower * sin(knee), upper + lower * cos(knee));
                ankle = -hip - knee + .39f * lift;
            }
            Mat thigh = X(hip) * Z(s * (ride ? .78f : .071f)) * T({s * .131f * width, 0, 0}) * pelvis;
            m.draw("leg", thigh);
            Mat shin = X(knee) * T({0, -.457f, 0}) * thigh;
            m.draw(town || job == 0 ? "boot" : job == 1 ? "greave0" : "greave1", shin, tint);
            m.draw("sabatons", X(ankle) * T({0, -.411f, 0}) * shin);
            float up = glide ? -1.76f : ride ? -.71f : .116f - s * stride * .58f;
            if (s > 0 && !glide)
                up -= swing * (job == 0 ? 1.68f : job == 1 ? 1.11f : 1.46f);
            if (s < 0 && job == 2 && !glide)
                up -= swing * .84f;
            float gesture = phrase * (s > 0 ? 1 : .34f);
            Mat arm = X(up - .57f * gesture) * Z(s * (glide ? .71f : .156f + swing * .19f + .38f * gesture)) *
                      T({s * .305f, .395f, 0}) * core;
            string sleeve = town ? "sleeve" : job == 1 ? "mantle" : job == 2 ? "rangerArm" : "arm";
            string glove = town ? "mitten" : job == 1 ? "cuff" : job == 2 ? "bracer" : "glove";
            Mat hand = X(-.279f - .36f * moving - (s < 0 && job == 2 ? 1.44f : .49f) * swing - 1.46f * gesture) *
                       T({0, -.328f, 0}) * arm;
            if (armed && job == 2) {
                // Solve shoulder, elbow and hand to keep the string at the fingers during the draw.
                float aim = smooth(age / .076f) * (1 - smooth((age - .218f) / .213f));
                V shoulder = point({s * .305f, .395f, 0}, core);
                V grip = mix(V{.43f, 1.04f, .32f}, V{.137f, 1.382f, .661f}, aim);
                V nock = grip - V{0, 0, .171f + .41f * draw};
                V target = s > 0 ? grip : mix(V{-.344f, .881f, .22f}, nock, aim);
                V delta = point(target, root) - shoulder;
                V axis = delta.unit();
                float length = clamp(delta.length() / scale, .08f, .687f);
                float h = (sq(.328f) - sq(.36f) + sq(length)) / (2 * length);
                V bend = dir(face + pi * .5f) * s + V{0, -1 + aim * .91f, 0};
                V elbow = shoulder +
                          (axis * h + (bend - axis * dot(bend, axis)).unit() * sqrt(max(0.f, sq(.328f) - h * h))) *
                              scale;
                auto bone = [&](V a, V b) {
                    V d = b - a;
                    return S(scale) * X(-atan2(flat(d).length(), -d.y)) * Y(heading(d)) * T(a);
                };
                arm = bone(shoulder, elbow);
                hand = bone(elbow, shoulder + axis * (length * scale));
                if (s > 0) {
                    Mat bow = T(grip) * root;
                    m.draw("relic2", bow);
                    for (float k : {-1, 1})
                        line(point({0, k * .818f, -.17f}, bow), point(nock, root), .009f, rgb(0xffdfa5), .88f);
                    if (age < .11f && attack > 0)
                        m.draw("arrow", T(nock + V{0, 0, .91f}) * root);
                }
            }
            bool greeting = s > 0 && expression == 1 && !ride && !glide && !airborne && !armed && hurt < .1f;
            if (greeting) {
                // Position the elbow relative to the upper body. The glove has a local upward axis.
                arm = X(-.93f) * Z(.471f) * T({.305f, .395f, 0}) * core;
                V elbow = point({0, -.328f, 0}, arm);
                hand = X(.099f) * Y(.238f) * Z(.174f + .198f * sin(t * 4.54f)) * Y(face) * T(elbow);
            }
            m.draw(sleeve, arm, tint);
            if (greeting)
                m.draw("salute", S(scale) * hand, rgb(job == 0 ? 0x364974 : job == 1 ? 0x563471 : 0x7c4529));
            else
                m.draw(glove, hand);
            if (!town && !glide && s < 0) {
                V wrist = point({0, -.27f, .038f}, hand);
                if (job == 0) {
                    Mat shield =
                        S(scale * .82f) * Y(face - .86f + swing * .56f) * T(wrist + dir(face - 1.16f) * .10f);
                    m.draw("aegis", shield, tint);
                } else if (job == 1 && armed) {
                    V book = point({-.51f, 1.22f + .089f * sin(t * 4) + swing * .19f, .357f}, root);
                    m.draw("codex", S(scale) * X(.35f) * Y(face + .39f) * T(book));
                    m.draw("fxmist", S(.328f) * T(book + V{0, .065f, 0}), rgb(0x7debff), .21f + .48f * swing);
                }
            }
            if (s > 0 && !glide && !town && !dressing) {
                if (armed && job == 2)
                    continue;
                Mat weapon;
                weapon = Z(-.59f) * X(.08f) * T({-.24f, -.114f, -.337f}) * core;
                if (armed && job == 0) {
                    float sweep = sideCut * (1 - 2 * cut) * 1.57f * swing;
                    float pitch =
                        combo == 3 ? lerp(.54f, -.42f + 3.1f * cut, swing) : .54f + (.77f + cut * .54f) * swing;
                    weapon = S(scale) * Z(-.77f * (1 - swing)) * X(pitch) * Y(face + sweep) *
                             T(point({0, -.36f, 0}, hand));
                    if (attack > .17f && age > .087f) {
                        V tip = point({0, 1.45f, 0}, weapon);
                        m.draw("fxmist", S(.36f) * T(tip), rgb(0xffcc63), .62f);
                    }
                } else if (armed)
                    weapon = S(scale) *
                             X(job == 0   ? .46f + swing * 1.27f
                               : job == 1 ? .24f + swing * .37f
                                          : .13f) *
                             Z(job == 0 ? -.88f + swing * 1.53f : -.3f + swing * .25f) * Y(face) *
                             T(point({0, -.36f, 0}, hand));
                m.draw("relic" + to_string(job), weapon);
                if (job == 2)
                    line(point({0, -.818f, -.17f}, weapon), point({0, .818f, -.17f}, weapon), .008f, rgb(0xffe6a4),
                         .81f);
                if (job == 1 && armed) {
                    V focus = point({0, 1.22f, 0}, weapon);
                    m.draw("fxmist", S(.32f + swing * .29f) * T(focus), rgb(0x77ddff), .47f + swing * .41f);
                }
            }
        }
    }
    void creature(const Enemy &e) {
        float t = g.clock;
        float step = sin(e.pace) * e.motion;
        float stagger = max(0.f, e.hit);
        float impact = e.recoil > 0 ? sin(pi * e.recoil / .48f) : 0;
        Mat base = Y(e.yaw) * T(e.p);
        if (e.type != 2) {
            float wind = e.wind <= 0 ? 0 : smooth((.56f - e.wind) * 3.9f);
            Mat body =
                T({0, -.58f, 0}) * X(stagger * .85f + impact * .23f + wind * .21f) *
                T({0, .58f + abs(step) * .052f - .118f * wind, impact * .41f - wind * .14f - stagger * .48f}) *
                base;
            m.draw("boar" + to_string(e.type), body);
            for (float s : {-1, 1})
                for (float z : {-.41f, .37f}) {
                    float phase = e.pace + (s * z < 0 ? pi : 0);
                    float lift = max(0.f, cos(phase)) * .16f * e.motion;
                    m.draw("trotter", X(sin(phase) * e.motion * .71f) * T({s * .31f, .51f + lift, z}) * base);
                }
            if (e.wind > 0) {
                V hue = rgb(e.wind <= .22f ? 0xffac37 : 0xff5032);
                V center = e.p + V{0, .133f, 0};
                for (int j = 0; j < 36; j++) {
                    V a = center + dir(e.yaw + j * tau / 36) * e.blast();
                    V b = center + dir(e.yaw + (j + 1) * tau / 36) * e.blast();
                    a.y = actorFloor(a.x, a.z) + .13f;
                    b.y = actorFloor(b.x, b.z) + .13f;
                    line(a, b, .035f, hue, j < 6 || j >= 30 ? .74f : .37f);
                }
                m.draw("fxmist", S(.55f) * T(point({0, .82f, .84f}, body)), hue, .53f);
            }
            if (e.chill > 0) {
                float fade = min(1.f, e.chill * 2);
                m.draw("fxring", S(1.08f) * T(e.p + V{0, .14f, 0}), rgb(0x43bdff), fade);
                for (int j = 0; j < 9; j++)
                    m.draw("crystal",
                           S({.16f, .49f, .16f}) * Z(.3f) * T(e.p + dir(tau * j / 9) * .82f + V{0, .25f, 0}),
                           rgb(0x6ecfff) * fade);
            }
            return;
        }
        base = S(1.12f) * base;
        float anticipation = g.raid.active && g.raid.wind > 0 ? 1 - g.raid.wind / g.raid.total :
                             e.wind > 0 ? 1 - e.wind / 1.26f : 0;
        float raise = smooth(anticipation * 2.8f) * (1 - smooth((anticipation - .81f) * 5.26f));
        float torso = .012f * sin(3 * t) - .23f * raise + .41f * impact - .28f * stagger;
        Mat spine = T({0, -1.69f, 0}) * X(torso) * Y(step * .095f) *
                    T({0, 1.69f + .09f * abs(step) - .34f * impact, 0}) * base;
        m.draw("warden", spine);
        for (int j = 0; j < 2; j++) {
            float s = j * 2.f - 1;
            V socket{s * 1.14f, 2.965f, 0};
            float a = -raise * 2.44f + .33f * s * step - .8f * impact;
            Mat shoulder = T(socket * -1) * X(a) * Z(s * .24f * raise) * T(socket) * spine;
            m.draw(j ? "sentinelArm1" : "sentinelArm0", shoulder);
            V knee{s * .45f, 1.65f, 0};
            float lift = e.motion * max(0.f, s * cos(e.pace)) * .31f;
            m.draw(j ? "sentinelLeg1" : "sentinelLeg0",
                   T(knee * -1) * X(-s * step * .36f) * T(knee + V{0, lift, 0}) * base);
            if (raise > 0 || e.enraged())
                m.draw("fxmist", S(1.51f) * T(point({s * 1.8f, 1.29f, .93f}, shoulder)), rgb(0xff5b21),
                       .24f + raise * .46f);
        }
        V heart = point({0, 2.56f, .97f}, spine);
        m.draw("fxmist", S(1.55f + .53f * raise) * T(heart), rgb(e.enraged() ? 0xff4119 : 0xffa629),
               .32f + raise * .55f);
        if (e.wind > 0) {
            V hue = rgb(e.comet ? 0xff47cb : 0xff4623);
            V center = e.strike + V{0, .14f, 0};
            for (int k = 0; k < 3; k++)
                m.draw("fxring",
                       S(e.blast() * (k == 0   ? 1
                                      : k == 1 ? .92f
                                               : anticipation)) *
                           T(center),
                       hue, k == 0 ? 1 : .64f);
            for (int k = 0; k < 32; k++) {
                float a = t * .62f + k * tau / 32;
                V p = center + dir(a) * e.blast() * .96f;
                float altitude = .22f + anticipation * .63f;
                m.draw("fxbar", S({.04f, altitude, .04f}) * T(p + V{0, altitude * .5f, 0}), hue, .36f);
                m.draw("fxmist", S(.58f) * T(p), hue, .47f);
            }
            if (e.comet) {
                float y = (1 - sq(anticipation)) * 10.5f;
                V q = center + V{0, y, 0};
                m.draw("crystal", S({1.4f, 2.44f, 1.4f}) * Y(t * 6) * T(q), hue);
                m.draw("fxmist", S(2.52f) * T(q), hue, .81f);
                line(center, q, .074f, hue, .6f);
            }
        }
    }
    void resident(V p, Look look, bool speaking, float yaw, float pace = 0, float motion = 0) {
        if (!speaking && (dist(p, scene.pos()) < 1.5f || (!g.portrait() && obscuresPlayer(p, 2)) ||
                          (g.portrait() && dist(p, g.speakerPos()) < 4)))
            return;
        actor(p, yaw, look.race, look.body, look.job, rgb(look.dye), look.scale, pace, motion, 0, false,
              false, false, false, look.outfit, speaking, -1, false, look.model);
    }
    void trace(const Adventure::Strike &shot, V caster) {
        if (shot.foe < 0)
            return;
        const auto &target = g.enemies[shot.foe];
        V hit = target.p + V{0, target.type == 2 ? 2.61f : .85f, 0};
        V hue = shot.link == 3 ? rgb(0xffeba0) : shot.hue;
        if (shot.charging) {
            for (int j = -1; j <= 1; j++) {
                V d = V{0, .87f + j * .36f, 0};
                line(shot.source + d, caster + d, .048f, hue, .69f);
            }
        }
        if (!shot.launched)
            return;
        float u = sat((shot.age() - shot.release()) / (shot.duration - shot.release()));
        if (shot.job == 0) {
            float yaw = heading(hit - caster);
            V prev;
            for (int j = 0; j <= 18; j++) {
                float k = u - j * .035f;
                if (k < 0)
                    break;
                float angle = (1 - k) * 1.56f * (shot.link == 2 ? -1 : 1);
                V p = caster + V{0, 1.09f + .68f * (1 - k), 0} + dir(yaw + angle) * 2.02f;
                if (shot.link == 3)
                    p = caster + V{0, 1.2f + 1.54f * cos(k * 1.56f), 0} + dir(yaw) * 2.14f * sin(k * 1.56f);
                if (j)
                    line(prev, p, .115f - .005f * j, hue, .94f - .047f * j);
                prev = p;
            }
        } else {
            V from = shot.origin();
            V forward = hit - from;
            auto arc = [&](float t) {
                return mix(from, hit, t) + V{0, 4 * t * (1 - t) * min(.86f, forward.length() * .038f), 0};
            };
            V p = arc(u);
            if (shot.job == 2) {
                V d = (arc(min(1.f, u + .01f)) - arc(max(0.f, u - .01f))).unit();
                m.draw("arrow", X(-atan2(d.y, flat(d).length())) * Y(heading(d)) * T(p));
            } else
                m.draw("fxball", S(.149f) * T(p), hue, .95f);
            m.draw("fxmist", S(shot.job == 2 ? .37f : .69f) * T(p), hue, .66f);
            for (int j = 0; j < 12; j++) {
                float l = u - .023f * j;
                if (l <= 0)
                    break;
                line(arc(l), arc(max(0.f, l - .024f)), (.062f - .0043f * j) * (shot.job == 2 ? .6f : 1.f), hue,
                     .78f - j * .058f);
            }
        }
    }
    void cetacean(V p, float angle, float scale) {
        float t = g.clock;
        Mat body = S(scale) * X(.127f * sin(t * 3.4f)) * Z(.17f * sin(2.3f * t)) * Y(angle) * T(p);
        m.draw("whale", body);
        for (float s : {-1.f, 1.f})
            m.draw("flipper",
                   S({s, 1, 1}) * Z(s * (.57f * sin(t * 3.43f) - .26f)) * T({s * .217f, -.051f, .056f}) * body);
        m.draw("fxmist", S(.36f * scale) * T(point({0, .42f, .12f}, body)), rgb(0xa1eaff), .3f);
        for (int i = 0; i < 17; i++) {
            float f = fmodf(i * .173f + t * .64f, 1.f);
            V b = {.29f * f * sin(i * 3.31f), sin(4.7f * f + 2 * t) * .091f + .29f * f, -.61f - 1.09f * f};
            m.draw("fxball", S(.028f * (1 - f) * scale) * T(point(b, body)), rgb(i % 2 ? 0x7bddff : 0xffca63),
                   .94f - f * .78f);
        }
    }
    void interior() {
        auto &a = g.hero;
        auto &r = g.room;
        float t = g.clock;
        r.shell(m, t, a.song == 2);
        if (r.inn()) {
            for (int j = 0; j < 4; j++) {
                V p = Halls::patron(j);
                if (dist(scene.pos(), p) < 1.17f)
                    continue;
                constexpr Look locals[] = {{4, 0, 0, 0x226870, 2},
                                           {0, 1, 1, 0xad4839, 0},
                                           {2, 0, 1, 0x534378, 1},
                                           {1, 0, 1, 0xbd813a, 0}};
                auto who = locals[j];
                who.model = array<int, 4>{10, 16, 6, 19}[j];
                bool speaks = j < 2 && r.listening();
                if (j > 0 && g.alliesCount() >= j)
                    who = questLook(array<int, 4>{0, 2, 6, 7}[j]);
                resident(p, who, speaks,
                         dist(p, r.at) < 3.2f ? heading(r.at - p)
                                              : heading(V{0, 0, 3.5f} - p) + .13f * sin(t + j));
            }
            if (r.listening()) {
                for (int i = 0; i < r.next; i++) {
                    float u = r.music - pulse * i;
                    if (u < 1.4f) {
                        V p = {sin(u * 3 + i) * .44f, 1.54f + 1.28f * u, 6.96f};
                        m.draw("crystal", S({.182f, .294f, .182f}) * Y(t * 3) * T(p), rgb(tones[melody[i] - 1]));
                        m.draw("fxmist", S(.54f) * T(p), rgb(tones[melody[i] - 1]), .47f);
                    }
                }
            }
        }
        if (boom > .86f && !r.playing)
            actor(r.at, r.turn, a.race, a.body, a.job, rgb(dyes[a.dye]), 1, r.phase, r.stride, 0, false, false,
                  false, false, -1, false, -1, true);
        if (a.whale && !r.playing) {
            if (r.wake > 0) {
                float u = 6.3f - r.wake;
                V p = mix({0, 3.79f, 4.19f}, r.at + V{1.27f, 2.34f, .68f}, smooth(u / 2.73f));
                p += V{.68f * sin(u * 2.5f), .35f * sin(u * 3), 0};
                cetacean(p, pi + .88f + .29f * sin(t * 2), .7f + .43f * smooth(u * .85f));
            } else {
                V p = r.at + dir(g.yaw + 1.45f) * 1.24f + V{0, 1.83f + .14f * sin(t * 2), 0};
                if (r.clear(p, .15f))
                    cetacean(p, g.yaw + .56f * sin(1.2f * t), .69f);
            }
        }
    }
#include "SanctumWorld.inl"
#include "BelfryWorld.inl"
#include "HighlandWorld.inl"
    void submit(bool creation) {
        creation |= dressing;
        auto &a = g.hero;
        float t = time();
        m.start();
        if (!creation && g.room.inside()) {
            interior();
            return;
        }
        if (g.raid.active) {
            m.draw("mountains", S(1));
            if (g.raid.frost.on)
                belfryWorld();
            else
                sanctumWorld();
        } else
            g.world.submit(m, scene, t, nullptr, 0, a.quest);
        if (!creation && !g.trial.active) {
            for (auto h : {Hall::Inn, Hall::Observatory}) {
                V p = entrance(h);
                if (dist(p, a.p) > 36 || g.portrait())
                    continue;
                V col = rgb(0xbba3ff);
                m.draw("fxring", S(1.03f) * T(p + V{0, .098f, 0}), col, .63f);
                V marker = p + V{0, 2.44f + .13f * sin(t * 2), 0};
                // Retract markers between the player and the camera as the player leaves a doorway.
                float behind = dot(flat(p - a.p), flat(scene.forward()).unit());
                float scale =
                    smooth((behind + .94f) / .96f) * smooth(((marker - scene.pos()).length() - 1.6f) / 1.6f);
                if (scale > .02f)
                    m.draw("crystal", S(V{.246f, .488f, .246f} * scale) * Y(t * 1.35f) * T(marker), col);
            }
            if (a.whale && g.rest <= 0 && !g.portrait() && boom > 2.16f) {
                V p = a.p + dir(g.yaw + 1.83f + .24f * sin(.73f * t)) * 1.48f +
                      V{0, (g.riding ? 2.57f : 1.94f) + .21f * sin(t * 2.4f), 0};
                if (!g.world.blocked(p, .48f))
                    cetacean(p, g.yaw + (!g.running ? 1.2f + .62f * sin(t * .72f) : .12f * sin(t * 3)), .76f);
            }
        }
        if (!creation)
            g.festival.submit(m, scene);
        for (int i = 0; i < 14 && scene.sun.w > .22f; i++) {
            float phase = t * (i < 7 ? .32f : .24f) + i * .11f + 2.14f * (i / 7);
            float radius = (i < 7 ? 17.f : 25.f) + 1.35f * (i % 4);
            V center = i < 7 ? V{0, 16, 19} : V{22, 23, 61};
            V p = center + dir(phase) * radius + V{0, 1.18f * sin(phase * 2 + i) + i % 3 * .83f, 0};
            Mat body = S(.67f) * Z(.32f) * Y(phase + pi * .5f) * T(p);
            m.draw("swallow", body);
            float flap = sin(t * 16 + i) * smooth(.36f + sin(phase * 3 + i * .4f)) * .75f;
            m.draw("wing0", Z(-flap) * body);
            m.draw("wing1", Z(flap) * body);
        }
        if (creation) {
            m.draw("plinth", T(land(0, 0) + V{0, .21f, 0}));
            if (a.whale && !dressing)
                cetacean(land(0, 0) + V{1.003f + .072f * sin(.97f * t), 1.98f + .064f * sin(2.1f * t), .112f},
                         -2.19f + .14f * sin(t), .51f);
            actor(land(0, 0) + V{0, .29f, 0},
                  dressing ? pi + turntable : pi + (yangyang ? pi / 9 : -.32f) + rotation, a.race, a.body,
                  a.job, rgb(dyes[a.dye]), 1, 0, 0, 0, false, false, false, !dressing, -1, false, -1, true);
            for (int i = 0; i < 3; i++)
                m.draw("fxring", S(.83f + .14f * i) * T(land(0, 0) + V{0, .293f, 0}), rgb(0xffd779), .5f);
        } else {
            if (boom > .8f)
                actor(a.p, g.face, a.race, a.body, a.job, rgb(dyes[a.dye]), 1, g.pace, g.strideBlend, g.attack,
                      g.riding, g.glide, !g.grounded, g.rest > 0 || g.target >= 0, -1, false, -1, true);
            for (int k = 0; !g.portrait() && k < g.alliesCount(); k++) {
                auto &f = g.party[k];
                if (dist(f.p, scene.pos()) < (f.mounted ? 2.15f : 1.25f) ||
                    obscuresPlayer(f.p, f.mounted ? 2.8f : 2.f))
                    continue;
                if (f.hp <= 0) {
                    m.draw("crystal", S({.23f, .77f, .23f}) * Y(t) * T(f.p + V{0, .75f, 0}), rgb(0x67ebff));
                    continue;
                }
                actor(f.p, f.yaw, (k + 2) % 5, k == 0, k, rgb(dyes[k + 1]), .95f, f.pace, f.stride, f.atk,
                      f.mounted, false, false, g.rest > 0, -1, false, (a.mount + k + 1) % 6, false, k);
            }
            for (int i = 0; i < int(quests.size()); i++) {
                auto &q = quests[i];
                if (dist(q.pos, a.p) > 75)
                    continue;
                if (q.kind == Talk && !(i == 2 && a.quest > 2 || i == 6 && a.quest > 6 || i == 7 && a.quest > 7)) {
                    resident(q.pos, questLook(i), g.portrait() && !g.merchant && i == a.quest,
                             heading(a.p - q.pos));
                }
                if (!g.portrait() && i == a.quest && i != 8 && q.kind != Boss && q.kind != Hunt) {
                    V p = q.pos + V{0, .14f, 0};
                    V col = rgb(q.kind == Talk ? 0xffc545 : 0x48ebff);
                    float radius = q.kind == Talk ? 1.09f : 1.7f;
                    m.draw("fxring", S(radius) * T(p), col, .69f);
                    m.draw("fxring", S(radius * .84f) * T(p), col, .28f);
                    m.draw("crystal",
                           S({.29f, .57f, .29f}) * Y(t * 2) *
                               T(q.pos + V{0, (q.kind == Talk ? 2.94f : 1.32f) + sin(t * 3) * .11f, 0}),
                           col);
                    if (q.kind != Talk) {
                        for (int k = 0; k < 21; k++) {
                            float v = fmodf(k * .762f + t * .44f, 1.f);
                            m.draw("fxball", S(.06f * (1 - v)) * T(p + dir(k * 2.4f + t) * v + V{0, v * 3, 0}),
                                   col, .87f);
                        }
                    }
                }
            }
            for (auto &w : g.town.people)
                if (dist(w.p, a.p) < 41)
                    resident(w.p, w.look, false, w.yaw, w.pace, w.blend);
            for (int i = 0; i < int(contacts.size()); i++) {
                auto &c = contacts[i];
                if (dist(c.p, a.p) > 48)
                    continue;
                resident(c.p, c.look, g.portrait() && g.merchant && i == a.delivery, heading(a.p - c.p));
                if (i == a.delivery && !g.portrait()) {
                    V p = c.p + V{0, 2.46f + .087f * sin(t * 2.4f), 0};
                    m.draw("crystal", S({.18f, .37f, .18f}) * Y(t * 2) * T(p), rgb(0x46f7ad));
                    m.draw("fxmist", S(.43f) * T(p), rgb(0x43ffb2), .57f);
                }
            }
            for (auto &e : g.enemies) {
                if (!g.visible(e) || e.hp <= 0 || dist(e.p, a.p) > 65)
                    continue;
                if (e.type != 3 && !g.raid.frost.on)
                    creature(e);
                if (e.hit > 0)
                    m.draw("fxmist", S(1.63f) * T(e.p + V{0, 1, 0}), rgb(0xff8141), e.hit);
            }
            if (!g.raid.active && dist(a.p, {72, 0, 69}) < 38) {
                for (int k = 0; k < 3; k++)
                    m.draw("fxring", S(10.5f - .33f * k) * T({72, 8.492f, 69}), rgb(0xffb65d),
                           .18f + .08f * sin(t));
            }
            if (g.target >= 0)
                m.draw("fxring", S(1.34f) * T(g.enemies[g.target].p + V{0, .12f, 0}), rgb(0xff7431), .81f);
            trace(g.strike, g.hero.p);
            for (int k = 0; k < g.alliesCount(); k++)
                trace(g.support[k], g.party[k].p);
            for (auto &e : g.effects) {
                float f = e.elapsed / e.duration;
                if (e.type == 12) {
                    float energy = sq(1 - f);
                    V last = e.p;
                    for (int k = 1; k <= 14; ++k) {
                        float a = k / 14.f;
                        float seed = k * 13.37f + floor(10 * f) * 2.12f;
                        V p = mix(e.p, e.q, a) + V{sin(seed), cos(seed * 1.9f), sin(seed * 3.8f)} *
                                                     (.32f * sin(pi * a));
                        line(last, p, .108f, e.color, .43f * energy);
                        line(last, p, .034f, rgb(0xffffff), .98f * energy);
                        last = p;
                    }
                    m.draw("fxmist", S(1.36f) * T(e.q), e.color, energy);
                } else if (e.type == 11) {
                    for (int j = 0; j < 3; j++) {
                        V p = e.p + V{0, .21f + j * .55f + f * .61f, 0};
                        m.draw("fxring", S(.41f + 1.06f * sqrt(f)) * T(p), e.color, 1 - f);
                    }
                } else if (e.type == 9 || e.type == 10) {
                    bool heavy = e.type == 10;
                    float strength = heavy ? 1.36f : .91f;
                    V normal = flat(e.q - e.p).unit();
                    m.draw("fxmist", S(strength * (1.62f - f)) * T(e.p), e.color, .94f * sq(1 - f));
                    for (int j = 0; j < (heavy ? 29 : 15); j++) {
                        float a = j * 2.4f;
                        V direction = V{cos(a), sin(a), cos(a * 3.41f)} + normal * .64f;
                        auto pos = [&](float u) {
                            return e.p +
                                   direction * (strength * (1 - sq(1 - u)) * (.83f + .48f * sin(2.89f * j))) -
                                   V{0, u * u * .78f, 0};
                        };
                        line(pos(f), pos(max(0.f, f - .21f)), .034f * (1 - f), j % 3 ? e.color : rgb(0xfff2c1),
                             1 - f);
                    }
                } else if (e.type == 8) {
                    for (int j = 0; j < 11; j++) {
                        V pos = e.p + dir(j * 2.4f + f) * (.13f + f * .72f) +
                                V{0, .48f + f * (1.15f + .57f * sin(j * 1.72f)), 0};
                        m.draw("fxball", S(.05f * (1 - f)) * T(pos), e.color, .81f * (1 - f));
                    }
                    m.draw("fxmist", S(.93f) * T(e.p + V{0, .7f, 0}), e.color, .53f * (1 - f));
                } else if (e.type == 4) {
                    V d = (e.q - e.p).unit();
                    float u = sat(2 * f);
                    V p = mix(e.p, e.q, u) + V{0, sin(u * pi) * .26f, 0};
                    line(p - d * .89f, p, .048f, e.color, 1 - f);
                    line(mix(e.p, p, u * .66f), p, .019f, e.color, .52f * (1 - f));
                    m.draw("fxmist", S(.37f) * T(p), e.color, .64f * (1 - f));
                } else if (e.type == 0) {
                    V p = mix(e.p, e.q, sat(f * 2));
                    line(mix(e.p, p, f), p, .096f, e.color, 1 - f);
                    m.draw("fxball", S(.207f) * T(p), e.color, 1 - f);
                    m.draw("fxmist", S(.85f) * T(p), e.color, .78f * (1 - f));
                } else if (e.type == 3) {
                    V prev{};
                    for (int j = 0; j <= 21; j++) {
                        float u = f - j * .016f;
                        V p = e.p + dir(heading(e.q - e.p) + u * 4.2f - 1.72f) * 1.96f;
                        p.y += .59f - u * 1.16f;
                        if (j > 0 && u >= 0) {
                            float fade = (1 - f) * (1 - j * .042f);
                            line(prev, p, .113f - j * .0047f, e.color, fade);
                            m.draw("fxmist", S(.41f) * T(p), e.color, .42f * fade);
                        }
                        prev = p;
                    }
                } else {
                    V p = e.p + V{0, .23f, 0};
                    float radius = e.type >= 5 ? 6.7f : 3.8f;
                    if (e.type >= 5) {
                        // Each ultimate draws its own silhouette over the shared pulse.
                        for (int k = 0; k < 12; k++) {
                            float a = tau * k / 12;
                            float u = sat(f * 1.6f - .18f * (k % 4));
                            V foot = p + dir(a) * (.25f + radius * (.25f + .185f * (k % 4)));
                            if (e.type == 5) {
                                float height = 3.81f * sin(pi * u);
                                line(foot, foot + V{0, height, 0}, .18f, e.color, .94f * (1 - u));
                                m.draw("fxmist", S(1.2f) * T(foot), e.color, .5f * (1 - u));
                            } else if (e.type == 6) {
                                V path{1.8f, 7.7f, -1.4f};
                                V star = foot + path * sq(1 - u);
                                line(star, star + path * .36f, .086f, e.color, 1 - u);
                                m.draw("fxmist", S(.96f) * T(star), e.color, .63f * (1 - u));
                                m.draw("fxball", S(.185f) * T(star), rgb(0xffeabf), 1 - u);
                            } else {
                                for (int j = 0; j < 7; j++) {
                                    float angle = a + u * 5.16f + j * .071f;
                                    V q =
                                        p + dir(angle) * (1.01f + u * 4.74f) + V{0, 1.94f * u + (k % 3) * .47f, 0};
                                    line(q, q + dir(angle + pi * .5f) * .45f, .056f, e.color,
                                         (1 - u) * (1 - j * .1f));
                                }
                            }
                        }
                    }
                    if (e.type == 2 && f < .7f)
                        scene.lights[7] = {p.x, p.y + 1.1f, p.z, 4.2f * (1 - f)};
                    for (int k = 0; k < 2; k++)
                        m.draw("fxring",
                               S((.32f + radius * (1 - sq(1 - f))) * (1 - k * .068f)) * T(p + V{0, .11f * k, 0}),
                               e.color, .78f * (1 - f));
                    for (int j = 0; j < 26; j++) {
                        V q = p + dir(j * 2.4f + f) * f * (2 + 2 * sin(j * 7.f));
                        q.y += sin(f * pi) * (1.71f + sin(j * 1.45f));
                        m.draw("fxball", S({.057f, .25f * (1 - f), .057f}) * T(q), e.color, 1 - f);
                    }
                    m.draw("fxball", S(.34f + 1.81f * f) * T(p), e.color, (1 - f) * .27f);
                }
            }
        }
        for (int i = 0; i < 120; i++) {
            V p = a.p + V{sin(i * 42.f + t * .21f) * 10, .14f + abs(sin(2.44f * i + t * .38f)) * 4,
                          cos(8.31f * i + t * .14f) * 11};
            m.draw("fxball", S(.014f + .009f * sin(t * 2 + i)) * T(p), rgb(0xffdf73), .71f);
        }
    }
};
