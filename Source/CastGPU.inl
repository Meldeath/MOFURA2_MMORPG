// Shared geometry and costumes, with independent palettes for every visible person.
struct CastGPU {
    using Joint = ZephyrRig::Joint;
    using Palette = ZephyrRig::Palette;
    using Vertex = ZephyrRig::DeformVertex;
    static constexpr unsigned limit = 40, models = 25, layers = 101,
                              stride = (sizeof(Palette) + 255u) & ~255u;
    struct Animation {
        unsigned frames;
        float duration;
        vector<Joint> samples;
    };
    enum JointIndex {
        Pelvis,
        Head,
        ThighL,
        CalfL,
        FootL,
        ThighR,
        CalfR,
        FootR,
        ArmL,
        ElbowL,
        HandL,
        ArmR,
        ElbowR,
        HandR
    };
    struct Rig {
        unsigned first, count, base;
        float neck;
        array<unsigned, 14> bone;
        vector<int> parent;
        vector<XMFLOAT4X4> inverse;
        vector<Animation> clips;
    };
    array<Rig, models> rigs;
    VistaGPU fabric;
    Buffer vertices, indices;
    unsigned indexCount = 0;

    void upload(D3D12RHI &r, ID3D12GraphicsCommandList *cl, Buffer &staging, Buffer &geometry) {
        ifstream file("Content/Cast.rig", ios::binary);
        auto read = [&](void *dst, size_t bytes) {
            check(bool(file.read(static_cast<char *>(dst), streamsize(bytes))), "Truncated Content/Cast.rig");
        };
        auto input = [&](auto &a) { read(a.data(), sizeof(a[0]) * a.size()); };
        array<unsigned, 2> header;
        input(header);
        check(memcmp(header.data(), "CST2", 4) == 0 && header[1] == models, "Cast package version");
        vector<Vertex> points;
        vector<unsigned> tris;
        for (auto &rig : rigs) {
            array<unsigned, 4> counts;
            input(counts);
            auto [bones, n, ni, clips] = counts;
            check(bones > 0 && bones <= ZephyrRig::paletteSize && n > 0 && n < 100000 && ni > 0 &&
                      ni % 3 == 0 && ni < 400000 && (clips == 2 || clips == 3),
                  "Cast model bounds");
            read(&rig.neck, 4);
            input(rig.bone);
            for (auto k : rig.bone)
                check(k < bones, "Cast socket");
            rig.parent.resize(bones);
            rig.inverse.resize(bones);
            input(rig.parent);
            input(rig.inverse);
            for (unsigned k = 0; k < bones; k++)
                check(rig.parent[k] >= -1 && rig.parent[k] < int(k), "Cast parent order");
            rig.first = unsigned(tris.size());
            rig.base = unsigned(points.size());
            rig.count = ni;
            points.resize(rig.base + n);
            tris.resize(rig.first + ni);
            read(points.data() + rig.base, n * sizeof(Vertex));
            read(tris.data() + rig.first, ni * sizeof(unsigned));
            for (unsigned j = rig.first; j < tris.size(); j++)
                if (tris[j] >= n)
                    throw runtime_error("Cast triangle index");
            for (unsigned j = rig.base; j < points.size(); j++) {
                auto &p = points[j].body;
                if (!(p.layer >> 8) || (p.layer >> 8) > layers)
                    throw runtime_error("Cast texture layer");
                for (int k = 0; k < 4; k++)
                    if (((p.bones >> (k * 8)) & 255) >= bones)
                        throw runtime_error("Cast joint index");
            }
            rig.clips.resize(clips);
            for (auto &clip : rig.clips) {
                read(&clip.frames, 4);
                read(&clip.duration, 4);
                check(clip.frames > 1 && clip.frames <= 180 && clip.duration > 0, "Cast clip");
                clip.samples.resize(clip.frames * bones);
                input(clip.samples);
            }
        }
        check(file.peek() == EOF, "Unexpected cast data");
        indexCount = unsigned(tris.size());
        size_t nv = points.size() * sizeof(Vertex), ni = tris.size() * sizeof(unsigned);
        geometry.init(r, nv + ni);
        auto dest = static_cast<BYTE *>(geometry.map());
        memcpy(dest, points.data(), nv);
        memcpy(dest + nv, tris.data(), ni);
        geometry.unmap();
        vertices.init(r, nv, RHIMemoryUsage::Default);
        indices.init(r, ni, RHIMemoryUsage::Default);
        cl->CopyBufferRegion(vertices.res(), 0, geometry.res(), 0, nv);
        cl->CopyBufferRegion(indices.res(), 0, geometry.res(), nv, ni);
        fabric.upload(r, cl, staging, false, layers);
    }

