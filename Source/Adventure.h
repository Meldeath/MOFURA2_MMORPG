#pragma once
#include "Town.h"
#include "Portrait.h"
#include "Halls.h"
#include "Festival.h"
#include "MoonGarden.h"
#include "Solstice.h"
#include "StormRecord.h"
#include "Sanctum.h"
struct Sound {
    Mofura::XAudio2AudioDevice device;
    map<string, Mofura::WavAudioData> clips;
    vector<uint64_t> playing;
    uint64_t music = 0, water = 0, fire = 0, breeze = 0, cascade = 0, rain = 0, thunder = 0, groveBed = 0,
             wintry = 0;
    bool muted = false;
    bool playbackRequested = false;
    ULONGLONG retryAfter = 0;
    ofstream score;
    float recordAt = 0;
    void init(bool quiet) {
        for (auto &f : fs::directory_iterator("Content/Sound")) {
            if (f.path().extension() != ".wav")
                continue;
            string error;
            auto d = Mofura::WavAudioData::LoadPcm(f.path(), error);
            check(d.IsValid(), error);
            clips[f.path().stem().string()] = std::move(d);
        }
        for (const char *name :
             {"haven",    "river",  "step",   "hoof",      "accept",   "menu",      "mend",      "glide",
              "slash",    "bolt",   "impact", "nova",      "string",   "frost",     "rumble",    "comet",
              "swallows", "rocket", "bloom",  "perfect",   "finisher", "riposte",   "harp",      "door",
              "song",     "fire",   "whale",  "breeze",    "cascade",  "belfry",    "rain",      "thunder",
              "grove",    "facet",  "align",  "resonance", "snowstep", "midwinter", "windchime", "sleigh",
              "starwind", "paddle", "sluice", "ratchet",   "unfold",   "bayPing",   "bayHook",
              "convoyGun", "convoyWard", "lakeSplash", "lakeReel",
              "harborFoam", "harborGate", "riftCall", "riftBreak", "frostParry", "frostGale", "emberWind", "emberCrack", "siegeDive", "siegeWard"})
            check(clips.contains(name), format("Missing audio {}", name));
        playbackRequested = !quiet;
        reconnect();
    }
    void reconnect() {
        if (!playbackRequested || device.IsInitialized() || GetTickCount64() < retryAfter)
            return;
        retryAfter = GetTickCount64() + 5000;
        if (!device.Initialize())
            return;
        music = device.Play(clips.at("haven"), {muted ? 0.f : .255f, 1, true});
        water = device.Play(clips.at("river"), {0, 1, true});
        fire = device.Play(clips.at("fire"), {0, 1, true});
        breeze = device.Play(clips.at("breeze"), {0, 1, true});
        cascade = device.Play(clips.at("cascade"), {0, 1, true});
        rain = device.Play(clips.at("rain"), {0, 1, true});
        groveBed = device.Play(clips.at("grove"), {0, 1, true});
        wintry = device.Play(clips.at("midwinter"), {0, 1, true});
        thunder = 0;
        if (!wintry || !groveBed || !music || !water || !fire || !breeze || !cascade || !rain)
            device.Shutdown();
    }
    void play(string key, float volume = .5f, float pitch = 1) {
        if (score.is_open())
            score << recordAt << " " << key << " " << volume << " " << pitch << "\n";
        if (!muted && device.IsInitialized()) {
            playing.push_back(device.Play(clips.at(key), {volume, pitch, false}));
            if (key == "thunder")
                thunder = playing.back();
        }
    }
    uint64_t voyageVoice = 0;
    float lastVoyage = -1;
    double voiceOrigin = 0;
    Mofura::WavAudioData voyageTail;
    void airship(bool active, bool hold, float seconds) {
        if (!device.IsInitialized()) {
            voyageVoice = 0;
            return;
        }
        if (active) {
            device.SetVolume(music, 0);
            device.SetVolume(wintry, 0);
            device.SetVolume(groveBed, 0);
        }
        bool play = active && !hold && !muted;
        double now = chrono::duration<double>(chrono::steady_clock::now().time_since_epoch()).count();
        if (voyageVoice && (!play || seconds < lastVoyage || abs(now - voiceOrigin - seconds) > .21)) {
            device.Stop(voyageVoice);
            voyageVoice = 0;
        }
        if (play && !voyageVoice) {
            const auto &clip = clips.at("starwind");
            size_t index = size_t(seconds * clip.SampleRate) * clip.BlockAlign();
            if (index < clip.PcmBytes.size()) {
                voyageTail.Channels = clip.Channels;
                voyageTail.SampleRate = clip.SampleRate;
                voyageTail.BitsPerSample = clip.BitsPerSample;
                voyageTail.PcmBytes.assign(clip.PcmBytes.begin() + index, clip.PcmBytes.end());
                voiceOrigin = now - seconds;
                voyageVoice = device.Play(voyageTail, {.45f, 1, false});
            }
        }
        lastVoyage = seconds;
    }
    void precipitation(float level, bool winter, float garden) {
        if (!device.IsInitialized())
            return;
        device.SetVolume(rain, muted ? 0.f : .48f * level);
        device.SetVolume(wintry, muted || !winter ? 0 : .423f * (1 - garden));
        if (winter)
            device.SetVolume(music, 0);
        if (thunder && (muted || level < .01f)) {
            device.Stop(thunder);
            erase(playing, thunder);
            thunder = 0;
        }
    }
    void update(V p, Hall room = Hall::Outside, float cave = 0, bool sea = false, bool court = false, float glide = -1) {
        reconnect();
        if (!device.IsInitialized())
            return;
        float garden = sea ? 0 : room == Hall::Outside ? max(cave, lunar::influence(p)) : 0;
        device.SetVolume(groveBed, muted ? 0 : .48f * garden);
        device.SetVolume(music, muted ? 0 : room == Hall::Outside ? .255f * (1 - .82f * garden) : .116f);
        device.SetVolume(fire, muted || room != Hall::Inn ? 0 : .31f);
        float riverD = abs(p.x - river(p.z));
        float outside = muted || room != Hall::Outside ? 0.f : 1.f;
        device.SetVolume(water,
                         sea ? outside * .22f : outside * .24f * lerp(sat(1 - riverD / 16), .79f, cave));
        device.SetVolume(breeze, outside * (1 - cave) * (.074f + .19f * smooth((abs(p.x) - 13) / 20)));
        device.SetVolume(cascade, sea ? 0 : outside * .58f * smooth(1 - dist(p, {32, 0, 59}) / 32));
        if (glide >= 0) {
            device.SetVolume(music, outside * .217f);
            device.SetVolume(groveBed, 0);
            device.SetVolume(water, 0);
            device.SetVolume(breeze, outside * (.12f + .37f * glide));
            device.SetVolume(cascade, outside * (.058f + .11f * glide));
        }
        if (court) {
            float sky = 1 - smooth((p.z + 3) / 7);
            device.SetVolume(water, outside * .145f * sky);
            device.SetVolume(breeze, outside * (.02f + .14f * sky));
            device.SetVolume(cascade, outside * .18f * sky);
        }
        erase_if(playing, [&](auto id) {
            if (device.IsPlaying(id))
                return false;
            if (thunder == id)
                thunder = 0;
            device.Stop(id);
            return true;
        });
    }
};
constexpr const char *races[] = {"해솔족", "은하 엘프", "산맥족", "서리뿔족", "달여우족"};
constexpr const char *jobs[] = {"서약 기사", "별무리 술사", "바람 추적자"};
constexpr const char *mounts[] = {"설원 사슴", "적갈 군마", "바위 산양", "노을 여우", "검은 들소", "달빛 토끼"};
constexpr const char *allies[] = {"루엔", "이솔", "하진"};
constexpr const char *orders[] = {"균형", "집중 공격", "집결"};
constexpr unsigned dyes[] = {0x215796, 0xab2837, 0x186653, 0x643a8e, 0xe8ded2};
constexpr const char *skillNames[][4] = {{"가르기", "섬광 돌진", "태양의 심판", "수호 기도"},
                                         {"빛의 화살", "빙결 파동", "별의 낙하", "치유의 샘"},
                                         {"속사", "폭발 화살", "바람 폭풍", "숲의 숨결"}};
