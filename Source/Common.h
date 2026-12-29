#pragma once
#include <windows.h>
#include <d3dcompiler.h>
#include <DirectXMath.h>
#include "Mofura/RHI/D3D12SwapChainPresenter.h"
#include "Mofura/Renderer/CameraView.h"
#include "Mofura/Engine/XAudio2AudioDevice.h"
#include <imgui.h>
#include <imgui_impl_win32.h>
#include <imgui_impl_dx12.h>
#include <nlohmann/json.hpp>
#include <fstream>
#include <filesystem>
#include <chrono>
#include <random>
#include <vector>
#include <map>
#include <array>
#include <algorithm>
#include <numbers>
#include <stdexcept>
#include <format>
using namespace std;
using namespace DirectX;
using Microsoft::WRL::ComPtr;
namespace fs = std::filesystem;
using json = nlohmann::json;
constexpr float pi = numbers::pi_v<float>, tau = 2 * pi;
float sat(float x) {
    return clamp(x, 0.f, 1.f);
}
float smooth(float x) {
    x = sat(x);
    return x * x * (3 - 2 * x);
}
float sq(float x) {
    return x * x;
}
struct V {
    float x = 0, y = 0, z = 0;
    V operator+(V b) const { return {x + b.x, y + b.y, z + b.z}; }
    V operator-(V b) const { return {x - b.x, y - b.y, z - b.z}; }
    V operator*(float a) const { return {x * a, y * a, z * a}; }
    V &operator+=(V b) { return *this = *this + b; }
    float length() const { return sqrt(x * x + y * y + z * z); }
    V unit() const { return *this * (1 / max(.00001f, length())); }
    operator Mofura::Renderer::Float3() const { return {x, y, z}; }
};
V cross(V a, V b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
float dot(V a, V b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
V flat(V a) {
    return {a.x, 0, a.z};
}
float dist(V a, V b) {
    return flat(a - b).length();
}
V dir(float a) {
    return {sin(a), 0, cos(a)};
}
float heading(V v) {
    return atan2(v.x, v.z);
}
V mix(V a, V b, float f) {
    return a + (b - a) * f;
}
V rgb(unsigned c) {
    return {((c >> 16) & 255) / 255.f, ((c >> 8) & 255) / 255.f, (c & 255) / 255.f};
}
using Mat = XMMATRIX;
Mat T(V p) {
    return XMMatrixTranslation(p.x, p.y, p.z);
}
Mat S(V s) {
    return XMMatrixScaling(s.x, s.y, s.z);
}
Mat S(float r) {
    return S({r, r, r});
}
Mat X(float a) {
    return XMMatrixRotationX(a);
}
Mat Y(float a) {
    return XMMatrixRotationY(a);
}
Mat Z(float a) {
    return XMMatrixRotationZ(a);
}
V point(V p, Mat m) {
    XMFLOAT3 q;
    XMStoreFloat3(&q, XMVector3TransformCoord(XMVectorSet(p.x, p.y, p.z, 1), m));
    return {q.x, q.y, q.z};
}
void check(bool ok, string what) {
    if (!ok)
        throw runtime_error(what);
}
void hr(HRESULT h) {
    if (FAILED(h))
        throw runtime_error(format("DX12 error {:08X}", (unsigned)h));
}
struct Vertex {
    V p, n;
    uint32_t color;
    Vertex() = default;
    Vertex(V pos, V norm, V c, unsigned id)
        : p(pos), n(norm), color(uint32_t(sat(c.x) * 255) | (uint32_t(sat(c.y) * 255) << 8) |
                                 (uint32_t(sat(c.z) * 255) << 16) | (id << 24)) {}
};
struct Instance {
    XMFLOAT4X4 m;
    Instance(Mat x, V tint, float alpha) {
        XMStoreFloat4x4(&m, XMMatrixTranspose(x));
        m._41 = tint.x;
        m._42 = tint.y;
        m._43 = tint.z;
        m._44 = alpha;
    }
};
struct Batch {
    unsigned start = 0, count = 0, offset = 0;
    vector<Instance> items;
    unsigned scenery = 0;
};
struct PlayerPose {
    bool active = false, studio = false, preview = false, ride = false, glide = false, airborne = false,
         running = false;
    V foot{};
    float yaw = 0, clock = 0, stride = 0, travel = 0, attack = 0, dodge = 0, hurt = 0, rising = 0, saddle = 0;
    int combo = 0, job = 0;
};
struct CastPose {
    int id;
    V foot;
    float yaw, time, pace, motion, attack, saddle, speech;
    bool mounted, armed, speaking;
    V mouth;
};
struct Meshes {
    PlayerPose posed;
    vector<CastPose> cast;
    vector<Vertex> land;
    unsigned landVersion = 0;
    int landX = 0, landZ = 0;
    vector<Vertex> data;
    map<string, Batch, less<>> batches;
    void readPack(const char *path) {
        ifstream in(path, ios::binary);
        check(bool(in), string("Missing mesh pack ") + path);
        char key[32];
        uint32_t n;
        while (in.read(key, 32) && in.read((char *)&n, 4)) {
            check(n < 2000000 && key[31] == 0, "Invalid mesh");
            batches[key] = {unsigned(data.size()), n};
            size_t k = data.size();
            data.resize(k + n);
            check(bool(in.read((char *)&data[k], sizeof(Vertex) * n)), "Truncated mesh");
        }
    }
    void load() {
        readPack("Content/Lumen.mesh");
        check(batches.size() >= 61, "Missing or outdated Content/Lumen.mesh");
        readPack("Content/Moonbay.mesh");
        for (auto k : {"bayCoffer", "bayWreck", "bayCoral", "bayLamp"})
            check(batches.contains(k), "Missing salvage mesh");
        readPack("Content/Convoy.mesh");
        for (auto k : {"duskBarge","duskRam","duskGun","duskCrown","duskMine","duskMaple","duskLight"})
            check(batches.contains(k),"Missing convoy mesh");
        readPack("Content/Angling.mesh");
        for (auto k : {"fin0", "fin1", "fin2", "fin3", "fin4", "fin5", "fin6", "fin7", "fin8",
                       "angFloat", "angPier", "angPrism", "angLotus"})
            check(batches.contains(k), "Missing fishing mesh");
        readPack("Content/Harbor.mesh");
        for (auto k : {"portBase", "portFloor0", "portFloor1", "portFloor2", "portFloor3",
                       "portLens", "portCrown", "portFlag", "portMarket"})
            check(batches.contains(k), "Missing harbor mesh");
        readPack("Content/Sanctum.mesh");
        for (auto k : {"sanFloor", "sanArc", "sanPrism", "sanSun", "sanBase"})
            check(batches.contains(k), "Missing sanctum mesh");
        readPack("Content/Flotilla.mesh");
        for (auto k : {"tideCutter", "tideTender", "tideRaider", "tideFlagship", "tideBuoy"})
            check(batches.contains(k), "Missing escort mesh");
        readPack("Content/Vanguard.mesh");
        for (auto k : {"fortWall0","fortWall1","fortWall2","fortFlue","fortDeck0","fortDeck1","fortDeck2","fortPier","fortGun","fortWheel","fortDam","fortForge","fortMine"})
            check(batches.contains(k), "Missing Vanguard mesh");
        readPack("Content/Ember.mesh");
        for (auto k : {"emberFloor","emberOrbit","emberStar","emberPillar","emberSeal"})
            check(batches.contains(k), "Missing Ember mesh");
        readPack("Content/Redmoon.mesh");
        for (auto k : {"moonHall","moonPalace","moonWatch","moonBasalt","moonMesa","moonPalm","moonCactus","moonCoral","moonGate","moonCrown"})
            check(batches.contains(k), "Missing Redmoon mesh");
        // Only fruit and baskets. The imported kiosk already has a counter at 0.67 m.
        const auto market = batches.at("market");
        vector<Vertex> goods;
        for (unsigned j = market.start; j + 2 < market.start + market.count; j += 3) {
            if (min({data[j].p.y, data[j + 1].p.y, data[j + 2].p.y}) > .96f &&
                max({data[j].p.y, data[j + 1].p.y, data[j + 2].p.y}) < 1.59f)
                goods.insert(goods.end(), data.begin() + j, data.begin() + j + 3);
        }
        check(!goods.empty(), "Missing market goods");
        add("vGoods", goods);
        readPack("Content/Grove.mesh");
        for (auto key : {"grvElm",     "grvCrown",  "grvMaple", "grvFir",    "grvCedar", "grvPine",
                         "grvBamboo",  "grvCane",   "grvHedge", "grvIris",   "grvLily",  "grvSpray",
                         "grvStars",   "grvPot",    "grvUrn",   "grvWest",   "grvEast",  "grvRail",
                         "grvLamp",    "grvDrops",  "grvBell",  "grvTrough", "grvShelf", "grvChest",
                         "grvCounter", "grvBasket", "grvDrum",  "grvCart",   "grvCord"})
            check(batches.contains(key) && batches.at(key).count > 0, "Incomplete Content/Grove.mesh");
        readPack("Content/Reed.mesh");
        for (auto key : {"rdArch", "rdHouse", "rdWatch", "rdStone", "grvSeal", "grvVotive", "grvPole",
                         "grvEntry", "grvShade", "grvPearl", "grvSilk", "grvBeacon"})
            check(batches.contains(key) && batches.at(key).count > 0, "Incomplete Content/Reed.mesh");
        readPack("Content/Quay.mesh");
        for (auto key : {"qHall", "qDeck", "qStep", "qPost", "qScreen"})
            check(batches.contains(key) && batches.at(key).count > 0, "Incomplete Content/Quay.mesh");
        readPack("Content/Vista.mesh");
        for (auto key : {"vBridge", "vShop",  "vHouse",   "vInn",   "vHall",     "vWatch", "vBeacon",
                         "vWall",   "vRound", "vLantern", "vKiosk", "vStand",    "vDoor",  "vScreen",
                         "vKarst",  "vCrag",  "vShelf",   "vTalus", "vPinnacle", "vBluff", "vStone"})
            check(batches.contains(key) && batches.at(key).count > 0, "Incomplete Content/Vista.mesh");
        readPack("Content/Gales.mesh");
        for (auto key : {"gHouse0", "gHouse1", "gHouse2", "gTrim0", "gTrim1", "gTrim2", "gSpire0", "gSpire1",
                         "gSpire2", "gFar0", "gFar1", "gFar2", "gLamp", "gBanner", "gGate", "gWaystone",
                         "gOrbit", "gBloom", "gCourt"})
            check(batches.contains(key), "Missing Wind Range architecture");
        readPack("Content/Highlands.mesh");
        for (auto k : {"windTree","windFir","windSpire","windArc","windCliff","windWheel","windStone","windTower","windRuin","windCache"})
            check(batches.contains(k), "Missing highlands mesh");
        readPack("Content/Belfry.mesh");
        for (auto k : {"bellFloor", "bellBay", "bellIce", "bellStand", "bellGear", "bellGem", "bellCage"})
            check(batches.contains(k), "Missing belfry mesh");
    }
    void add(string key, vector<Vertex> &v) {
        batches[key] = {unsigned(data.size()), unsigned(v.size())};
        data.insert(data.end(), v.begin(), v.end());
        v.clear();
    }
    void draw(string_view key, Mat m, V c = {1, 1, 1}, float alpha = 1) {
        auto it = batches.find(key);
        if (it == batches.end())
            throw runtime_error(string("Missing mesh ") + string(key));
        it->second.items.emplace_back(m, c, alpha);
    }
    void start() {
        posed = {};
        cast.clear();
        for (auto &[k, b] : batches) {
            b.items.clear();
            b.scenery = 0;
        }
    }
};
struct PhotoFrame { unsigned x=0,y=0,w=0,h=0; };
struct Scene {
    Mofura::Renderer::Matrix4 vp, lv;
    XMFLOAT4 eye, sun, right, up, fwd, frame, lights[8]{}, feet{}, weather{}, cloud{}, winter{};
    static constexpr int trackCount=24;
    XMFLOAT4 tracks[trackCount]{}, vault{}, orrery{}, dawn{}, palace{}, transit{}, optics{};
    V pos() const { return {eye.x, eye.y, eye.z}; }
    V forward() const { return {fwd.x, fwd.y, fwd.z}; }
    void camera(V p, V target, V focus, float t, float day, float angle, float fov, float w, float h, float distance = 520) {
        using namespace Mofura::Renderer;
        CameraView cam;
        cam.Position = p;
        cam.Target = target;
        cam.VerticalFovDegrees = fov;
        cam.NearPlane = .09f;
        cam.FarPlane = distance;
        vp = cam.BuildViewProjectionMatrix(w / h);
        V d = (target - p).unit(), r = cross({0, 1, 0}, d).unit(), u = cross(d, r);
        float k = tan(fov * pi / 360);
        r = r * (k * w / h);
        u = u * k;
        right = {r.x, r.y, r.z, 0};
        up = {u.x, u.y, u.z, 0};
        fwd = {d.x, d.y, d.z, 0};
        eye = {p.x, p.y, p.z, t};
        frame = {1 / w, 1 / h, 0, 0};
        weather = {};
        cloud = {};
        winter={};
        vault={};
        orrery={};
        dawn={};
        palace={};
        transit={};
        optics={};
        V a = V{-.74f * cos(angle), .84f, -.48f + .45f * sin(angle)}.unit();
        sun = {a.x, a.y, a.z, day};
        cam.Position = focus + a * 105;
        cam.Target = focus;
        cam.Projection = CameraProjection::Orthographic;
        cam.OrthographicHeight = 96;
        cam.FarPlane = 210;
        lv = cam.BuildViewProjectionMatrix(1);
        for (auto &v : lights)
            v = {0, -30, 0, 0};
    }
    ImVec2 project(V p, float w, float h) const {
        const auto &m = vp;
        float z = p.x * m[3] + p.y * m[7] + p.z * m[11] + m[15];
        if (z <= .01f)
            return {-9999, -9999};
        return {w * .5f * (1 + (p.x * m[0] + p.y * m[4] + p.z * m[8] + m[12]) / z),
                h * .5f * (1 - (p.x * m[1] + p.y * m[5] + p.z * m[9] + m[13]) / z)};
    }
};