    void pose(const CastPose &s, Palette &out, Meshes &props) const {
        auto &rig = rigs.at(s.id);
        auto &b = rig.bone;
        const unsigned n = unsigned(rig.parent.size());
        array<Joint, ZephyrRig::paletteSize> local;
        auto play = [&](unsigned clip, float phase, float weight) {
            if (weight <= 0)
                return;
            auto &a = rig.clips.at(clip);
            float u = sat(phase) * (a.frames - 1);
            unsigned frame = min(unsigned(u), a.frames - 2);
            auto *start = a.samples.data() + frame * n;
            for (unsigned j = 0; j < n; j++) {
                auto key = ZephyrRig::blend(start[j], start[n + j], u - frame);
                local[j] = weight >= 1 ? key : ZephyrRig::blend(local[j], key, weight);
            }
        };
        const bool ally = s.id < 3;
        play(0, fmodf(s.time / rig.clips[0].duration, 1.f), 1);
        if (!s.mounted && s.motion > .001f)
            play(1, fmodf(abs(s.pace) / tau, 1.f), sat(s.motion * (ally ? 1.f : 1.86f)));
        float wind = sat(1 - s.attack / .47f);
        float power = smooth(wind / .14f) * (1 - smooth((wind - .68f) / .32f));
        if (ally && s.attack > 0 && !s.mounted)
            // Keep the archer's native preparatory shift below the custom bow pose.
            play(2, s.id == 2 ? .21f * wind : wind, s.id == 2 ? .24f * power : power);
        if (s.speaking && !ally && rig.clips.size() > 2) {
            auto &clip = rig.clips[2];
            float t = s.speech / clip.duration;
            play(2, 1 - abs(1 - fmodf(t, 2.f)), smooth(s.speech * 3) * .77f);
        }
        array<Mat, ZephyrRig::paletteSize> world;
        for (unsigned k = 0; k < n; k++) {
            auto &j = local[k];
            auto p = rig.parent[k];
            Mat transform = S(j.scale) *
                            XMMatrixRotationQuaternion(XMQuaternionNormalize(XMLoadFloat4(&j.rotation))) *
                            T(j.offset);
            Mat &joint = world[k];
            joint = p < 0 ? transform : transform * world[p];
            auto aim = [&](JointIndex child, V target, float weight = 1.f) {
                V start = point({}, joint);
                V forward = (point(local[b[child]].offset, joint) - start).unit();
                V axis = cross(forward, target.unit());
                if (axis.length() > .00001f) {
                    Mat align =
                        XMMatrixRotationAxis(XMVectorSet(axis.x, axis.y, axis.z, 0),
                                             weight * acosf(clamp(dot(forward, target.unit()), -1.f, 1.f)));
                    joint = joint * T(start * -1) * align * T(start);
                }
            };
            if (s.mounted) {
                if (k == b[ThighL])
                    aim(CalfL, {-.27f, -.19f, .39f});
                if (k == b[ThighR])
                    aim(CalfR, {.27f, -.19f, .39f});
                if (k == b[CalfL])
                    aim(FootL, {-.04f, -.39f, -.12f});
                if (k == b[CalfR])
                    aim(FootR, {.04f, -.39f, -.12f});
                if (k == b[ArmL])
                    aim(ElbowL, {-.046f, -.24f, .14f});
                if (k == b[ArmR])
                    aim(ElbowR, {.046f, -.24f, .14f});
                if (k == b[ElbowL])
                    aim(HandL, {.108f, -.09f, .25f});
                if (k == b[ElbowR])
                    aim(HandR, {-.108f, -.09f, .25f});
            } else if (s.id == 2 && power > .001f) {
                if (k == b[ArmL])
                    aim(ElbowL, {-.044f, .009f, .26f}, power);
                if (k == b[ElbowL])
                    aim(HandL, {.03f, .025f, .23f}, power);
                if (k == b[ArmR])
                    aim(ElbowR, {.164f, .052f, -.19f}, power);
                if (k == b[ElbowR])
                    aim(HandR, {-.21f, .052f, .2f}, power);
            }
            if (k == b[Head] && s.speaking) {
                V pivot = point({}, joint);
                joint = joint * T(pivot * -1) * X(.034f * sin(s.speech * 4.9f)) *
                        Y(.062f * sin(s.speech * 2.16f)) * T(pivot);
            }
            XMStoreFloat4x4(&out.skin[k], XMLoadFloat4x4(&rig.inverse[k]) * joint);
        }
        float size = ally ? 1.16f : 1.115f;
        V at = s.foot;
        if (s.mounted)
            at.y += s.saddle + .56f - size * point({}, world[b[Pelvis]]).y;
        Mat model = S(size) * Y(s.yaw) * T(at);
        XMStoreFloat4x4(&out.world, model);
        out.options = {0, 0, 0, s.yaw};
        float blink = abs(fmodf(s.time, 3.92f) - 3.42f);
        out.expression = {1 - smooth((blink - .016f) / .088f), s.mouth.x, s.mouth.y, s.mouth.z};
        if (!ally || s.mounted || s.speaking || !s.armed)
            return;
        auto socket = [&](JointIndex bone) { return point({}, world[b[bone]] * model); };
        V hand = socket(s.id == 2 ? HandL : HandR);
        Mat tool = Z(-.22f) * X(.24f) * Y(s.yaw) * T(hand);
        if (s.id == 0)
            tool = Z(-.91f + power * 1.73f) * X(.42f + power * 1.11f) * Y(s.yaw) * T(hand);
        if (s.id == 2)
            tool = Z(.11f) * Y(s.yaw) * T(hand);
        props.draw("relic" + to_string(s.id), tool);
        if (s.id == 1)
            props.draw("fxmist", S(.28f + power * .29f) * T(point({0, 1.22f, 0}, tool)), rgb(0x77deff), .51f);
        if (s.id == 2) {
            float pull = power * (1 - smooth((wind - .36f) / .13f));
            V nock = mix(point({0, 0, -.17f}, tool), socket(HandR), pull);
            for (float side : {-1.f, 1.f}) {
                V end = point({0, side * .818f, -.17f}, tool), d = end - nock;
                props.draw("fxbar",
                           S({.008f, .008f, d.length()}) * X(-atan2(d.y, flat(d).length())) * Y(heading(d)) *
                               T(mix(end, nock, .5f)),
                           rgb(0xffe5a4), .86f);
            }
        }
    }
    unsigned draw(ID3D12GraphicsCommandList *cl, Buffer &poses, const vector<CastPose> &list,
              ID3D12PipelineState *pass, const Scene &scene, bool edges = false) {
        if (list.empty())
            return 0;
        unsigned draws = 0;
        cl->SetPipelineState(pass);
        cl->SetGraphicsRootDescriptorTable(4, fabric.gpu);
        auto vb = vertices.view(sizeof(Vertex));
        cl->IASetVertexBuffers(0, 1, &vb);
        D3D12_INDEX_BUFFER_VIEW ib{indices.res()->GetGPUVirtualAddress(), indexCount * 4,
                                   DXGI_FORMAT_R32_UINT};
        cl->IASetIndexBuffer(&ib);
        for (size_t j = 0; j < list.size(); j++) {
            const auto &s = list[j];
            if (edges && dist(s.foot, scene.pos()) > 7.3f)
                continue;
            auto &rig = rigs.at(s.id);
            cl->SetGraphicsRootConstantBufferView(5, poses.res()->GetGPUVirtualAddress() + (j + 1) * stride);
            cl->DrawIndexedInstanced(rig.count, 1, rig.first, rig.base, 0);
            ++draws;
        }
        return draws;
    }
};