enum Task { Talk, Find, Hunt, Ride, Fly, Seal, Boss };
struct Quest {
    string title, who, detail, line;
    V pos;
    Task kind;
    int need = 1;
};
const vector<Quest> quests = {
    {"별이 떨어진 길", "마을지기 유리", "유리와 대화하기",
     "새벽에 별 하나가 강 건너로 떨어졌어요.\n샛길에 남은 파편을 찾아 주실래요?", land(-2.6f, 7), Talk},
    {"첫 번째 빛", "별의 조각", "푸른 파편 조사하기",
     "조각에서 작은 노랫소리가 난다.\n여관 앞에서 들려오는 피리 소리와 닮았다.", land(-5.6f, 12), Find},
    {"여관의 검객", "검객 루엔", "루엔을 파티에 초대하기",
     "그 소리, 나도 들었어. 신호를 보내면 내가 앞을 맡지.\n목장에 들러 내 사슴을 데려가자.", land(-6.3f, 16.8f),
     Talk},
    {"여섯 발자국", "목동 아린", "목동에게 탈것 받기",
     "바람을 타는 아이들이에요. R로 부르고 T로 바꿔 보세요.\n풍차까지 먼저 가는 쪽이 이기는 겁니다!",
     land(-4.8f, 24), Talk},
    {"풍차를 향해", "풍차 언덕", "탈것에 올라 풍차로 이동", "풍차 아래서 다급한 목소리가 들린다.", land(-25, 18),
     Ride},
    {"밀밭의 불청객", "목초지 멧돼지", "멧돼지 세 마리 처치", "", land(-29, 25), Hunt, 3},
    {"물길의 전령", "술사 이솔", "이솔과 합류하기",
     "멧돼지들이 달아나니 숲이 조용해졌군요.\n폭포가 흐르는 쪽으로 가요. 제가 치료를 맡을게요.", land(-18, 32),
     Talk},
    {"돌다리 건너", "동쪽 초소", "다리 동쪽의 탐색자 만나기",
     "왜 이렇게 늦었어? 폭포 옆에서 별빛을 봤어.\n내가 길을 지킬 테니 가까이 가 봐.", land(45, 32), Talk},
    {"물보라 속에서", "폭포의 인장", "폭포 옆 인장 깨우기",
     "깨진 인장 너머로 차가운 바람이 불어온다.\n검은 가시가 돋은 짐승들이 다가온다.", land(43, 48), Seal},
    {"어둠의 가시", "가시 짐승", "가시 짐승 네 마리 처치", "", land(54, 46), Hunt, 4},
    {"하늘로 가는 문", "상승 기류", "기류에서 날개 펼치기",
     "돌기둥을 타고 하늘로 솟아오른다.\n공중에서 Space를 눌러 다시 날개를 펼칠 수 있다.", land(58, 52), Fly},
    {"고리의 심장", "해질녘 제단", "제단에 파편 돌려놓기",
     "돌이 울기 시작한다. 거대한 형체가 잠에서 깨어났다.\n붉은 원이 퍼지면 Q로 피하자.", land(67, 62), Seal},
    {"황혼의 거인", "봉인 수호자", "수호자 처치하기", "", land(72, 69), Boss},
    {"별을 품은 자", "온전한 별", "수호자의 별 회수하기",
     "별이 손바닥에서 온기를 되찾았다.\n이제 왕성으로 돌아갈 때다.", land(72, 69), Find},
    {"왕성으로", "성문 파수꾼", "북쪽 성문에 별 전달하기",
     "당신 덕분에 별이 돌아왔군요.\n가장 높은 첨탑 아래서 왕실 천문관이 기다리고 있습니다.", land(-3, 78), Talk},
    {"바람의 서약", "천문관 세아", "천문관과 대화하기",
     "저 하늘의 별은 이 땅을 기억해요. 오늘부터는 당신의 이름도요.\n왕국의 길은 언제나 당신에게 열려 있습니다.",
     land(-4, 102), Talk}};
