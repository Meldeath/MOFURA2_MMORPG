#pragma once
#include "Common.h"
#include "Photograph.h"
#include "StarfallProfiler.h"
#include <dxgi1_6.h>
namespace star {
namespace baked {
bool matches(std::string_view src);
std::string_view find(std::string_view name, std::string_view type);
} // namespace baked
using namespace Mofura;
using State = RHIResourceState;
using Usage = RHITextureUsage;
struct Surface {
    unique_ptr<RHITexture> tex;
    RHITextureView target, srv;
    void init(D3D12RHI &r, unsigned w, unsigned h, bool depth, bool output = false, bool still = false) {
        tex = r.CreateTexture({w, h, 1,
                               depth    ? RHITextureFormat::D32Float
                               : (output || still) ? RHITextureFormat::RGBA8Unorm
                                        : RHITextureFormat::RGBA16Float,
                               (depth ? Usage::DepthStencil : Usage::RenderTarget) |
                                   (output ? Usage::CopySource : Usage::ShaderResource)});
        check(tex != nullptr, "Buffer allocation");
        target = depth ? r.CreateDepthStencilView(*tex) : r.CreateRenderTargetView(*tex);
        if (!output)
            srv = r.CreateShaderResourceView(*tex);
        check(target.IsValid() && (output || srv.IsValid()), "Texture views");
    }
    void release(D3D12RHI &r) {
        if (target.IsValid())
            r.ReleaseTextureView(target);
        if (srv.IsValid())
            r.ReleaseTextureView(srv);
        target = {};
        srv = {};
        tex.reset();
    }
    D3D12_CPU_DESCRIPTOR_HANDLE cpu() { return {target.CpuHandle}; }
};
struct Buffer {
    unique_ptr<RHIBuffer> buf;
    ID3D12Resource *res() { return (ID3D12Resource *)buf->GetNativeResource(); }
    void init(D3D12RHI &r, size_t n, RHIMemoryUsage mem = RHIMemoryUsage::Upload) {
        buf = r.CreateBuffer({n, RHIBufferUsage::Vertex, mem});
        check(buf != nullptr, "GPU buffer allocation");
    }
    void *map() {
        void *p = nullptr;
        hr(res()->Map(0, nullptr, &p));
        return p;
    }
    void unmap() { res()->Unmap(0, nullptr); }
    D3D12_VERTEX_BUFFER_VIEW view(unsigned stride) {
        return {res()->GetGPUVirtualAddress(), UINT(buf->GetDesc().Size), stride};
    }
};
#include "ZephyrRig.h"
#include "ZephyrGPU.inl"
#include "VistaGPU.inl"
#include "CastGPU.inl"
struct Frame {
    uint64_t lastFence = 0;
    Buffer pose;
    unique_ptr<RHICommandList> cmd;
    Buffer instances, cb, terrain;
    unsigned terrainVersion = 0;
};
struct Renderer {
    D3D12RHI r;
    D3D12SwapChainPresenter presenter{r};
    StarfallProfiler profiler;
    ComPtr<ID3D12RootSignature> signature;
    using Pipeline = ComPtr<ID3D12PipelineState>;
    Pipeline opaque, fx, sky, finish, shadow, rainShadow, reflectedScene, reflectedSky;
    Surface reflection, reflectionDepth, shelter;
    array<Surface,8> strips;
    unsigned shelterFrames = 0;
    unsigned reflectedFrames = 0, packedStages = 0, compiledStages = 0;
    Surface depth, hdr, output, sunMap, portraitDepth, portraitColor;
    bool allowSupersampling = true;
    Buffer geo;
    ZephyrGPU player;
    CastGPU cast;
    VistaGPU vista, grove;
    Pipeline foliage, crownShadow, crownRain;
    Pipeline toon, outline, skinShadow;
    Frame frames[3];
    unsigned w = 0, h = 0, index = 0;
    vector<BYTE> filmFrame;
    bool gui = false, photoSaved = false;
    static constexpr unsigned maxInstances = 100000;
    ~Renderer() {
        if (r.IsInitialized())
            r.WaitForGraphicsQueue();
        if (cast.fabric.gpu.ptr)
            r.ReleaseShaderVisibleDescriptor(cast.fabric.cpu, cast.fabric.gpu);
        if (grove.gpu.ptr)
            r.ReleaseShaderVisibleDescriptor(grove.cpu, grove.gpu);
        if (vista.gpu.ptr)
            r.ReleaseShaderVisibleDescriptor(vista.cpu, vista.gpu);
        if (player.gpu.ptr)
            r.ReleaseShaderVisibleDescriptor(player.cpu, player.gpu);
        for (auto &surface : strips)
            if (surface.tex)
                surface.release(r);
        if (gui) {
            ImGui_ImplDX12_Shutdown();
            ImGui_ImplWin32_Shutdown();
            ImGui::DestroyContext();
        }
    }
    void pipelines() {
        D3D12_ROOT_PARAMETER params[8]{};
        params[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
        D3D12_DESCRIPTOR_RANGE ranges[6]{};
        for (int j = 0; j < 6; j++) {
            auto &slot = params[j >= 4 ? j + 2 : j + 1];
            ranges[j] = {D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, UINT(j), 0, 0};
            slot.ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
            slot.DescriptorTable = {1, ranges + j};
            slot.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
        }
        D3D12_STATIC_SAMPLER_DESC sam[3]{};
        for (UINT i = 0; i < 2; i++) {
            auto &s = sam[i];
            s.Filter = i ? D3D12_FILTER_MIN_MAG_MIP_LINEAR : D3D12_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT;
            s.AddressU = s.AddressV = s.AddressW = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
            s.ComparisonFunc = D3D12_COMPARISON_FUNC_LESS_EQUAL;
            s.MaxLOD = FLT_MAX;
            s.ShaderRegister = i;
            s.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
            s.MaxAnisotropy = 1;
        }
        sam[2] = sam[1];
        sam[2].Filter = D3D12_FILTER_ANISOTROPIC;
        sam[2].MaxAnisotropy = 8;
        sam[2].AddressU = sam[2].AddressV = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
        sam[2].ShaderRegister = 2;
        params[5].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
        params[5].Descriptor.ShaderRegister = 1;
        D3D12_ROOT_SIGNATURE_DESC desc{8, params, 3, sam,
                                       D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT};
        ComPtr<ID3DBlob> blob, errors;
        hr(D3D12SerializeRootSignature(&desc, D3D_ROOT_SIGNATURE_VERSION_1, &blob, &errors));
        hr(r.GetDevice()->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(),
                                              IID_PPV_ARGS(&signature)));
        ifstream input("Content/Valley.hlsl", ios::binary);
        string hlsl{istreambuf_iterator<char>(input), {}};
        check(!input.bad() && !hlsl.empty(), "Missing Valley.hlsl");
        const bool current = baked::matches(hlsl);
        auto shader = [&](const char *name, const char *type) {
            ComPtr<ID3DBlob> b, err;
            if (current) {
                auto bytes = baked::find(name, type);
                if (!bytes.empty()) {
                    hr(D3DCreateBlob(bytes.size(), &b));
                    memcpy(b->GetBufferPointer(), bytes.data(), bytes.size());
                    ++packedStages;
                    return b;
                }
            }
            ++compiledStages;
            auto result = D3DCompile(hlsl.data(), hlsl.size(), "Content/Valley.hlsl", nullptr, nullptr, name,
                                     type, D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &b, &err);
            if (FAILED(result))
                throw runtime_error(err ? (char *)err->GetBufferPointer() : "Missing Valley.hlsl");
            return b;
        };
        ifstream file("Content/Yangyang/Player.hlsl", ios::binary);
        string characterShader{istreambuf_iterator<char>(file), {}};
        check(!characterShader.empty(), "Player shader missing");
        auto skinProgram = [&](const char *entry, const char *profile) {
            ComPtr<ID3DBlob> code, error;
            string boneCount = to_string(ZephyrRig::paletteSize);
            const D3D_SHADER_MACRO defines[] = {{"CAST_BONES", boneCount.c_str()}, {nullptr, nullptr}};
            if (FAILED(D3DCompile(characterShader.data(), characterShader.size(), "Player.hlsl", defines,
                                  nullptr, entry, profile, D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &code, &error)))
                throw runtime_error(error ? (char *)error->GetBufferPointer() : "Character shader error");
            return code;
        };
        auto create = [&](Pipeline &pso, const char *vs, const char *ps, bool mesh, bool blend = false,
                          bool post = false) {
            bool skin = &pso == &toon || &pso == &outline || &pso == &skinShadow;
            auto v = skin ? skinProgram(vs, "vs_5_1") : shader(vs, "vs_5_1");
            auto p = ps ? (skin ? skinProgram(ps, "ps_5_1") : shader(ps, "ps_5_1")) : ComPtr<ID3DBlob>{};
            constexpr auto vec = DXGI_FORMAT_R32G32B32_FLOAT;
            constexpr auto col = DXGI_FORMAT_R8G8B8A8_UNORM;
            constexpr auto row = DXGI_FORMAT_R32G32B32A32_FLOAT;
            constexpr auto inst = D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA;
            D3D12_INPUT_ELEMENT_DESC layout[] = {{"POSITION", 0, vec, 0, 0},      {"NORMAL", 0, vec, 0, 12},
                                                 {"COLOR", 0, col, 0, 24},        {"ROW", 0, row, 1, 0, inst, 1},
                                                 {"ROW", 1, row, 1, 16, inst, 1}, {"ROW", 2, row, 1, 32, inst, 1},
                                                 {"TINT", 0, row, 1, 48, inst, 1}};
            D3D12_INPUT_ELEMENT_DESC playerLayout[] = {{"POSITION", 0, vec, 0, 0},
                                                       {"NORMAL", 0, vec, 0, 12},
                                                       {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 24},
                                                       {"BLENDINDICES", 0, DXGI_FORMAT_R8G8B8A8_UINT, 0, 32},
                                                       {"BLENDWEIGHT", 0, col, 0, 36},
                                                       {"TEXCOORD", 1, DXGI_FORMAT_R32_UINT, 0, 40},
                                                       {"TEXCOORD", 2, DXGI_FORMAT_R8G8B8A8_SNORM, 0, 44},
                                                       {"TEXCOORD", 3, DXGI_FORMAT_R8G8B8A8_SNORM, 0, 48},
                                                       {"TEXCOORD", 4, DXGI_FORMAT_R8G8B8A8_SNORM, 0, 52},
                                                       {"TEXCOORD", 5, DXGI_FORMAT_R8G8B8A8_SNORM, 0, 56}};
            D3D12_GRAPHICS_PIPELINE_STATE_DESC d{};
            d.pRootSignature = signature.Get();
            d.VS = {v->GetBufferPointer(), v->GetBufferSize()};
            if (p)
                d.PS = {p->GetBufferPointer(), p->GetBufferSize()};
            if (mesh)
                d.InputLayout = {layout, 7};
            if (skin)
                d.InputLayout = {playerLayout, UINT(size(playerLayout))};
            d.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
            d.SampleMask = UINT_MAX;
            d.SampleDesc.Count = 1;
            d.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;
            d.RasterizerState.CullMode = &pso == &outline ? D3D12_CULL_MODE_FRONT : D3D12_CULL_MODE_NONE;
            d.RasterizerState.DepthClipEnable = true;
            bool depthOnly = !p || &pso == &crownShadow || &pso == &crownRain;
            if (depthOnly) {
                d.RasterizerState.DepthBias = 110;
                d.RasterizerState.SlopeScaledDepthBias = 1.35f;
            }
            d.DepthStencilState.DepthEnable = mesh;
            d.DepthStencilState.DepthWriteMask = blend ? D3D12_DEPTH_WRITE_MASK_ZERO : D3D12_DEPTH_WRITE_MASK_ALL;
            d.DepthStencilState.DepthFunc = D3D12_COMPARISON_FUNC_LESS_EQUAL;
            d.DSVFormat = post ? DXGI_FORMAT_UNKNOWN : DXGI_FORMAT_D32_FLOAT;
            d.NumRenderTargets = depthOnly ? 0 : 1;
            if (!depthOnly)
                d.RTVFormats[0] = post ? col : DXGI_FORMAT_R16G16B16A16_FLOAT;
            auto &b = d.BlendState.RenderTarget[0];
            // Preserve the road reflection mask in HDR alpha beneath additive effects.
            b.RenderTargetWriteMask = blend ? 7 : 15;
            b.BlendEnable = blend;
            b.SrcBlend = D3D12_BLEND_SRC_ALPHA;
            b.DestBlend = D3D12_BLEND_ONE;
            b.BlendOp = D3D12_BLEND_OP_ADD;
            b.SrcBlendAlpha = D3D12_BLEND_ONE;
            b.DestBlendAlpha = D3D12_BLEND_ZERO;
            b.BlendOpAlpha = D3D12_BLEND_OP_ADD;
            hr(r.GetDevice()->CreateGraphicsPipelineState(&d, IID_PPV_ARGS(&pso)));
        };
        create(toon, "skinned", "cloth", true);
        create(outline, "edge", "ink", true);
        create(skinShadow, "silhouette", nullptr, true);
        create(opaque, "sceneVS", "world", true);
        create(foliage, "sceneVS", "grovePS", true);
        create(crownShadow, "crownVS", "crownDepth", true);
        create(crownRain, "shelterVS", "crownDepth", true);
        create(fx, "sceneVS", "effect", true, true);
        create(shadow, "shadowVS", nullptr, true);
        create(rainShadow, "rainVS", nullptr, true);
        create(sky, "screen", "atmosphere", false);
        create(reflectedScene, "mirrorVS", "mirrorPS", true);
        create(reflectedSky, "screen", "mirrorAtmosphere", false);
        create(finish, "screen", "finish", false, false, true);
    }
    void resize(unsigned width, unsigned height) {
        if (!width || !height || (w == width && h == height))
            return;
        check(r.WaitForGraphicsQueue(), "GPU sync");
        w = width;
        h = height;
        depth.release(r);
        hdr.release(r);
        reflection.release(r);
        reflectionDepth.release(r);
        portraitDepth.release(r);
        portraitColor.release(r);
        allowSupersampling = w * h <= 2304000 && max(w, h) <= 8192;
        output.release(r);
        check(presenter.Resize(w, h), "Swapchain resize");
        depth.init(r, w, h, true);
        hdr.init(r, w, h, false);
        reflection.init(r, (w + 1) / 2, (h + 1) / 2, false);
        reflectionDepth.init(r, (w + 1) / 2, (h + 1) / 2, true);
        output.init(r, w, h, false, true);
    }
    void init(HWND window, unsigned width, unsigned height, Meshes &meshes) {
        check(r.Initialize(), "Mofura D3D12 initialization");
        check(presenter.Initialize(window, width, height), "Swapchain initialization");
        presenter.SetVSyncEnabled(false);
        ComPtr<IDXGIFactory6> factory;
        ComPtr<IDXGIAdapter> adapter;
        DXGI_ADAPTER_DESC desc{};
        if (SUCCEEDED(CreateDXGIFactory1(IID_PPV_ARGS(&factory))) &&
            SUCCEEDED(factory->EnumAdapterByLuid(r.GetDevice()->GetAdapterLuid(), IID_PPV_ARGS(&adapter))) &&
            SUCCEEDED(adapter->GetDesc(&desc)))
            wofstream("Saved/Adapter.log") << desc.Description;
        resize(width, height);
        sunMap.init(r, 3072, 3072, true);
        shelter.init(r, 1024, 1024, true);
        pipelines();
        for (auto &f : frames) {
            f.cmd = r.CreateGraphicsCommandList();
            check(bool(f.cmd), "Command list");
            f.instances.init(r, maxInstances * sizeof(Instance));
            f.cb.init(r, 1024);
            f.pose.init(r, (1 + CastGPU::limit) * CastGPU::stride);
        }
        static_assert(sizeof(Scene) <= 1024);
        // Upload all static Blender geometry and terrain once.
        size_t n = meshes.data.size() * sizeof(Vertex);
        Buffer upload;
        upload.init(r, n);
        memcpy(upload.map(), meshes.data.data(), n);
        upload.unmap();
        geo.init(r, n, RHIMemoryUsage::Default);
        auto &cmd = *frames[0].cmd;
        check(cmd.Reset(), "Reset geometry upload");
        auto *cl = (ID3D12GraphicsCommandList *)cmd.GetNativeCommandList();
        Buffer costumeUpload, vistaUpload, groveUpload;
        grove.upload(r, cl, groveUpload, true);
        vista.upload(r, cl, vistaUpload);
        player.upload(r, cl, costumeUpload);
        Buffer fabricUpload, castGeometry;
        cast.upload(r, cl, fabricUpload, castGeometry);
        cl->CopyBufferRegion(geo.res(), 0, upload.res(), 0, n);
        check(cmd.Close() && r.ExecuteGraphicsCommandList(cmd, true), "Geometry upload");
        vector<Vertex>().swap(meshes.data);
        ImGui::CreateContext();
        auto &io = ImGui::GetIO();
        io.IniFilename = nullptr;
        io.LogFilename = nullptr;
        io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;
        check(ImGui_ImplWin32_Init(window), "Win32 input");
        ImGui_ImplDX12_InitInfo info{};
        info.Device = r.GetDevice();
        info.CommandQueue = r.GetGraphicsQueue();
        info.NumFramesInFlight = 3;
        info.RTVFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
        info.UserData = &r;
        info.SrvDescriptorHeap = r.GetShaderVisibleResourceHeap();
        info.SrvDescriptorAllocFn = [](auto *i, auto *c, auto *g) {
            check(((D3D12RHI *)i->UserData)->AllocateShaderVisibleDescriptor(*c, *g), "ImGui descriptor");
        };
        info.SrvDescriptorFreeFn = [](auto *i, auto c, auto g) {
            ((D3D12RHI *)i->UserData)->ReleaseShaderVisibleDescriptor(c, g);
        };
        check(ImGui_ImplDX12_Init(&info), "DX12 UI");
        gui = true;
    }
    void render(const Scene &scene, Meshes &meshes, string capture = "", PhotoFrame crop = {}, int tile = -1) {
        // Use four scene samples per output pixel for close-ups. The bilinear HDR lookup
        // in the finish pass resolves the 2x2 footprint. Keep text and the HUD at native size.
        bool highQuality = meshes.posed.preview || scene.optics.w > 0 || capture == "film" ||
                           scene.frame.z >= 2 || capture.ends_with("SceneryReel.ppm") ||
                           capture.ends_with("WinterReel.ppm") || capture.ends_with("GardenReel.ppm") ||
                           capture.ends_with("WeatherReel.ppm") || capture.starts_with("Saved/Landscape-");
        if (highQuality && allowSupersampling && !portraitColor.tex) {
            try {
                portraitDepth.init(r, w * 2, h * 2, true);
                portraitColor.init(r, w * 2, h * 2, false);
            } catch (const runtime_error &) {
                portraitDepth.release(r);
                portraitColor.release(r);
                allowSupersampling = false;
            }
        }
        bool supersample = highQuality && allowSupersampling && tile < 0;
        auto &zBuffer = supersample ? portraitDepth : depth;
        auto &colorBuffer = supersample ? portraitColor : hdr;
        using Timing = FrameHistory;
        const unsigned slot = index++ % 3;
        auto &f = frames[slot];
        auto &cmd = *f.cmd;
        const bool profile = tile < 0 && profiler.Stats.Recording();
        const bool pending = profile && f.lastFence > r.GetCompletedGraphicsFenceValue();
        const auto resetStart = Timing::Clock::now();
        check(cmd.Reset(), "Frame reset");
        auto &person = meshes.posed;
        if (profile) {
            profiler.elapsed(Timing::Reset, resetStart);
            profiler.beginCommands(r, slot, cmd, pending, supersample, meshes.cast.size() + person.active);
        }
        const auto uploadStart = Timing::Clock::now();
        if (person.active || !meshes.cast.empty()) {
            check(meshes.cast.size() <= CastGPU::limit, "Cast constant buffer overflow");
            auto *stream = static_cast<BYTE *>(f.pose.map());
            ZephyrRig::Palette pose{};
            if (person.active) {
                player.rig.pose(person, pose, meshes);
                memcpy(stream, &pose, sizeof(pose));
            }
            for (size_t j = 0; j < meshes.cast.size(); j++) {
                cast.pose(meshes.cast[j], pose, meshes);
                memcpy(stream + (j + 1) * CastGPU::stride, &pose, sizeof(pose));
            }
            f.pose.unmap();
        }
        memcpy(f.cb.map(), &scene, sizeof(scene));
        f.cb.unmap();
        auto *stream = (Instance *)f.instances.map();
        UINT n = 0;
        bool highlands = scene.transit.w < -10;
        if (highlands) {
            stream[n++] = Instance(S(1),{1,1,1},1);
            if (f.terrainVersion != meshes.landVersion) {
                size_t bytes = meshes.land.size() * sizeof(Vertex);
                if (!f.terrain.buf || f.terrain.buf->GetDesc().Size < bytes)
                    f.terrain.init(r, max<size_t>(bytes, 24 * 1024 * 1024));
                memcpy(f.terrain.map(), meshes.land.data(), bytes);
                f.terrain.unmap();
                f.terrainVersion = meshes.landVersion;
            }
        }
        for (auto &[key, b] : meshes.batches) {
            if (b.items.empty())
                continue;
            check(n + b.items.size() <= maxInstances, "Too many instances");
            b.offset = n;
            memcpy(stream + n, b.items.data(), b.items.size() * sizeof(Instance));
            // Reserve a negative alpha on opaque scenery for snow coverage.
            if (scene.winter.x > 0 && !key.starts_with("fx"))
                for (unsigned i = 0; i < b.scenery; i++)
                    stream[n + i].m._44 = -1.f;
            n += UINT(b.items.size());
        }
        f.instances.unmap();
        const auto recordStart = Timing::Clock::now();
        if (profile) {
            profiler.Stats.Current().Instances = n - unsigned(highlands);
            profiler.elapsed(Timing::Upload, uploadStart, recordStart);
        }
        auto *cl = (ID3D12GraphicsCommandList *)cmd.GetNativeCommandList();
        ID3D12DescriptorHeap *heaps[] = {r.GetShaderVisibleResourceHeap()};
        cl->SetDescriptorHeaps(1, heaps);
        cl->SetGraphicsRootSignature(signature.Get());
        cl->SetGraphicsRootDescriptorTable(6, vista.gpu);
        cl->SetGraphicsRootDescriptorTable(7, grove.gpu);
        cl->SetGraphicsRootConstantBufferView(0, f.cb.res()->GetGPUVirtualAddress());
        D3D12_VERTEX_BUFFER_VIEW vb[] = {geo.view(sizeof(Vertex)), f.instances.view(sizeof(Instance))};
        cl->IASetVertexBuffers(0, 2, vb);
        cl->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        auto viewport = [&](UINT x, UINT y) {
            D3D12_VIEWPORT v{0, 0, float(x), float(y), 0, 1};
            D3D12_RECT sc{0, 0, LONG(x), LONG(y)};
            cl->RSSetViewports(1, &v);
            cl->RSSetScissorRects(1, &sc);
        };
        auto emit = [&](UINT vertices, UINT instances, UINT first, UINT offset) {
            cl->DrawInstanced(vertices, instances, first, offset);
            ++profiler.Draws;
        };
        auto draw = [&](Pipeline &pass) {
            cl->SetPipelineState(pass.Get());
            if (highlands && &pass != &fx) {
                auto surface = f.terrain.view(sizeof(Vertex));
                cl->IASetVertexBuffers(0, 1, &surface);
                emit(UINT(meshes.land.size()), 1, 0, 0);
                cl->IASetVertexBuffers(0, 1, vb);
            }
            if (&pass == &opaque)
                profiler.pass("Opaque world");
            bool inGrove = false;
            for (auto &[name, b] : meshes.batches) {
                if (b.items.empty() || name.starts_with("fx") != (&pass == &fx))
                    continue;
                if (&pass == &shadow &&
                    (name.starts_with("grass") || name == "river" || name == "falls" || name == "mountains"))
                    continue;
                // The ordered map groups all grv batches into one run.
                if (inGrove != name.starts_with("grv")) {
                    inGrove = !inGrove;
                    cl->SetPipelineState(!inGrove           ? pass.Get()
                                         : &pass == &shadow ? crownShadow.Get()
                                                            : foliage.Get());
                }
                emit(b.count, UINT(b.items.size()), b.start, b.offset);
            }
        };
        profiler.pass("Sun shadow");
        viewport(3072, 3072);
        auto d = sunMap.cpu();
        cl->OMSetRenderTargets(0, nullptr, false, &d);
        cmd.ClearDepthStencil(sunMap.target, 1);
        draw(shadow);
        if (!meshes.cast.empty() && !person.studio) {
            profiler.Draws += cast.draw(cl, f.pose, meshes.cast, skinShadow.Get(), scene);
            cl->IASetVertexBuffers(0, 1, vb);
        }
        if (person.active && !person.studio) {
            player.draw(cl, f.pose, person, skinShadow.Get());
            ++profiler.Draws;
            cl->IASetVertexBuffers(0, 1, vb);
        }
        cmd.TransitionTexture(*sunMap.tex, State::DepthWrite, State::ShaderResource);
        cl->SetGraphicsRootDescriptorTable(1, {sunMap.srv.GpuHandle});
        // Reuse t2 during the geometry pass. An oblique orthographic
        // depth map follows the rain direction over a 64m square.
        bool wet = scene.weather.y > 0 || scene.weather.z > 0 || scene.winter.x > 0;
        if (wet) {
            profiler.pass("Weather occlusion");
            ++shelterFrames;
            viewport(1024, 1024);
            d = shelter.cpu();
            cl->OMSetRenderTargets(0, nullptr, false, &d);
            cmd.ClearDepthStencil(shelter.target, 1);
            cl->SetPipelineState(rainShadow.Get());
            bool inGrove = false;
            for (auto &[key, b] : meshes.batches) {
                if (!b.scenery || key.starts_with("fx") || key.starts_with("grass") || key.starts_with("flower") ||
                    key == "wheat" || key == "river" || key == "falls" || key == "mountains")
                    continue;
                if (inGrove != key.starts_with("grv")) {
                    inGrove = !inGrove;
                    cl->SetPipelineState(inGrove ? crownRain.Get() : rainShadow.Get());
                }
                emit(b.count, b.scenery, b.start, b.offset);
            }
            cmd.TransitionTexture(*shelter.tex, State::DepthWrite, State::ShaderResource);
        }
        cl->SetGraphicsRootDescriptorTable(3, {wet ? shelter.srv.GpuHandle : sunMap.srv.GpuHandle});
        // The water plane is at world Y = 0. Only draw the outdoor instances that
        // existed at the end of the landscape pass, before dynamic actors and FX.
        if (!meshes.batches.at("river").items.empty() || !meshes.batches.at("vaultWater").items.empty()) {
            profiler.pass("Water reflection");
            ++reflectedFrames;
            viewport((w + 1) / 2, (h + 1) / 2);
            auto waterView = reflection.cpu();
            d = reflectionDepth.cpu();
            cl->OMSetRenderTargets(1, &waterView, false, &d);
            cmd.ClearDepthStencil(reflectionDepth.target, 1);
            cl->SetPipelineState(reflectedSky.Get());
            emit(3, 1, 0, 0);
            cl->SetPipelineState(reflectedScene.Get());
            for (auto &[key, b] : meshes.batches) {
                if (!b.scenery || key == "river" || key == "vaultWater" || key.starts_with("fx") ||
                    key.starts_with("grass") || key == "wheat")
                    continue;
                emit(b.count, b.scenery, b.start, b.offset);
            }
        }
        profiler.pass("Sky + terrain");
        cmd.TransitionTexture(*reflection.tex, State::RenderTarget, State::ShaderResource);
        // t1 is the reflected HDR scene during shading and the main HDR scene during post.
        cl->SetGraphicsRootDescriptorTable(2, {reflection.srv.GpuHandle});
        viewport(supersample ? w * 2 : w, supersample ? h * 2 : h);
        d = zBuffer.cpu();
        auto target = colorBuffer.cpu();
        cl->OMSetRenderTargets(1, &target, false, &d);
        cmd.ClearDepthStencil(zBuffer.target, 1);
        if (person.studio) {
            const float backdrop[4] = {.1255f, .1255f, .1255f, 1};
            cl->ClearRenderTargetView(target, backdrop, 0, nullptr);
        } else {
            cl->SetPipelineState(sky.Get());
            emit(3, 1, 0, 0);
            draw(opaque);
        }
        profiler.pass("Characters");
        if (!meshes.cast.empty() && !person.studio) {
            profiler.Draws += cast.draw(cl, f.pose, meshes.cast, outline.Get(), scene, true);
            profiler.Draws += cast.draw(cl, f.pose, meshes.cast, toon.Get(), scene);
            cl->IASetVertexBuffers(0, 1, vb);
        }
        if (person.active) {
            if (person.preview || dist(person.foot, scene.pos()) < 6.6f) {
                player.draw(cl, f.pose, person, outline.Get());
                ++profiler.Draws;
            }
            player.draw(cl, f.pose, person, toon.Get());
            ++profiler.Draws;
            cl->IASetVertexBuffers(0, 1, vb);
        }
        profiler.pass("Effects");
        draw(fx);
        profiler.pass("Post processing");
        if (wet)
            cmd.TransitionTexture(*shelter.tex, State::ShaderResource, State::DepthWrite);
        cmd.TransitionTexture(*reflection.tex, State::ShaderResource, State::RenderTarget);
        cmd.TransitionTexture(*sunMap.tex, State::ShaderResource, State::DepthWrite);
        cmd.TransitionTexture(*zBuffer.tex, State::DepthWrite, State::ShaderResource);
        cmd.TransitionTexture(*colorBuffer.tex, State::RenderTarget, State::ShaderResource);
        // Reuse the scene passes and resolve to a small shader-readable texture before drawing any UI.
        // The renderer owns these eight descriptors for its lifetime, even when the window is resized.
        if (tile >= 0) {
            auto &surface = strips.at(tile);
            if (!surface.tex)
                surface.init(r, 320, 180, false, false, true);
            else
                cmd.TransitionTexture(*surface.tex, State::ShaderResource, State::RenderTarget);
            viewport(320, 180);
            target = surface.cpu();
        } else {
            viewport(w, h);
            target = output.cpu();
        }
        cl->OMSetRenderTargets(1, &target, false, nullptr);
        cl->SetGraphicsRootDescriptorTable(2, {colorBuffer.srv.GpuHandle});
        cl->SetGraphicsRootDescriptorTable(3, {zBuffer.srv.GpuHandle});
        cl->SetPipelineState(finish.Get());
        emit(3, 1, 0, 0);
        cmd.TransitionTexture(*colorBuffer.tex, State::ShaderResource, State::RenderTarget);
        cmd.TransitionTexture(*zBuffer.tex, State::ShaderResource, State::DepthWrite);
        if (tile >= 0) {
            cmd.TransitionTexture(*strips[tile].tex, State::RenderTarget, State::ShaderResource);
            check(cmd.Close() && r.ExecuteGraphicsCommandList(cmd, true), "Reel thumbnail");
            return;
        }
        profiler.pass("HUD");
        ImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(), cl);
        profiler.resolveCommands();
        Buffer read;
        unsigned stride = (w * 4 + 255) & ~255;
        if (!capture.empty()) {
            read.init(r, size_t(stride) * h, RHIMemoryUsage::Readback);
            cmd.TransitionTexture(*output.tex, State::RenderTarget, State::CopySource);
            D3D12_TEXTURE_COPY_LOCATION src{}, dst{};
            src.pResource = (ID3D12Resource *)output.tex->GetNativeResource();
            dst.pResource = read.res();
            dst.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
            dst.PlacedFootprint.Footprint = {DXGI_FORMAT_R8G8B8A8_UNORM, w, h, 1, stride};
            cl->CopyTextureRegion(&dst, 0, 0, 0, &src, nullptr);
            cmd.TransitionTexture(*output.tex, State::CopySource, State::RenderTarget);
        }
        const auto submitStart = Timing::Clock::now();
        check(cmd.Close() && r.ExecuteGraphicsCommandList(cmd, !capture.empty()), "GPU submission");
        f.lastFence = r.GetLastGraphicsFenceValue();
        if (profile) {
            profiler.elapsed(Timing::Record, recordStart, submitStart);
            profiler.elapsed(Timing::Submit, submitStart);
            profiler.submitted(f.lastFence);
        }
        if (!capture.empty()) {
            auto *bytes = (unsigned char *)read.map();
            if (capture == "film") {
                filmFrame.resize(w * h * 4);
                for (unsigned y = 0; y < h; y++)
                    memcpy(filmFrame.data() + y * w * 4, bytes + y * stride, w * 4);
            } else if (capture.ends_with(".png")) {
                if (!crop.w || !crop.h)
                    crop = {0,0,w,h};
                check(crop.w<=w && crop.h<=h && crop.x<=w-crop.w && crop.y<=h-crop.h, "Photo rectangle");
                photoSaved = photograph(capture, crop.w, crop.h, stride, bytes + crop.y * stride + crop.x * 4);
            } else {
                ofstream file(capture, ios::binary | (capture.ends_with("Reel.ppm") ? ios::app : ios::trunc));
                file << "P6\n" << w << " " << h << "\n255\n";
                vector<char> row(3 * w);
                for (unsigned y = 0; y < h; y++) {
                    for (unsigned x = 0; x < w; x++)
                        memcpy(row.data() + 3 * x, bytes + y * stride + x * 4, 3);
                    file.write(row.data(), row.size());
                }
            }
            read.unmap();
        }
        const auto presentStart = Timing::Clock::now();
        check(presenter.PresentTexture(*output.tex), "Present");
        if (profile) {
            auto presented = Timing::Clock::now();
            profiler.elapsed(Timing::Present, presentStart, presented);
            profiler.Stats.End(presented);
        }
        r.CollectGarbage();
    }
};
} // namespace star
