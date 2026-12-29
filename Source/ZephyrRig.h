#pragma once
// The GLB inverse binds are transposed for DirectX row-vector transforms by the importer.
struct ZephyrRig {
    static constexpr unsigned boneCount = 180;
    struct Joint {
        XMFLOAT4 rotation;
        V offset, scale;
    };
    struct VertexData {
        V position, normal;
        XMFLOAT2 uv;
        unsigned bones, weights, layer;
    };
    static_assert(sizeof(Joint) == 40 && sizeof(VertexData) == 44);
    struct DeformVertex {
        VertexData body;
        uint32_t shapes[4]{};
    };
    static_assert(sizeof(DeformVertex) == 60);
    struct Clip {
        unsigned bones;
        float duration;
        vector<float> times;
        vector<Joint> keys;
    };
    enum Action {
        Idle,
        Walk,
        Run,
        Sprint,
        Jump,
        Fall,
        Dodge,
        Hit,
        Slash1,
        Slash2,
        Slash3,
        Slash4,
        Skill,
        Heavy,
        Sword,
        Count
    };
    array<Clip, Count> clips;
    array<int, boneCount> parent;
    array<XMFLOAT4X4, boneCount> inverse;
    array<Joint, boneCount> bind;
    unsigned bodyIndices = 0, allIndices = 0;
    static constexpr unsigned paletteSize = 240;
    struct Palette {
        XMFLOAT4X4 skin[paletteSize];
        XMFLOAT4X4 world;
        XMFLOAT4 options;
        XMFLOAT4 expression{};
    };
    void read(vector<VertexData> &vertices, vector<uint32_t> &indices) {
        ifstream file("Content/Yangyang/Player.rig", ios::binary);
        auto input = [&](auto &data) {
            file.read((char *)data.data(), streamsize(data.size() * sizeof(data[0])));
            check(file.good(), "Truncated Yangyang rig");
        };
        array<unsigned, 6> head;
        input(head);
        check(memcmp(head.data(), "YNG1", 4) == 0 && head[1] == boneCount && head[2] == 32233 &&
                  head[3] == 125079 && head[4] < head[3] && head[5] == Count,
              "Unexpected character rig");
        bodyIndices = head[4];
        allIndices = head[3];
        vertices.resize(head[2]);
        indices.resize(allIndices);
        input(parent);
        input(inverse);
        input(bind);
        input(vertices);
        input(indices);
        for (int k = 0; k < int(boneCount); k++)
            check(parent[k] >= -1 && parent[k] < k, "Invalid skin hierarchy");
        for (unsigned index : indices)
            check(index < vertices.size(), "Invalid character index");
        for (auto &v : vertices)
            for (int b = 0; b < 4; b++)
                check(((v.bones >> (8 * b)) & 255) < boneCount && v.layer <= 8, "Bad skinning data");
        for (auto &c : clips) {
            unsigned n = 0;
            file.read((char *)&n, 4);
            file.read((char *)&c.bones, 4);
            file.read((char *)&c.duration, 4);
            check(file.good() && n > 1 && n < 600 && c.bones == (&c == &clips[Sword] ? 3 : 177) &&
                      c.duration > .001f,
                  "Invalid clip header");
            c.times.resize(n);
            c.keys.resize(n * c.bones);
            input(c.times);
            input(c.keys);
            check(is_sorted(c.times.begin(), c.times.end()) && abs(c.times.back() - c.duration) < .002f,
                  "Clip timestamps");
        }
    }
    static Joint blend(const Joint &a, const Joint &b, float t) {
        Joint j;
        XMStoreFloat4(&j.rotation,
                      XMQuaternionSlerp(XMLoadFloat4(&a.rotation), XMLoadFloat4(&b.rotation), t));
        j.offset = mix(a.offset, b.offset, t);
        j.scale = mix(a.scale, b.scale, t);
        return j;
    }
    void pose(const PlayerPose &s, Palette &gpu, Meshes &props) const {
        auto local = bind;
        auto play = [&](int id, float phase, float weight = 1.f) {
            if (weight <= 0)
                return;
            auto &c = clips[id];
            float now = sat(phase) * c.duration;
            auto i = clamp(int(upper_bound(c.times.begin(), c.times.end(), now) - c.times.begin()), 1,
                           int(c.times.size()) - 1);
            float u = sat((now - c.times[i - 1]) / max(.00001f, c.times[i] - c.times[i - 1]));
            for (unsigned j = 0; j < c.bones; j++) {
                auto &dst = local[j + (id == Sword ? 177 : 0)];
                auto key = blend(c.keys[(i - 1) * c.bones + j], c.keys[i * c.bones + j], u);
                dst = weight >= 1 ? key : blend(dst, key, weight);
            }
        };
        play(Idle, fmodf(s.clock / clips[Idle].duration, 1.f));
        float aiming = 0, draw = 0;
        if (!s.ride && !s.preview) {
            if (s.airborne || s.glide) {
                if (s.glide)
                    play(Fall, .21f + .033f * sin(s.clock * 2));
                else if (s.rising > 0)
                    play(Jump, .23f + .44f * sat(1 - s.rising / 8));
                else
                    play(Fall, .17f + .53f * sat(-s.rising / 21));
            } else if (s.travel > .001f) {
                int motion = s.running ? Sprint : Run;
                float phase = fmodf(abs(s.stride) / tau, 1.f);
                play(motion, phase, sat(s.travel));
            }
            if (s.attack > 0 && !s.glide) {
                float t = sat(1 - s.attack / .47f);
                float weight = smooth((t + .019f) / .16f) * (1 - smooth((t - .79f) / .21f));
                if (s.job == 2 && s.dodge <= 0) {
                    // Keep locomotion under the shot. The bow has no dedicated source clip.
                    aiming = weight;
                    draw = smooth(t / .23f) * (1 - smooth((t - .43f) / .12f));
                } else {
                    int id = s.job == 1 ? Skill : s.combo == 0 ? Heavy : Slash1 + clamp(s.combo - 1, 0, 3);
                    play(id, t * (s.job ? .72f : .93f), weight);
                }
            }
            if (s.hurt > 0)
                play(Hit, sat(1 - s.hurt / .24f), .73f * sin(pi * sat(s.hurt / .24f)));
            if (s.dodge > 0) {
                float t = sat(1 - s.dodge / .38f);
                play(Dodge, t, smooth(t / .13f) * (1 - smooth((t - .71f) / .29f)));
            }
        }
        play(Sword, 1);
        array<Mat, boneCount> world;
        // The pose is local to the actor. Gameplay already integrates motion and contacts.
        local[0] = bind[0];
        for (unsigned k = 0; k < boneCount; k++) {
            Joint &j = local[k];
            Mat localMatrix = S(j.scale) *
                              XMMatrixRotationQuaternion(XMQuaternionNormalize(XMLoadFloat4(&j.rotation))) *
                              T(j.offset);
            world[k] = parent[k] < 0 ? localMatrix : localMatrix * world[parent[k]];
            // Aim individual segments before visiting their children, preserving bind lengths.
            if (s.ride || aiming > 0) {
                auto aim = [&](int child, V target) {
                    V pivot = point({}, world[k]);
                    V from = (point(local[child].offset, world[k]) - pivot).unit();
                    V axis = cross(from, target.unit());
                    if (axis.length() < .00001f)
                        return;
                    Mat turn = XMMatrixRotationAxis(XMVectorSet(axis.x, axis.y, axis.z, 0),
                                                    acosf(clamp(dot(from, target.unit()), -1.f, 1.f)) *
                                                        (s.ride ? 1.f : aiming));
                    world[k] = world[k] * T(pivot * -1) * turn * T(pivot);
                };
                if (aiming > 0) {
                    if (k == 17 || k == 46) {
                        V pivot = point({}, world[k]);
                        world[k] = world[k] * T(pivot * -1) * Y(aiming * (k == 17 ? .69f : -.36f)) * T(pivot);
                    }
                    switch (k) {
                    case 62:
                        aim(78, {.29f, .02f, .028f});
                        break;
                    case 78:
                        aim(98, {.25f, .023f, -.06f});
                        break;
                    case 66:
                        aim(80, {.17f - .33f * draw, .01f, -.18f});
                        break;
                    case 80:
                        aim(103, {.21f, .035f, .24f});
                        break;
                    }
                } else
                    switch (k) {
                    case 8:
                        aim(18, {.17f, -.15f, .31f});
                        break;
                    case 12:
                        aim(20, {.17f, -.15f, -.31f});
                        break;
                    case 18:
                        aim(29, {-.12f, -.35f, .04f});
                        break;
                    case 20:
                        aim(34, {-.12f, -.35f, -.04f});
                        break;
                    case 62:
                        aim(78, {.13f, -.22f, .053f});
                        break;
                    case 66:
                        aim(80, {.13f, -.22f, -.053f});
                        break;
                    case 78:
                        aim(98, {.24f, -.06f, -.09f});
                        break;
                    case 80:
                        aim(103, {.24f, -.06f, .09f});
                        break;
                    }
            }
            XMStoreFloat4x4(&gpu.skin[k], XMLoadFloat4x4(&inverse[k]) * world[k]);
        }
        float factor = s.studio ? 1.f : 1.16f;
        V origin = s.foot;
        if (s.ride)
            origin.y += s.saddle + .57f - point({}, world[5]).y * factor;
        if (s.glide)
            origin.y += .12f;
        XMStoreFloat4x4(&gpu.world, S(factor) * Y(-pi * .5f) * X(s.glide ? .39f : 0) * Y(s.yaw) * T(origin));
        // The other two jobs keep their existing equipment on the animated hand sockets.
        if (!s.ride && !s.glide && !s.preview && s.attack > 0 && s.job != 0) {
            auto socket = [&](int hand) { return point({}, world[hand] * XMLoadFloat4x4(&gpu.world)); };
            if (s.job == 1) {
                Mat wand = X(.43f) * Z(-.18f) * Y(s.yaw) * T(socket(103));
                props.draw("relic1", wand);
                props.draw("fxmist", S(.38f) * T(point({0, 1.22f, 0}, wand)), rgb(0x77ddff), .65f);
            } else {
                Mat bow = Z(.12f) * Y(s.yaw) * T(socket(98));
                V nock = mix(point({0, 0, -.17f}, bow), socket(103), draw);
                if (draw > .45f) {
                    V axis = socket(98) - nock;
                    props.draw("arrow", X(-atan2(axis.y, flat(axis).length())) * Y(heading(axis)) *
                                            T(nock + axis.unit() * .84f));
                }
                props.draw("relic2", bow);
                for (float side : {-1.f, 1.f}) {
                    V tip = point({0, side * .818f, -.17f}, bow);
                    V d = tip - nock;
                    props.draw("fxbar",
                               S({.009f, .009f, d.length()}) * X(-atan2(d.y, flat(d).length())) *
                                   Y(heading(d)) * T(mix(tip, nock, .5f)),
                               rgb(0xffdfa5), .88f);
                }
            }
        }
        gpu.options = {s.studio ? 1.f : 0.f, s.preview ? 1.f : 0.f, s.hurt, s.yaw};
    }
};