struct Enemy {
    V home, p;
    WalkPlan walk;
    int type;
    float hp, maxhp, cd = 0, dead = 0, hit = 0, wind = 0, yaw = pi;
    float pace = 0, motion = 0, recoil = 0, chill = 0;
    int strikes = 0;
    bool counterWindow = false;
    bool comet = false;
    V strike{};
    Enemy(V v, int k) : home(v), p(v), type(k), hp(k == 2 ? 1540.f : k == 1 ? 146.f : 83.f), maxhp(hp) {}
    float radius() const { return type == 2 ? 5.4f : 2.3f; }
    float blast() const { return comet ? 3.85f : radius(); }
    bool enraged() const { return type == 2 && hp < maxhp * .5f; }
};
struct Companion {
    V p;
    float hp = 100, cd = 0, yaw = 0, pace = 0, atk = 0;
    bool running = false;
    WalkPlan walk;
    bool mounted = false, fleeing = false;
    int warning = -1;
    float stride = 0;
    V refuge;
};
struct Effect {
    V p, q, color;
    float elapsed, duration;
    int type;
};
struct Floater {
    V p;
    string text;
    unsigned color;
    float age = 0;
    int lane = 0;
};
struct Profile {
    string name = "루카";
    int race = 1, body = 0, job = 0, dye = 0, mount = 0, quest = 0, count = 0, xp = 0, coins = 0, potions = 3,
        upgrade = 0;
    int delivery = 0, bread = 0, formation = 0;
    bool tracking = false;
    int song = 0;
    bool whale = false, seeking = false;
    int mirrors = 0;
    bool gardenGuide = false;
    Appearance style;
    V p = land(0, 0);
    NLOHMANN_DEFINE_TYPE_INTRUSIVE_WITH_DEFAULT(Profile, name, race, body, job, dye, mount, quest, count, xp,
                                                coins, potions, upgrade, delivery, bread, formation, tracking,
                                                song, whale, seeking, style, mirrors, gardenGuide)
};
struct Controls {
    float side = 0, forward = 0, turn = 0, pitch = 0, zoom = 0;
    bool use = false, jump = false, dash = false, ride = false, cycle = false, tab = false, run = false,
         potion = false, trade = false, guide = false, order = false;
    bool skills[4]{};
    bool hall = false, pet = false, garden = false, interrupt = false, guard = false;
    int tone = 0;
};
struct JourneyState {
    struct Trial {
        bool active = false;
        int result = 0, perfect = 0, finishers = 0, damage = 0;
        float time = 0;
        Profile selection{};
    } trial;
    struct Strike {
        int foe = -1, job = 0, skill = 0;
        float delay = 0, power = 0;
        V center, hue;
        V source{}, chargeGoal{};
        float duration = .18f;
        int link = 0;
        bool charging = false, launched = false;
        float age() const { return duration - delay; }
        float release() const { return job == 0 ? .075f : .11f; }
        V origin() const {
            V d = flat(center - source).unit();
            return source + d * .77f + V{0, job == 1 ? 1.84f : 1.36f, 0} +
                   cross({0, 1, 0}, d) * (job == 2 ? .16f : .27f);
        }
    };
    Strike strike;
    array<Strike, 3> support{};
    float counter = 0, chainTime = 0, flinch = 0, confirm = 0, dodgeCue = 0;
    int chain = 0, stance = 0;
    void resetCombat() {
        strike = {};
        support = {};
        counter = chainTime = flinch = confirm = dodgeCue = 0;
        chain = stance = 0;
        for (auto &e : enemies)
            e.counterWindow = false;
    }
    lunar::Animation lunarMotion;
    solstice::Tracks trailSnow;
    Festival festival;
    float nextSong = 1.54f;
    bool merchant = false;
    float talkTime = 0;
    vector<V> trail;
    V trailStart{}, trailEnd{};
    int trailQuest = -1;
    float trailTime = 0;
    Profile hero;
    Companion party[3];
    vector<Enemy> enemies;
    vector<Effect> effects;
    vector<Floater> numbers;
    vector<string> log;
    int target = -1, spell = 0;
    bool riding = false, glide = false, grounded = true, running = false, dialog = false, testing = false;
    float yaw = 0, pitch = .213f, zoom = 6.15f, face = 0, clock = 0, solar = 0, pace = 0, speed = 0, vertical = 0,
          attack = 0, step = 0, shake = 0, dodge = 0, evade = 0;
    float health = 210, mana = 100, cd[4]{}, toastTime = 0, saveTime = 0, rest = 0;
    float strideBlend = 0;
    V dashDir;
    string toast;
    bool saved = false;
};
#include "Highlands.h"
struct Adventure : JourneyState {
    Valley world;
    lunar::Garden garden;
    Navigation nav;
    Town town;
    Halls room;
    Sound sound;
    storm::Record stormRecord;
    eclipse::Archive sanctum, belfry;
    eclipse::Run raid;
    unique_ptr<JourneyState> suspended;
#include "SanctumFight.inl"
#include "BelfryFight.inl"
#include "HighlandPlay.inl"
    fs::path file = "Saved/Journey.json";
    static fs::path slotFile(int slot, bool validation = false) {
        return fs::path(validation ? "Saved/Validation" : "Saved") /
               (slot == 0 ? string("Journey.json") : format("Journey-{}.json", slot + 1));
    }
    int level() const { return 1 + hero.xp / 140; }
    int manaRate() const { return 8 + (!trial.active && stormRecord.port.restored() ? 2 : 0); }
    int maxHP() const {
        return 160 + level() * 15 + (hero.job == 0 ? 35 : 0) + (trial.active ? 0 : stormRecord.bonus());
    }
    int alliesCount() const { return int(hero.quest >= 3) + int(hero.quest >= 7) + int(hero.quest >= 8); }
    bool done() const { return hero.quest >= int(quests.size()); }
    bool celebrates() const { return done() || !pending(); }
    void celebrate() {
        if (celebrates()) {
            festival.start();
            sound.play("accept", .37f, 1.32f);
        } else
            say("별맞이 잔치 배달 또는 메인 여정을 완료하세요");
    }
    const Quest &quest() const { return quests[min(int(quests.size()) - 1, hero.quest)]; }
    bool pending() const { return hero.delivery < int(contacts.size()); }
    bool tracking() const { return !hero.gardenGuide && !hero.seeking && hero.tracking && pending(); }
    Hall destination() const { return hero.song == 0 ? Hall::Inn : Hall::Observatory; }
    Hall nearby() const {
        if (!trial.active && grounded && !dialog)
            for (Hall h : {Hall::Inn, Hall::Observatory})
                if (dist(hero.p, entrance(h)) < 2.54f && abs(hero.p.y - entrance(h).y) < 2.32f)
                    return h;
        return Hall::Outside;
    }
    const Contact &contact() const { return contacts[min(hero.delivery, 2)]; }
    bool canTrade() const {
        return pending() && grounded && dist(hero.p, contact().p) < 3.4f && canHit(hero.p, contact().p);
    }
    bool portrait() const { return dialog && (merchant || quest().kind == Talk); }
    V speakerPos() const { return merchant ? contact().p : quest().pos; }
    Look speakerLook() const { return merchant ? contact().look : questLook(hero.quest); }
    void dismiss() {
        dialog = false;
        merchant = false;
        talkTime = 0;
    }
    void eat() {
        if (hero.bread <= 0 || health >= maxHP() && mana >= 100)
            return;
        hero.bread--;
        health = float(maxHP());
        mana = 100;
        sound.play("mend");
        say("별빵 · 체력과 마력을 모두 회복했습니다");
        save();
    }
    bool nearQuest() const {
        return !done() && dist(hero.p, quest().pos) < 3.6f && abs(hero.p.y - quest().pos.y) < 4.5f;
    }
    bool usable() const {
        return nearQuest() && quest().kind != Hunt && quest().kind != Boss && quest().kind != Ride;
    }
    bool visible(const Enemy &e) const {
        if (raid.active)
            return e.type != 2 || !raid.binds();
        return e.type != 2 || hero.quest == 12 || done();
    }
    bool wanted(const Enemy &e) const {
        return !done() && ((hero.quest == 5 && e.type == 0) || (hero.quest == 9 && e.type == 1) ||
                           (hero.quest == 12 && e.type == 2));
    }
    V objective() const {
        V q = quest().pos;
        float minD = 10000;
        for (auto &e : enemies)
            if (wanted(e) && e.hp > 0 && dist(hero.p, e.p) < minD) {
                q = e.p;
                minD = dist(hero.p, e.p);
            }
        return q;
    }
    void guide() {
        if ((done() && !tracking() && !hero.seeking && !hero.gardenGuide) || !grounded) {
            trail.clear();
            trailQuest = -1;
            return;
        }
        V dest = hero.gardenGuide ? lunar::goal(hero.mirrors)
                 : hero.seeking   ? entrance(destination())
                 : tracking()     ? contact().p
                                  : objective();
        int key = hero.gardenGuide ? 100 + hero.mirrors
                  : hero.seeking   ? 64 + hero.song
                  : tracking()     ? 32 + hero.delivery
                                   : hero.quest;
        if (trailQuest == key &&
            (clock < trailTime || (dist(hero.p, trailStart) < 1.35f && dist(dest, trailEnd) < 1.5f)))
            return;
        trailQuest = key;
        trailTime = clock + .24f;
        trailStart = hero.p;
        trailEnd = dest;
        // Keep the long route on the north road, away from porches and market awnings.
        if (hero.seeking && destination() == Hall::Observatory && hero.p.z > 6 && hero.p.z < 104 &&
            abs(hero.p.x - road(hero.p.z)) < 10) {
            vector<V> paved;
            V from = hero.p;
            auto append = [&](V p) {
                if (world.clearWalk(from, p, .34f))
                    paved.push_back(p);
                else {
                    auto path = nav.find(world, from, p);
                    if (path.empty() || dist(path.back(), p) > .38f)
                        return false;
                    paved.insert(paved.end(), path.begin(), path.end());
                }
                from = p;
                return true;
            };
            bool ok = true;
            for (float z : {18.f, 29.f, 39.f, 50.f, 61.f, 70.f, 75.f, 82.f, 95.f, 103.f})
                if (z > hero.p.z + 1.7f && !append(land(z >= 75 ? -4.86f : road(z), z))) {
                    ok = false;
                    break;
                }
            if (ok && append(dest)) {
                trail = std::move(paved);
                return;
            }
        }
        trail = nav.find(world, hero.p, dest);
    }
    bool canHit(V from, V to) const { return world.sight(from + V{0, 1.24f, 0}, to + V{0, 1, 0}); }
    string zone() const {
        V p = hero.p;
        if (dist(p, aerie::dock) < 17)
            return "별바람 비행항";
        if (dist(p, lunar::center) < 18.5f)
            return "달숨 정원";
        if (p.z > 74 && p.x < 20)
            return "아스텔 왕성";
        if (p.x > 58 && p.z > 53)
            return "황혼의 제단";
        if (abs(p.x - quay::x) < quay::half + .23f && abs(p.z - quay::z) < quay::half + .23f)
            return "물안개정";
        if (reed::atWatch(p.x, p.z))
            return "동쪽 초소";
        if (p.x > 37 && p.z > 39)
            return "별안개 폭포";
        if (p.x > 37)
            return "가시숲 동쪽 길";
        if (abs(p.x - river(p.z)) < 10)
            return "달물 강";
        if (p.x < -20)
            return "풍차 목초지";
        return "해오름 마을";
    }
    void say(string s) {
        if (toastTime > .85f && toast == s)
            return;
        toast = s;
        toastTime = 2.75f;
        log.push_back(s);
        if (log.size() > 4)
            log.erase(log.begin());
    }
    void resetParty() {
        for (int j = 0; j < 3; j++) {
            V p = hero.p + dir(yaw + pi / 2) * ((j == 0 ? -1.f : 1.f) * (1.81f + (j == 2 ? 1.4f : 0))) -
                  dir(yaw) * 1.6f;
            party[j] = {nav.snap(world, p)};
            party[j].yaw = yaw;
        }
    }
    void init() {
        nav.build(world);
        town.build(world, nav);
        for (int j = 0; j < 8; j++) {
            V p = land(-25 - j % 4 * 2.5f, 23 + j / 4 * 4.f);
            enemies.emplace_back(p, 0);
            enemies.emplace_back(land(49 + j % 4 * 3.f, 42 + j / 4 * 5.f), 1);
        }
        enemies.emplace_back(land(72, 69), 2);
        resetParty();
    }
    void setTrial(bool start) {
        Profile choice = trial.active ? trial.selection : hero;
        trial = {};
        trial.active = start;
        trial.selection = choice;
        hero = choice;
        dismiss();
        festival = {};
        effects.clear();
        numbers.clear();
        log.clear();
        trail.clear();
        target = -1;
        trailQuest = -1;
        strideBlend = attack = dodge = evade = shake = toastTime = saveTime = rest = pace = step = speed =
            vertical = 0;
        for (float &remaining : cd)
            remaining = 0;
        running = riding = glide = false;
        grounded = true;
        face = yaw = solar = 0;
        pitch = .213f;
        zoom = 6.15f;
        for (auto &enemy : enemies)
            enemy = Enemy(enemy.home, enemy.type);
        resetCombat();
        if (start) {
            hero.p = land(72, 60.5f);
            hero.quest = 12;
            hero.xp = 980;
            hero.potions = 3;
            hero.coins = 0;
            hero.upgrade = 0;
            hero.tracking = false;
            hero.gardenGuide = false;
            hero.formation = 0;
            target = int(enemies.size()) - 1;
            pitch = .245f;
            zoom = 7.45f;
        }
        health = float(maxHP());
        mana = 100;
        resetParty();
        sound.update(hero.p);
    }
    bool writeRecord(const json &j) {
        if (trial.active || (testing && file.parent_path() != fs::path("Saved/Validation")))
            return false;
        auto tmp = file;
        tmp.replace_extension(".tmp");
        ofstream out(tmp);
        out << j.dump(2);
        out.close();
        return out.good() && MoveFileExW(tmp.c_str(), fs::path(file).c_str(),
                                         MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
    }
    void save() {
        if (trial.active || (testing && file.parent_path() != fs::path("Saved/Validation")))
            return;
        json j = hero;
        j["location"] = {hero.p.x, hero.p.z};
        j["version"] = 1;
        saved = writeRecord(j);
        if (!saved)
            say("저장 실패 · Saved 폴더 확인");
        saveTime = 0;
    }
    bool readProfile(const fs::path &path, Profile &result) const {
        try {
            auto j = json::parse(ifstream(path));
            auto p = j.get<Profile>();
            if (j.at("version") != 1 || p.name.empty() || p.name.size() > 60 || unsigned(p.quest) > 16 ||
                unsigned(p.job) > 2 || unsigned(p.race) > 4 || unsigned(p.body) > 1 || unsigned(p.dye) > 4 ||
                unsigned(p.mount) > 5 || unsigned(p.xp) > 1000000 || unsigned(p.upgrade) > 6 ||
                unsigned(p.delivery) > 3 || unsigned(p.bread) > 3 || unsigned(p.formation) > 2 ||
                !p.style.valid() || unsigned(p.song) > 2 || (p.whale && p.song != 2) || !lunar::valid(p.mirrors) ||
                (p.gardenGuide && p.seeking))
                return false;
            p.p = land(clamp(j.at("location")[0].get<float>(), -64.f, 94.f),
                       clamp(j.at("location")[1].get<float>(), -38.f, 131.f));
            if (!world.walkable(p.p))
                p.p = nav.snap(world, p.p);
            result = p;
            return true;
        } catch (...) {
            return false;
        }
    }
    bool load() {
        if (!readProfile(file, hero))
            return false;
        health = float(maxHP());
        resetParty();
        return true;
    }
    // Separate from all three campaign slots. Only the first visit starts on the bridge.
    void openEastWatch(const fs::path &record, bool resume) {
        file = record;
        if (resume) {
            check(load(), "Cannot load EastWatch.json. The original file was left intact.");
            yaw = done() ? pi * .5f : heading(quest().pos - hero.p);
        } else {
            hero = Profile{};
            hero.quest = 7;
            hero.xp = 7 * 84 + 3 * 14;
            hero.coins = 7 * 26 + 3 * 7;
            hero.potions++;
            hero.p = land(35.37f, 32);
            yaw = pi * .5f;
        }
        face = yaw;
        pitch = !resume || (hero.quest == 7 && hero.p.x < 41) ? -.093f : .13f;
        zoom = 6.18f;
        health = float(maxHP());
        resetParty();
        say("동쪽 초소  ·  별도 여정");
    }
    void complete() {
        if (done())
            return;
        int old = level();
        int bonus = quest().kind == Boss ? 270 : 84;
        hero.xp += bonus;
        hero.coins += 26;
        hero.count = 0;
        hero.quest++;
        dialog = false;
        if (done())
            festival.start();
        if (old != level()) {
            health = float(maxHP());
            mana = 100;
        }
        sound.play("accept");
        say(done() ? "바람의 서약 완료  ·  자유 탐험"
                   : format("의뢰 완료   +{} XP    +26 G{}", bonus, old != level() ? "   레벨 상승!" : ""));
        if (hero.quest == 3 || hero.quest == 7 || hero.quest == 8)
            resetParty();
        effects.push_back({hero.p, {}, rgb(0xffd36b), 0, 1.1f, 2});
        save();
    }
    void interact() {
        if (dialog && merchant) {
            dismiss();
            if (!canTrade())
                return;
            hero.delivery++;
            hero.tracking = pending();
            if (!pending()) {
                hero.coins += 90;
                hero.bread += 3;
                festival.start();
                say("별맞이 잔치 완료    +90 G    별빵 × 3");
            } else
                say(hero.delivery == 1 ? "밀가루 주문서 획득  ·  풍차로" : "밀가루 획득  ·  왕성 시장으로");
            sound.play("accept");
            effects.push_back({hero.p, {}, rgb(0x74f7d1), 0, .86f, 2});
            save();
            return;
        }
        if (dialog) {
            complete();
            return;
        }
        if (!usable())
            return;
        if (quest().kind == Fly) {
            yaw = heading(quests[11].pos - hero.p);
            vertical = 9.8f;
            grounded = false;
            riding = false;
            glide = true;
            sound.play("glide");
            complete();
        } else {
            dialog = true;
            merchant = false;
            talkTime = 0;
            sound.play("menu", .27f);
        }
    }
    void travel(V p) {
        if (room.inside())
            leaveHall();
        dismiss();
        resetCombat();
        effects.clear();
        numbers.clear();
        hero.p = p;
        trailQuest = -1;
        resetParty();
        vertical = 0;
        grounded = true;
        glide = false;
        target = -1;
        running = false;
        evade = 0;
        sound.play("glide");
        say(zone());
        save();
    }
    void consume() {
        if (hero.potions <= 0 || health >= maxHP())
            return;
        hero.potions--;
        health = min(float(maxHP()), health + 95);
        sound.play("mend");
        say("생명 물약  +95");
    }
    void damage(int i, float value, bool empowered = false) {
        auto &e = enemies[i];
        if (e.hp <= 0)
            return;
        if (raid.active && e.type == 2) {
            if (raid.binds())
                return;
            if (raid.stun > 0)
                value = round(value * 1.4f);
            float floor = raid.seals == 0 ? .66f : raid.seals == 1 ? .33f : 0.f;
            value = min(value, max(0.f, e.hp - e.maxhp * floor));
            if (value <= 0)
                return;
        }
        e.hp -= value;
        e.hit = .2f;
        int nearHits = 0;
        for (auto &n : numbers)
            if (n.age < .29f && dist(n.p, e.p) < 1.6f)
                nearHits++;
        numbers.push_back({e.p + V{0, e.type == 2 ? 4.36f : 1.22f, 0},
                           to_string(int(value)) + (empowered ? "!" : ""), empowered ? 0x70fff4u : 0xffdd83u, 0,
                           nearHits % 5});
        if (e.hp > 0)
            return;
        e.hp = 0;
        e.dead = 24;
        e.wind = 0;
        e.counterWindow = false;
        if (target == i)
            target = -1;
        if (raid.active) {
            if (e.type == 2)
                finishSanctum(true, raid.frost.on ? "서리 동력핵 파괴" : "일식의 수호자 격파");
            else {
                if (e.type == 3)
                    ++raid.shattered;
                sound.play(e.type == 3 ? "riftBreak" : "impact", .36f, 1.21f);
                effects.push_back({e.p, {}, rgb(0xd378ff), 0, .64f, 8});
            }
            return;
        }
        if (trial.active) {
            if (e.type == 2) {
                trial.result = 1;
                sound.play("accept", .58f);
            }
            return;
        }
        hero.coins += 7;
        hero.xp += 14;
        if ((hero.xp / 14) % 3 == 0)
            hero.potions++;
        effects.push_back({e.p, {}, rgb(0xffcc64), 0, .82f, e.type == 2 ? 2 : 8});
        if (wanted(e) && ++hero.count >= quest().need)
            complete();
    }
    int closest(float radius, bool cycle = false) {
        int best = -1;
        for (int k = 0; k < int(enemies.size()); k++) {
            int i = cycle ? (target + 1 + k) % int(enemies.size()) : k;
            auto &e = enemies[i];
            if (!visible(e) || e.hp <= 0)
                continue;
            float d = dist(e.p, hero.p);
            if (d < radius && abs(e.p.y - hero.p.y) < 7 && canHit(hero.p, e.p)) {
                best = i;
                radius = d;
                if (cycle)
                    break;
            }
        }
        return best;
    }
    void cast(int id) {
        static constexpr float cost[] = {0, 17, 33, 26}, wait[] = {.54f, 3.2f, 6.2f, 10};
        if (cd[id] > 0 || attack > .25f || mana < cost[id] || glide || strike.foe >= 0)
            return;
        int j = hero.job;
        if (id == 3) {
            health = min(float(maxHP()), health + (!trial.active && belfry.earned(0) ? 110 : 86));
            for (auto &f : party)
                f.hp = 100;
            effects.push_back({hero.p, {}, rgb(0x5affb9), 0, 1.15f, 2});
            sound.play("mend");
        } else {
            float reach = j == 0 ? (id == 0 ? 3.85f : 8.5f) : 21.f;
            if (target < 0 || enemies[target].hp <= 0 || !visible(enemies[target]) ||
                dist(enemies[target].p, hero.p) > reach || !canHit(hero.p, enemies[target].p))
                target = closest(reach);
            if (target < 0 && id != 0) {
                say("사거리 안에 적이 없습니다");
                return;
            }
            V center = target < 0 ? hero.p + dir(face) * 2 : enemies[target].p;
            face = heading(center - hero.p);
            riding = false;
            stance = id == 0 && target >= 0 && chainTime > 0 ? chain % 3 + 1 : id == 0 ? 1 : 0;
            unsigned c[3][3] = {
                {0xffda79, 0x9aeaff, 0xff7e32}, {0x7ceaff, 0x43afff, 0xc079ff}, {0x79ffce, 0xff963b, 0x57fdae}};
            V hue = rgb(c[j][id]);
            float power = (j == 0   ? 32.f
                           : j == 1 ? 26.f
                                    : 25.f) *
                          (1 + hero.upgrade * .126f + level() * .055f) *
                          (id == 0   ? 1
                           : id == 1 ? 1.93f
                                     : 3.7f);
            if (target >= 0) {
                strike = {target, j, id, .18f, power, center, hue, hero.p};
                strike.link = stance;
                if (j != 0)
                    strike.delay = strike.duration = .18f + max(0.f, dist(hero.p, center) - 6) * .0103f;
                if (j == 0 && id == 1 && grounded) {
                    V q = hero.p + dir(face) * max(0.f, dist(hero.p, center) - 1.6f);
                    if (!world.clearWalk(hero.p, q)) {
                        strike = {};
                        say("돌진할 길이 막혔습니다");
                        return;
                    }
                    strike.charging = true;
                    strike.chargeGoal = q;
                }
            } else {
                sound.play(j == 0 ? "slash" : j == 2 ? "string" : "bolt", .32f);
                effects.push_back({hero.p + V{0, 1.34f, 0}, center + V{0, .88f, 0}, hue, 0, .36f,
                                   j == 0   ? 3
                                   : j == 1 ? 0
                                            : 4});
            }
        }
        spell = id;
        cd[id] = id == 0 && j == 2 ? .38f : wait[id];
        mana -= cost[id];
        attack = .47f;
    }
    void resolve(Strike &hit, float dt, int member = -1) {
        if (hit.foe < 0)
            return;
        auto &locked = enemies[hit.foe];
        bool player = member < 0;
        if ((!player && (hero.formation == 2 || party[member].hp <= 0)) || !visible(locked) || locked.hp <= 0) {
            hit = {};
            return;
        }
        hit.delay -= dt;
        hit.center = locked.p;
        if (!hit.launched && hit.age() >= hit.release()) {
            hit.launched = true;
            if (player)
                sound.play(hit.job == 0   ? "slash"
                           : hit.job == 2 ? "string"
                                          : "bolt",
                           .51f, hit.link == 3 ? .78f : 1 + .084f * sin(clock * 3));
        }
        if (hit.delay > 0)
            return;
        int id = hit.skill;
        V center = hit.center;
        V source = hit.job == 0 ? (player ? hero.p : party[member].p) : hit.source;
        bool outOfReach = hit.job == 0 && id != 2 && dist(source, center) > 4.45f;
        if (outOfReach || !canHit(source, center)) {
            hit = {};
            return;
        }
        bool bonus = player && counter > 0;
        bool third = player && hit.link == 3;
        int lightning = bonus && !trial.active ? stormRecord.bolt() : 0;
        float power = round(hit.power * (bonus ? 1.6f : 1.f) * (third ? 1.48f : hit.link == 2 ? 1.13f : 1.f));
        if (!player && !trial.active && belfry.earned(1))
            power = round(power * 1.2f);
        if (id > 0)
            effects.push_back({center, {}, hit.hue, 0, .85f, id == 1 ? 1 : 5 + hit.job});
        V point = center + V{0, locked.type == 2 ? 2.6f : .84f, 0};
        if (player) {
            if (trial.active) {
                if (!raid.active)
                    trial.damage += int(min(power, locked.hp));
                if (third)
                    trial.finishers++;
            }
            if (third && !trial.active && sanctum.earned(0)) {
                float healed = min(8.f, max(0.f, maxHP() - health));
                health += healed;
                if (healed >= 1)
                    numbers.push_back({hero.p + V{0, 2, 0}, format("+{}", int(healed)), 0x86ffbf});
            }
            if (!id) {
                chain = hit.link;
                chainTime = 1.18f;
            } else {
                chain = 0;
                chainTime = 0;
            }
            if (bonus)
                counter = 0;
            confirm = third || bonus ? .265f : .154f;
            shake = max(shake, id == 2 || third || bonus ? .26f : .087f);
            sound.play(bonus                     ? "riposte"
                       : third                   ? "finisher"
                       : id == 2                 ? "nova"
                       : hit.job == 1 && id == 1 ? "frost"
                                                 : "impact",
                       id || third || bonus ? .56f : .34f);
            effects.push_back({point, source, bonus ? rgb(0x66ffef) : hit.hue, 0, bonus || third ? .49f : .285f,
                               bonus || third ? 10 : 9});
        }
        for (int i = 0; i < int(enemies.size()); i++) {
            Enemy &e = enemies[i];
            if (!visible(e) || e.hp <= 0)
                continue;
            if (i != hit.foe && (!id || dist(e.p, center) >= (id == 1 ? 3.8f : 6.7f) || !canHit(center, e.p)))
                continue;
            if (hit.job == 1 && id == 1 && e.type != 2)
                e.chill = 2.3f;
            float before = e.hp;
            damage(i, power + (i == hit.foe ? lightning : 0), bonus || third);
            if (raid.frost.on && e.type == 2) {
                float gain = player ? .221f : member == 0 ? 3.86f : .53f;
                raid.frost.raise(member + 1, (before - e.hp) * gain);
            }
            if (player && raid.active)
                trial.damage += int(round(before - e.hp));
        }
        if (lightning) {
            // A single empowered strike conducts to the two closest unobstructed targets.
            vector<pair<float, int>> nearFoes;
            for (int i = 0; i < int(enemies.size()); ++i) {
                const auto &e = enemies[i];
                float range = dist(center, e.p);
                if (i != hit.foe && e.hp > 0 && visible(e) && range <= 6 && canHit(center, e.p))
                    nearFoes.emplace_back(range, i);
            }
            sort(nearFoes.begin(), nearFoes.end());
            effects.push_back({point + V{0, 6.5f, 0}, point, rgb(0x68ecff), 0, .43f, 12});
            for (int k = 0; k < min(2, int(nearFoes.size())); k++) {
                int j = nearFoes[k].second;
                auto &e = enemies[j];
                V to = e.p + V{0, e.type == 2 ? 2.6f : .84f, 0};
                effects.push_back({point, to, rgb(0x68ecff), 0, .43f, 12});
                damage(j, float(lightning), true);
            }
            sound.play("thunder", .32f, 1.26f);
        }
        hit = {};
    }
    void perfectDodge() {
        if (trial.active)
            trial.perfect++;
        counter = 3.f;
        dodgeCue = .72f;
        mana = min(100.f, mana + 20);
        cd[0] = 0;
        attack = 0;
        sound.play("perfect", .63f);
        effects.push_back({hero.p, {}, rgb(0x42fff5), 0, .52f, 11});
        if (!trial.active && sanctum.earned(1))
            for (int i = 1; i <= 3; ++i)
                cd[i] = max(0.f, cd[i] - 1.5f);
    }
    void takeHit(Enemy &e, float power) {
        bool inRange = dist(hero.p, e.strike) < e.blast() && abs(hero.p.y - e.strike.y) < 2.7f;
        if (evade > 0 && e.counterWindow && dodgeCue <= 0) {
            perfectDodge();
        } else if (evade <= 0 && inRange && canHit(e.p, hero.p)) {
            health -= power;
            flinch = e.type == 2 ? .42f : .26f;
            shake = e.type == 2 ? .34f : .11f;
            sound.play("impact", e.type == 2 ? .47f : .21f, .83f);
            numbers.push_back({hero.p + V{0, 2.1f, 0}, format("-{}", int(power)), 0xff8476});
        }
        e.counterWindow = false;
    }
    void fight(float dt) {
        if (raid.active && trial.result)
            return;
        float closestD = raid.active ? 0.f : 999.f;
        for (int i = 0; i < int(enemies.size()); i++) {
            auto &e = enemies[i];
            if (!visible(e))
                continue;
            if (raid.active && (e.hp <= 0 || e.type == 2 || e.type == 3))
                continue;
            if (e.hp <= 0) {
                if ((e.dead -= dt) <= 0) {
                    e.hp = e.maxhp;
                    e.p = e.home;
                    e.strikes = 0;
                    e.comet = false;
                    e.motion = 0;
                    e.walk = {};
                }
                continue;
            }
            float d = dist(hero.p, e.p);
            bool boss = e.type == 2;
            e.cd -= dt;
            e.chill = max(0.f, e.chill - dt);
            e.hit -= dt;
            e.recoil = max(0.f, e.recoil - dt);
            e.motion = max(0.f, e.motion - dt * 6);
            if (e.wind > 0 && d > 28)
                e.wind = 0;
            if (e.wind > 0) {
                e.wind -= dt;
                closestD = min(closestD, d);
                if (e.wind <= 0) {
                    if (!boss) {
                        e.recoil = .34f;
                        takeHit(e, e.type ? 13 : 8);
                        continue;
                    }
                    e.recoil = .48f;
                    for (int k = 0; k < alliesCount(); k++)
                        if (dist(e.strike, party[k].p) < e.blast())
                            party[k].hp = max(0.f, party[k].hp - 36);
                    effects.push_back({e.strike, {}, rgb(e.comet ? 0xff47cb : 0xff4925), 0, .5f, 1});
                    sound.play("nova", .53f, .69f);
                    takeHit(e, e.enraged() ? 83.f : 61.f);
                }
                continue;
            }
            bool aggro = raid.active || (d < (boss ? 22.f : 6.f) || e.hp < e.maxhp && d < 25) && dist(e.home, hero.p) < 31;
            V destination = aggro ? hero.p : e.home + dir(clock * .41f + i * 5.f) * (boss ? 0 : 1.41f);
            if (aggro)
                closestD = min(closestD, d);
            bool comet = boss && ((e.strikes % 2 == 1 && d < 15) || e.enraged() && d > 6 && d < 18);
            if (aggro && (d <= e.radius() || comet && e.cd <= 0) && canHit(e.p, hero.p)) {
                e.yaw = heading(hero.p - e.p);
                if (e.cd <= 0 && abs(e.p.y - hero.p.y) < 3) {
                    e.cd = boss ? (e.hp < e.maxhp * .5f ? 2.63f : 3.7f) : 2.21f;
                    if (boss) {
                        e.wind = 1.26f;
                        e.comet = comet;
                        e.strikes++;
                        e.strike = comet ? land(hero.p.x, hero.p.z) : land(e.p.x, e.p.z);
                        sound.play(comet ? "comet" : "rumble", .63f);
                    } else {
                        e.wind = .56f;
                        e.strike = e.p;
                        e.counterWindow = false;
                    }
                }
            } else if (dist(e.p, destination) > .25f) {
                V goal = e.walk.steer(world, nav, e.p, destination, clock);
                if (dist(goal, e.p) > .015f) {
                    e.yaw = heading(goal - e.p);
                    auto p = e.p + dir(e.yaw) * min(dist(e.p, goal),
                                                    dt * (aggro ? 3.4f : 1.1f) * (e.chill > 0 ? .31f : 1.f));
                    if (world.clearWalk(e.p, p, .26f)) {
                        e.pace += dist(e.p, p) * (boss ? 1.83f : 4.09f);
                        e.motion = 1;
                        e.p = land(p.x, p.z);
                    }
                }
            }
            if (!aggro && d > 26)
                e.hp = min(e.maxhp, e.hp + 20 * dt);
        }
        if (health <= 0) {
            if (trial.active) {
                health = 0;
                if (raid.active)
                    finishSanctum(false, "전투 불능");
                else
                    trial.result = -1;
                return;
            }
            health = float(maxHP());
            mana = 100;
            riding = false;
            travel(land(0, 0));
            say("해오름 마을에서 다시 깨어났습니다");
            return;
        }
        rest = closestD < 18 ? 4 : max(0.f, rest - dt);
        if (rest <= 0)
            health = min(float(maxHP()), health + dt * 7);
        int foe = target >= 0 ? target : closest(hero.formation == 1 ? 16 : 6);
        const auto &threat = enemies.back();
        for (int k = 0; k < alliesCount(); k++) {
            auto &a = party[k];
            a.cd -= dt;
            a.atk -= dt;
            if (rest <= 0)
                a.hp = min(100.f, a.hp + dt * 12);
            if (a.hp <= 0 || (raid.frost.on && raid.binds() && k == frost::Chimes::healer)) {
                a.running = false;
                continue;
            }
            bool engage = hero.formation != 2 && foe >= 0 && enemies[foe].hp > 0 &&
                          dist(enemies[foe].p, hero.p) < 19 && rest > 0;
            a.mounted = riding && !engage && threat.wind <= 0;
            // Turning the camera alone should not make the entire party run in a circle.
            bool onBridge = abs(hero.p.x - 28) < 16 && abs(hero.p.z - 32) < 4;
            float side = k == 0 ? -1.69f : k == 1 ? 1.69f : 3.15f;
            float space = a.mounted ? 1.24f : hero.formation == 2 ? .82f : 1.f;
            float behind = k == 2 ? 3.46f : 1.62f;
            if (onBridge) {
                side = k == 2 ? .06f : side * .62f;
                behind = k == 2 ? 3.72f : 1.85f;
            }
            V goal = hero.p - dir(face) * (behind * space) + dir(face + pi / 2) * (side * space);
            if (engage && k == 0)
                goal = enemies[foe].p + V{-1.4f, 0, .19f};
            if (engage && hero.formation == 1 && k > 0) {
                auto center = enemies[foe].p;
                goal = center + dir(heading(hero.p - center) + (k == 1 ? .61f : -.61f)) * 8.2f;
            }
            if (threat.wind <= 0)
                a.warning = -1;
            a.fleeing = threat.wind > 0 && a.warning == threat.strikes;
            if (threat.wind > 0 && !a.fleeing &&
                min(dist(threat.strike, a.p), dist(threat.strike, goal)) < threat.blast() + .62f) {
                // Pick the shortest clear exit, with a small lateral bias per role.
                float start = heading(a.p - threat.strike) + (k - 1) * .24f;
                float score = FLT_MAX;
                for (int n = 0; n < 16; n++) {
                    V q = threat.strike + dir(start + n * tau / 16) * (threat.blast() + 1.21f);
                    q = land(q.x, q.z);
                    float cost = dist(q, a.p) + .24f * dist(q, goal);
                    if (cost < score && world.clearWalk(a.p, q, .31f)) {
                        score = cost;
                        a.refuge = q;
                    }
                }
                if (score < FLT_MAX) {
                    a.warning = threat.strikes;
                    a.fleeing = true;
                    a.walk = {};
                }
            }
            if (a.fleeing)
                goal = a.refuge;
            if (raid.active)
                evadeSanctum(a, k, goal);
            goal = nav.snap(world, goal);
            if (!engage && !a.fleeing && !world.clearWalk(hero.p, goal, .29f))
                goal = nav.snap(world, hero.p);
            V waypoint = a.walk.steer(world, nav, a.p, goal, clock);
            float d = dist(waypoint, a.p);
            a.running = d > .035f && dist(goal, a.p) > (a.running ? .22f : .53f);
            if (a.running) {
                float desired = heading(waypoint - a.p);
                a.yaw += remainder(desired - a.yaw, tau) * min(1.f, dt * 12);
                float step = min(d, dt * (a.fleeing ? 8.91f : max(speed + 1.25f, 6.41f)));
                auto p = a.p + dir(desired) * step;
                if (world.clearWalk(a.p, p, .26f)) {
                    a.p = land(p.x, p.z);
                    a.pace += step * (a.mounted ? 1.09f : 1.83f);
                } else
                    a.walk.nextUpdate = 0;
            }
            a.stride = lerp(a.stride, a.running ? 1.f : 0.f, 1 - exp(-dt * 14));
            if (a.fleeing && a.running)
                continue;
            if (!a.running && engage)
                a.yaw += remainder(heading(enemies[foe].p - a.p) - a.yaw, tau) * min(1.f, dt * 11);
            if (raid.frost.on && k == frost::Chimes::healer && a.cd <= 0 && belfryHeal())
                continue;
            if (k == 1 && a.cd <= 0 && health < maxHP() * .71f && dist(a.p, hero.p) < 18 && canHit(a.p, hero.p)) {
                a.cd = 6;
                health = min(float(maxHP()), health + 36);
                effects.push_back({hero.p, {}, rgb(0x49ffbf), 0, .71f, 2});
                sound.play("mend", .19f);
            } else if (engage && a.cd <= 0 && dist(a.p, enemies[foe].p) < (k == 0 ? 3.5f : 18) &&
                       canHit(a.p, enemies[foe].p)) {
                a.yaw = heading(enemies[foe].p - a.p);
                a.cd = (1.74f + k * .26f) * (hero.formation == 1 ? .81f : 1.f);
                a.atk = .47f;
                auto &shot = support[k];
                shot = {foe, k, 0, .18f, 10 + 3.f * k, enemies[foe].p, rgb(k ? 0x76ffcc : 0xffb94d), a.p};
                if (k)
                    shot.delay = shot.duration = .18f + max(0.f, dist(a.p, shot.center) - 6) * .0103f;
            }
        }
    }
    void toggleWhale() {
        if (hero.song != 2) {
            say("J    별고래의 노래를 완성하면 별고래가 찾아옵니다");
            return;
        }
        hero.whale = !hero.whale;
        say(hero.whale ? "별고래가 곁을 헤엄칩니다" : "별고래가 별빛 속으로 돌아갔습니다");
        sound.play("whale", .32f, hero.whale ? 1 : .77f);
        save();
    }
    void enterHall(Hall id) {
        if (id == Hall::Outside || trial.active || room.inside())
            return;
        room = {};
        room.id = id;
        room.returnYaw = yaw;
        room.returnPitch = pitch;
        room.returnZoom = zoom;
        pitch = .104f;
        yaw = 0;
        zoom = 4.14f;
        riding = running = glide = false;
        rest = attack = evade = shake = strideBlend = 0;
        resetCombat();
        effects.clear();
        numbers.clear();
        target = -1;
        toastTime = 0;
        sound.update(hero.p, id);
        sound.play("door", .39f);
        save();
    }
    void leaveHall() {
        yaw = room.returnYaw;
        pitch = room.returnPitch;
        zoom = room.returnZoom;
        room = {};
        // Rebuild formation without healing a fallen ally just by crossing a threshold.
        float hp[3] = {party[0].hp, party[1].hp, party[2].hp};
        resetParty();
        for (int j = 0; j < 3; j++)
            party[j].hp = hp[j];
        trailQuest = -1;
        sound.update(hero.p);
        sound.play("door", .34f, 1.14f);
        say(hero.seeking ? string("별고래의 노래   ·   ") + hallName(destination()) : zone());
        save();
    }
    void playNote(int key) {
        room.key = key;
        room.flash = 1;
        sound.play("harp", .59f, array<float, 4>{1, 1.25f, 1.5f, 2}[key - 1]);
    }
    void indoor(float dt, Controls in) {
        if (in.hall) {
            leaveHall();
            return;
        }
        sound.update(hero.p, room.id);
        auto &r = room;

        r.flash = max(0.f, r.flash - dt * 2.17f);
        r.wrong = max(0.f, r.wrong - dt);
        r.wake = max(0.f, r.wake - dt);
        if (in.pet)
            toggleWhale();
        if (r.listening()) {
            r.music += dt;
            while (r.next < int(melody.size()) && r.music >= r.next * pulse)
                playNote(melody[r.next++]);
            if (r.music > pulse * melody.size())
                r.music = -1;
        }
        if (!r.playing) {
            yaw += in.turn;
            pitch = clamp(pitch + in.pitch, -.7f, 1.19f);
            zoom = clamp(zoom + in.zoom, 1.93f, 7.f);
            V motion = dir(yaw) * in.forward + dir(yaw + pi * .5f) * in.side;
            V from = r.at;
            r.move(motion.unit() * (dt * (in.run ? 5.45f : 3.25f)));
            float d = dist(r.at, from);
            if (d > .001f) {
                r.turn += remainder(heading(motion) - r.turn, tau) * min(1.f, dt * 13);
                r.phase += d * 1.94f;
                if ((r.step -= d) < 0) {
                    sound.play("step", .25f, r.inn() ? .84f : 1.19f);
                    r.step = 1.56f;
                }
            }
            r.stride = lerp(r.stride, d > .001f ? 1.f : 0.f, 1 - exp(-dt * 14));
        }
        if (in.use) {
            if (r.playing) {
                r.playing = false;
                r.music = -1;
                r.played = 0;
                r.wrong = 0;
            } else if (!r.inReach()) {
                say(r.inn() ? "벽난로 앞 융단으로 다가가세요" : "네 개의 수정에 다가가세요");
            } else if (r.inn()) {
                health = float(maxHP());
                mana = 100;
                for (auto &a : party)
                    a.hp = 100;
                if (hero.song == 0) {
                    hero.song = 1;
                    hero.seeking = true;
                    hero.tracking = false;
                }
                say("난롯가의 선율   ·   체력과 마력 회복");
                r.music = 0;
                r.next = 0;
                save();
            } else if (!hero.song)
                say("노을사슴 여관의 난롯가에서 선율을 배워 오세요");
            else {
                r.playing = true;
                r.played = 0;
                r.wake = r.wrong = toastTime = 0;
                r.music = 0;
                r.next = 0;
            }
        } else if (r.playing) {
            if (in.jump) {
                r.music = 0;
                r.next = r.played = 0;
                r.wrong = 0;
            }
            if (!r.listening() && in.tone >= 1 && in.tone <= 4 && r.played < int(melody.size())) {
                playNote(in.tone);
                if (in.tone == melody[r.played]) {
                    r.played++;
                    r.wrong = 0;
                    if (r.played == int(melody.size())) {
                        if (hero.song != 2) {
                            r.earned = true;
                            hero.song = 2;
                            hero.whale = true;
                            hero.coins += 75;
                        }
                        hero.seeking = false;
                        sound.play("song", .61f);
                        sound.play("whale", .33f);
                        r.wake = 6.3f;
                        r.playing = false;
                        save();
                    }
                } else {
                    r.played = in.tone == melody[0] ? 1 : 0;
                    r.wrong = .91f;
                }
            }
        }
        if (saveTime > 12)
            save();
    }
    int shrine() const {
        if (trial.active || !grounded || room.inside() || dialog)
            return -1;
        for (int k = 0; k < 3; k++)
            if (dist(hero.p, lunar::mirrors[k]) < 3.21f)
                return k;
        return dist(hero.p, lunar::center) < 3.24f ? 3 : -1;
    }
    void toggleGarden() {
        if (room.inside() || trial.active)
            return;
        hero.gardenGuide = !hero.gardenGuide;
        if (hero.gardenGuide)
            hero.seeking = false;
        trailQuest = -1;
        sound.play("menu", .28f);
        say(hero.gardenGuide ? "달숨 정원   ·   청록색 길을 따라가세요" : "달숨 정원   ·   길 안내 종료");
    }
    void reflect(int k) {
        if (k == 3) {
            if (hero.mirrors == lunar::finish) {
                lunarMotion.awakening = 0;
                sound.play("resonance", .53f);
                say("달숨 정원   ·   별빛이 다시 피어납니다");
            } else {
                hero.gardenGuide = true;
                hero.seeking = false;
                trailQuest = -1;
                say("세 거울의 빛을 중앙 구체에 모으세요");
            }
            return;
        }
        if (lunar::aligned(hero.mirrors, k)) {
            sound.play("align", .27f, lunar::tones[k]);
            say(format("{}의 거울   ·   이미 연결되었습니다", lunar::names[k]));
            return;
        }
        if (lunarMotion.age < .4f)
            return;
        hero.mirrors += 1 << (2 * k);
        bool connected = lunar::aligned(hero.mirrors, k);
        bool done = hero.mirrors == lunar::finish;
        lunarMotion.spin(k, done);
        sound.play(connected ? "align" : "facet", .47f, lunar::tones[k]);
        if (done) {
            hero.coins += 90;
            hero.gardenGuide = false;
            sound.play("resonance", .57f);
            say("달숨 정원   ·   거점 개방    +90 G");
        } else {
            hero.gardenGuide = true;
            hero.seeking = false;
            say(format("{}의 거울   ·   {}", lunar::names[k],
                       connected ? "빛이 이어졌습니다" : "중앙 구체를 향해 돌리세요"));
        }
        trailQuest = -1;
        save();
    }
    void tick(float dt, Controls in) {
        if (trial.active) {
            if (trial.result || raid.lobby)
                return;
            trial.time += dt;
            in.garden = in.hall = in.pet = in.guide = in.ride = in.cycle = in.trade = in.use = false;
            if (!grounded)
                in.jump = false;
        }
        clock += dt;
        solar += dt * .009f;
        toastTime -= dt;
        saveTime += dt;
        shake = max(0.f, shake - dt);
        if (room.inside()) {
            indoor(dt, in);
            return;
        }
        lunarMotion.advance(dt);
        sound.update(hero.p);
        festival.advance(dt, sound, hero.p);
        if (clock >= nextSong) {
            if (cos(solar) > .17f && !festival.active() && rest <= 0 && !dialog)
                sound.play("swallows", .071f, 1 + .12f * sin(clock * 2.63f));
            nextSong = clock + 6.6f + 2.5f * sin(clock * 5.21f);
        }
        if (!raid.active)
            town.step(world, nav, dt, clock, hero.p);
        erase_if(effects, [&](Effect &e) {
            e.elapsed += dt;
            return e.elapsed > e.duration;
        });
        erase_if(numbers, [&](Floater &n) {
            n.age += dt;
            return n.age > .84f;
        });
        if (dialog) {
            talkTime += dt;
            if (in.use || merchant && in.trade)
                interact();
            return;
        }
        yaw += in.turn;
        for (float *value : {&flinch, &counter, &chainTime, &confirm, &dodgeCue})
            *value = max(0.f, *value - dt);
        if (chainTime <= 0)
            chain = 0;
        pitch = clamp(pitch + in.pitch, -.61f, 1.19f);
        zoom = clamp(zoom + in.zoom, 2.8f, 13.f);
        if (in.order) {
            if (!alliesCount())
                say("첫 동료를 영입하면 대형을 바꿀 수 있습니다");
            else {
                hero.formation = (hero.formation + 1) % 3;
                say(array<const char *, 3>{"루엔  ·  앞은 내게 맡겨.", "루엔  ·  네가 노리는 적부터 쓰러뜨리지.",
                                           "루엔  ·  싸움을 멈추고 모이자."}[hero.formation]);
                sound.play("menu", .28f);
            }
        }
        if (in.garden)
            toggleGarden();
        if (in.hall) {
            hero.gardenGuide = false;
            Hall h = nearby();
            if (h != Hall::Outside) {
                enterHall(h);
                return;
            }
            hero.seeking = !hero.seeking;
            trailQuest = -1;
            say(hero.seeking ? string("별고래의 노래   ·   ") + hallName(destination()) + " 길 안내"
                             : "별고래의 노래   ·   길 안내 종료");
            sound.play("menu", .26f);
        }
        if (in.pet)
            toggleWhale();
        if (in.guide && pending()) {
            hero.gardenGuide = false;
            hero.seeking = false;
            hero.tracking = !hero.tracking;
            say(tracking() ? "별맞이 잔치  ·  배달 길 안내" : done() ? "배달 길 안내 종료" : "여정 길 안내");
            sound.play("menu", .23f);
        }
        if (in.trade && canTrade()) {
            merchant = dialog = true;
            talkTime = 0;
            sound.play("menu", .27f);
            return;
        }
        if (in.use) {
            int k = shrine();
            if (k >= 0)
                reflect(k);
            else
                interact();
        }
        if (dialog)
            return;
        if (in.potion)
            consume();
        if (in.cycle && hero.quest >= 4) {
            hero.mount = (hero.mount + 1) % 6;
            say(mounts[hero.mount]);
        }
        if (in.ride && grounded) {
            if (hero.quest < 4)
                say("목동 아린의 의뢰를 먼저 완료하세요");
            else {
                riding = !riding;
                sound.play("glide", .52f);
                if (riding)
                    say(mounts[hero.mount]);
            }
        }
        if (in.tab)
            target = closest(25, true);
        if (target >= 0 && dist(hero.p, enemies[target].p) > 27)
            target = -1;
        for (float &t : cd)
            t = max(0.f, t - dt);
        evade = max(0.f, evade - dt);
        dodge = max(0.f, dodge - dt);
        attack = max(0.f, attack - dt);
        mana = min(100.f, mana + dt * manaRate());
        // Finish existing actions before accepting new input so frame zero is never charged to a new shot.
        resolve(strike, dt);
        for (int k = 0; k < alliesCount(); k++)
            resolve(support[k], dt, k);
        for (int i = 3; i >= 0; i--)
            if (in.skills[i] && cd[i] <= 0) {
                cast(i);
                if (cd[i] > 0)
                    break;
            }
        V motion = dir(yaw) * in.forward + dir(yaw + pi / 2) * in.side;
        if (in.jump) {
            if (grounded) {
                grounded = false;
                vertical = riding ? 8.5f : 7.6f;
                sound.play("step", .34f);
            } else {
                glide = !glide;
                riding = false;
                sound.play("glide");
                if (glide)
                    vertical = max(vertical, 2.f);
            }
        }
        if (in.dash && dodge <= 0 && grounded) {
            if (raid.active && raid.wind > 0 && raid.wind <= .22f && raid.pattern != eclipse::Run::Gale && raid.unsafe(hero.p))
                enemies.back().counterWindow = true;
            for (auto &e : enemies) {
                if (visible(e) && e.hp > 0 && e.wind > 0 && e.wind <= .22f && dist(e.strike, hero.p) < e.blast() &&
                    abs(e.strike.y - hero.p.y) < 2.7f)
                    e.counterWindow = true;
            }
            if (strike.charging) {
                strike = {};
                attack = 0;
            }
            dodge = 2.15f;
            evade = .38f;
            dashDir = motion.length() > .1f ? motion.unit() : dir(yaw) * -1;
            sound.play("glide", .57f, 1.53f);
            effects.push_back({hero.p, {}, rgb(0x48bcff), 0, .43f, 1});
        }
        if (glide && motion.length() < .1f)
            motion = dir(yaw) * .32f;
        running = motion.length() > .1f;
        speed = glide ? 13.f : riding ? (in.run ? 15.f : 10.6f) : in.run ? 8.1f : 5.51f;
        if (running && attack < .19f)
            face += remainder(heading(motion) - face, tau) * min(1.f, dt * 13);
        V dx = evade > .15f ? dashDir * 23 : motion.unit() * (speed * min(1.f, motion.length()));
        V from = hero.p;
        if (strike.charging) {
            float u = smooth(strike.age() / .145f);
            dx = flat(mix(strike.source, strike.chargeGoal, u) - from) * (1.f / max(.00001f, dt));
        }
        V move = dx * dt;
        if (trial.active) {
            V relative = flat(hero.p + move - enemies.back().home);
            if (relative.length() > 12.6f)
                move = flat(enemies.back().home + relative.unit() * 12.6f - hero.p);
        }
        hero.p = world.move(hero.p, move);
        auto airSpeed = [&]() { return max(glide ? -2.27f : -32.f, vertical - dt * (glide ? 12.f : 20.f)); };
        auto cover = quay::coverAt(from).contact(from, hero.p, riding, grounded, vertical,
                                                 grounded ? 0 : airSpeed() * dt);
        float travelled = dist(hero.p, from);
        float h = cover.top > 0 ? cover.top : floorY(hero.p.x, hero.p.z);
        if (!grounded) {
            vertical = airSpeed();
            hero.p.y += vertical * dt;
            float limit = cover.underside - (riding ? 2.46f : 1.74f);
            if (cover.underside < 100 && hero.p.y > limit) {
                vertical = min(vertical, 0.f);
                hero.p.y = max(h, limit);
            }
            // Divert a descending glider to the nearest open edge of a roof.
            if (cover.top == 0 && world.blocked(hero.p)) {
                V edge = nav.snap(world, hero.p);
                hero.p.x = edge.x;
                hero.p.z = edge.z;
                h = edge.y;
            }
            if (hero.p.y <= h) {
                if (cover.top == 0 && h >= 0 && !world.walkable(land(hero.p.x, hero.p.z))) {
                    hero.p = nav.snap(world, hero.p);
                    h = hero.p.y;
                }
                glide = false;
                grounded = true;
                vertical = 0;
                sound.play("step", .4f);
            }
        }
        if (grounded)
            hero.p.y = h;

        if (hero.p.y < -.28f)
            travel(land(13, 32));
        running = running && travelled > dt * .12f;
        trailSnow.update(dt, from, hero.p, running && grounded && !riding && evade <= 0);
        strideBlend = lerp(strideBlend, running && grounded ? 1.f : 0.f, 1 - exp(-dt * 14));
        if (running && grounded) {
            pace += travelled * (riding ? 1.09f : 1.84f);
            if ((step -= dt) < 0) {
                sound.play(riding             ? "hoof"
                           : trailSnow.active ? "snowstep"
                                              : "step",
                           riding ? .33f : .23f, 1 + .13f * sin(pace * 1.41f));
                step = pi / (speed * (riding ? 1.1f : 1.87f));
            }
        }
        if (!done() && quest().kind == Ride && nearQuest() && riding)
            complete();
        if (raid.frost.on)
            belfryStep(dt, in.interrupt, in.guard);
        else if (raid.active)
            sanctumStep(dt, in.interrupt);
        fight(dt);
        if (saveTime > 12)
            save();
    }
};
