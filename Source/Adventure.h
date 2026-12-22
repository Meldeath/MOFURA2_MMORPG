#pragma once
#include "Navigation.h"
struct Sound {
    Mofura::XAudio2AudioDevice device;
    map<string, Mofura::WavAudioData> clips;
    vector<uint64_t> playing;
    uint64_t music = 0, water = 0;
    bool muted = false;
    bool playbackRequested=false;
    ULONGLONG retryAfter=0;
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
        check(clips.size() >= 12, "Missing audio");
        playbackRequested=!quiet;
        reconnect();
    }
    void reconnect(){
        if(!playbackRequested||device.IsInitialized()||GetTickCount64()<retryAfter)
            return;
        retryAfter=GetTickCount64()+5000;
        if(!device.Initialize())return;
        music = device.Play(clips.at("haven"), {muted?0.f:.255f, 1, true});
        water = device.Play(clips.at("river"), {0, 1, true});
        if(!music||!water)device.Shutdown();
    }
    void play(string key, float volume = .5f, float pitch = 1) {
        if (score.is_open())
            score << recordAt << " " << key << " " << volume << " " << pitch << "\n";
        if (!muted && device.IsInitialized())
            playing.push_back(device.Play(clips.at(key), {volume, pitch, false}));
    }
    void update(V p) {
        reconnect();
        if (!device.IsInitialized())
            return;
        device.SetVolume(music, muted ? 0 : .255f);
        float riverD = abs(p.x - river(p.z));
        device.SetVolume(water,
                         muted ? 0 : .28f * sat(1 - riverD / 16) + .4f * sat(1 - dist(p, {32, 0, 60}) / 24));
        erase_if(playing, [&](auto id) {
            if (device.IsPlaying(id))
                return false;
            device.Stop(id);
            return true;
        });
    }
};
constexpr const char *races[] = {"해솔족", "은하 엘프", "산맥족", "서리뿔족", "달여우족"};
constexpr const char *jobs[] = {"서약 기사", "별무리 술사", "바람 추적자"};
constexpr const char *mounts[] = {"설원 사슴", "적갈 군마", "바위 산양", "노을 여우", "검은 들소", "달빛 토끼"};
constexpr const char *allies[] = {"루엔", "이솔", "하진"};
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
    float pace=0,motion=0,recoil=0;
    int strikes=0;
    bool comet=false;
    V strike{};
    Enemy(V v, int k) : home(v), p(v), type(k), hp(k == 2 ? 1540.f : k == 1 ? 146.f : 83.f), maxhp(hp) {}
    float radius() const { return type == 2 ? 5.4f : 2.3f; }
    float blast()const{return comet?3.85f:radius();}
    bool enraged()const{return type==2&&hp<maxhp*.5f;}
};
struct Companion {
    V p;
    float hp = 100, cd = 0, yaw = 0, pace = 0, atk = 0;
    bool running = false;
    WalkPlan walk;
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
};
struct Profile {
    string name = "루카";
    int race = 1, body = 0, job = 0, dye = 0, mount = 0, quest = 0, count = 0, xp = 0, coins = 0, potions = 3,
        upgrade = 0;
    V p = land(0, 0);
    NLOHMANN_DEFINE_TYPE_INTRUSIVE_WITH_DEFAULT(Profile, name, race, body, job, dye, mount, quest, count, xp,
                                                coins, potions, upgrade)
};
struct Controls {
    float side = 0, forward = 0, turn = 0, pitch = 0, zoom = 0;
    bool use = false, jump = false, dash = false, ride = false, cycle = false, tab = false, run = false,
         potion = false;
    bool skills[4]{};
};
struct Adventure {
    Valley world;
    Navigation nav;
    vector<V> trail;
    V trailStart{},trailEnd{};
    int trailQuest=-1;
    float trailTime=0;
    Sound sound;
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
    float strideBlend=0;
    V dashDir;
    string toast;
    bool saved = false;
    fs::path file = "Saved/Journey.json";
    int level() const { return 1 + hero.xp / 140; }
    int maxHP() const { return 160 + level() * 15 + (hero.job == 0 ? 35 : 0); }
    int alliesCount() const { return int(hero.quest >= 3) + int(hero.quest >= 7) + int(hero.quest >= 8); }
    bool done() const { return hero.quest >= int(quests.size()); }
    const Quest &quest() const { return quests[min(int(quests.size()) - 1, hero.quest)]; }
    bool nearQuest() const {
        return !done() && dist(hero.p, quest().pos) < 3.6f && abs(hero.p.y - quest().pos.y) < 4.5f;
    }
    bool usable() const {
        return nearQuest() && quest().kind != Hunt && quest().kind != Boss && quest().kind != Ride;
    }
    bool visible(const Enemy &e) const { return e.type != 2 || hero.quest == 12 || done(); }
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
    void guide(){
        if(done()||!grounded){trail.clear();trailQuest=-1;return;}
        V dest=objective();
        if (trailQuest==hero.quest && (clock<trailTime||
            (dist(hero.p,trailStart)<1.35f&&dist(dest,trailEnd)<1.5f)))return;
        trailQuest=hero.quest;trailTime=clock+.24f;
        trailStart=hero.p;trailEnd=dest;
        trail=nav.find(world,hero.p,dest);
    }
    bool canHit(V from,V to) const{
        return world.sight(from+V{0,1.24f,0},to+V{0,1,0});
    }
    string zone() const {
        V p = hero.p;
        if (p.z > 74 && p.x < 20)
            return "아스텔 왕성";
        if (p.x > 58 && p.z > 53)
            return "황혼의 제단";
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
            party[j] = {nav.snap(world,p)};
            party[j].yaw=yaw;
        }
    }
    void init() {
        nav.build(world);
        for (int j = 0; j < 8; j++) {
            V p = land(-25 - j % 4 * 2.5f, 23 + j / 4 * 4.f);
            enemies.emplace_back(p, 0);
            enemies.emplace_back(land(49 + j % 4 * 3.f, 42 + j / 4 * 5.f), 1);
        }
        enemies.emplace_back(land(72, 69), 2);
        resetParty();
    }
    void save() {
        if (testing && file.parent_path() != fs::path("Saved/Validation"))
            return;
        json j = hero;
        j["location"] = {hero.p.x, hero.p.z};
        j["version"] = 1;
        auto tmp = file;
        tmp.replace_extension(".tmp");
        ofstream out(tmp);
        out << j.dump(2);
        out.close();
        saved = out.good() && MoveFileExW(tmp.c_str(), fs::path(file).c_str(),
                                          MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
        if (!saved)
            say("저장 실패 · Saved 폴더 확인");
        saveTime = 0;
    }
    bool load() {
        try {
            auto j = json::parse(ifstream(file));
            auto p = j.get<Profile>();
            if (j.at("version") != 1 || p.name.empty() || p.name.size() > 60 || unsigned(p.quest) > 16 ||
                unsigned(p.job) > 2 || unsigned(p.race) > 4 || unsigned(p.body) > 1 || unsigned(p.dye) > 4 ||
                unsigned(p.mount) > 5 || unsigned(p.xp) > 1000000 || unsigned(p.upgrade) > 6)
                return false;
            p.p = land(clamp(j.at("location")[0].get<float>(), -64.f, 94.f),
                       clamp(j.at("location")[1].get<float>(), -38.f, 131.f));
            if (!world.walkable(p.p)) p.p=nav.snap(world,p.p);
            hero = p;
            health = float(maxHP());
            resetParty();
            return true;
        } catch (...) {
            return false;
        }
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
            sound.play("menu", .27f);
        }
    }
    void travel(V p) {
        hero.p = p;
        trailQuest=-1;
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
    void damage(int i, float value) {
        auto &e = enemies[i];
        if (e.hp <= 0)
            return;
        e.hp -= value;
        e.hit = .2f;
        numbers.push_back({e.p + V{0, e.type == 2 ? 4.75f : 1.38f, 0}, to_string(int(value)), 0xffdd83});
        if (e.hp > 0)
            return;
        e.hp = 0;
        e.dead = 24;
        e.wind = 0;
        if (target == i)
            target = -1;
        hero.coins += 7;
        hero.xp += 14;
        if ((hero.xp / 14) % 3 == 0)
            hero.potions++;
        effects.push_back({e.p, {}, rgb(0xffcc64), 0, .82f, 2});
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
            if (d < radius && abs(e.p.y - hero.p.y) < 7 && canHit(hero.p,e.p)) {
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
        if (cd[id] > 0 || attack > .25f || mana < cost[id] || glide)
            return;
        int j = hero.job;
        if (id == 3) {
            health = min(float(maxHP()), health + 86);
            for (auto &f : party)
                f.hp = 100;
            effects.push_back({hero.p, {}, rgb(0x5affb9), 0, 1.15f, 2});
            sound.play("mend");
        } else {
            float reach = j == 0 ? (id == 0 ? 3.85f : 8.5f) : 21.f;
            if (target < 0 || dist(enemies[target].p, hero.p) > reach || !canHit(hero.p,enemies[target].p))
                target = closest(reach);
            if (target < 0 && id != 0) {
                say("사거리 안에 적이 없습니다");
                return;
            }
            V center = target < 0 ? hero.p + dir(face) * 2 : enemies[target].p;
            face = heading(center - hero.p);
            riding = false;
            if (j == 0 && id == 1) {
                V q = hero.p + dir(face) * max(0.f, dist(hero.p, center) - 1.6f);
                if (world.clearWalk(hero.p,q))
                    hero.p = land(q.x, q.z);
            }
            unsigned c[3][3] = {
                {0xffda79, 0x9aeaff, 0xff7e32}, {0x7ceaff, 0x43afff, 0xc079ff}, {0x79ffce, 0xff963b, 0x57fdae}};
            V hue = rgb(c[j][id]);
            effects.push_back({hero.p + V{0, 1.34f, 0}, center + V{0, .88f, 0}, hue, 0, .39f, j == 0 ? 3 : 0});
            if (id > 0)
                effects.push_back({center, {}, hue, 0, .78f, id == 1 ? 1 : 2});
            sound.play(id == 2 ? "nova" : j == 0 ? "slash" : "bolt", .54f, 1 + .084f * sin(clock * 3));
            float power = (j == 0   ? 32.f
                           : j == 1 ? 26.f
                                    : 25.f) *
                          (1 + hero.upgrade * .126f + level() * .055f) *
                          (id == 0   ? 1
                           : id == 1 ? 1.93f
                                     : 3.7f);
            int locked = target;
            for (int i = 0; i < int(enemies.size()); i++) {
                auto &e = enemies[i];
                if (!visible(e) || e.hp <= 0)
                    continue;
                if (i == locked || (id && dist(e.p, center) < (id == 1 ? 3.8f : 6.7f) && canHit(center,e.p)))
                    damage(i, round(power));
            }
            if (locked >= 0) {
                shake = id == 2 ? .26f : .08f;
                sound.play("impact", .38f);
            }
        }
        spell = id;
        cd[id] = wait[id];
        mana -= cost[id];
        attack = .47f;
    }
    void fight(float dt) {
        float closestD = 999;
        for (int i = 0; i < int(enemies.size()); i++) {
            auto &e = enemies[i];
            if (!visible(e))
                continue;
            if (e.hp <= 0) {
                if ((e.dead -= dt) <= 0) {
                    e.hp = e.maxhp;
                    e.p = e.home;
                    e.strikes=0;e.comet=false;e.motion=0;e.walk={};
                }
                continue;
            }
            float d = dist(hero.p, e.p);
            bool boss = e.type == 2;
            e.cd -= dt;
            e.hit -= dt;
            e.recoil=max(0.f,e.recoil-dt);
            e.motion=max(0.f,e.motion-dt*6);
            if (e.wind > 0 && d > 28)
                e.wind = 0;
            if (e.wind > 0) {
                e.wind -= dt;
                closestD=min(closestD,d);
                if (e.wind <= 0) {
                    e.recoil=.48f;
                    for (int k = 0; k < alliesCount(); k++)
                        if (dist(e.strike, party[k].p) < e.blast())
                            party[k].hp = max(0.f, party[k].hp - 36);
                    effects.push_back({e.strike, {}, rgb(e.comet ? 0xff47cb : 0xff4925), 0, .5f, 1});
                    sound.play("nova", .53f, .69f);
                    if (dist(hero.p, e.strike) < e.blast() && evade <= 0 && hero.p.y - e.strike.y < 2.7f) {
                        float value = e.hp < e.maxhp * .5f ? 83.f : 61.f;
                        health -= value;
                        shake = .34f;
                        numbers.push_back({hero.p + V{0, 2, 0}, format("-{}", int(value)), 0xff7468});
                    }
                }
                continue;
            }
            bool aggro = (d < (boss ? 22.f : 6.f) || e.hp < e.maxhp && d < 25) && dist(e.home, hero.p) < 31;
            V destination = aggro ? hero.p : e.home + dir(clock * .41f + i * 5.f) * (boss ? 0 : 1.41f);
            if (aggro)
                closestD = min(closestD, d);
            bool comet=boss&&((e.strikes%2==1&&d<15)||e.enraged()&&d>6&&d<18);
            if (aggro && (d <= e.radius()||comet&&e.cd<=0) && canHit(e.p,hero.p)) {
                e.yaw = heading(hero.p - e.p);
                if (e.cd <= 0 && abs(e.p.y - hero.p.y) < 3) {
                    e.cd = boss ? (e.hp < e.maxhp * .5f ? 2.63f : 3.7f) : 2.21f;
                    if (boss) {
                        e.wind = 1.26f;
                        e.comet=comet;
                        e.strikes++;
                        e.strike = comet?land(hero.p.x,hero.p.z):land(e.p.x, e.p.z);
                        sound.play("impact", .7f, .52f);
                    } else if (evade <= 0) {
                        e.recoil=.31f;
                        float value = e.type ? 13 : 8;
                        health -= value;
                        shake = .11f;
                        sound.play("impact", .21f, .83f);
                        numbers.push_back({hero.p + V{0, 2.1f, 0}, format("-{}", int(value)), 0xff8476});
                    }
                }
            } else if (dist(e.p, destination) > .25f) {
                V goal=e.walk.steer(world,nav,e.p,destination,clock);
                if(dist(goal,e.p)>.015f){
                    e.yaw = heading(goal - e.p);
                    auto p = e.p + dir(e.yaw) * min(dist(e.p,goal),dt * (aggro ? 3.4f : 1.1f));
                    if(world.clearWalk(e.p,p,.26f)){
                        e.pace+=dist(e.p,p)*(boss?1.83f:4.09f);
                        e.motion=1;
                        e.p = land(p.x, p.z);
                    }
                }
            }
            if (!aggro && d > 26)
                e.hp = min(e.maxhp, e.hp + 20 * dt);
        }
        if (health <= 0) {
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
        int foe = target >= 0 ? target : closest(6);
        for (int k = 0; k < alliesCount(); k++) {
            auto &a = party[k];
            a.cd -= dt;
            a.atk -= dt;
            if (rest <= 0)
                a.hp = min(100.f, a.hp + dt * 12);
            if (a.hp <= 0) {
                a.running = false;
                continue;
            }
            bool engage = foe >= 0 && enemies[foe].hp > 0 && dist(enemies[foe].p, hero.p) < 16 && rest > 0;
            // Turning the camera alone should not make the entire party run in a circle.
            bool onBridge=abs(hero.p.x-28)<16&&abs(hero.p.z-32)<4;
            float side=k==0?-1.54f:k==1?1.54f:0;
            V goal = hero.p - dir(face) * (k==2?3.75f:1.82f) +
                     dir(face + pi / 2) * side*(onBridge?.72f:1.f);
            if (engage && k == 0)
                goal = enemies[foe].p + V{-1.4f, 0, .19f};
            goal=nav.snap(world,goal);
            if(!engage&&!world.clearWalk(hero.p,goal,.29f))goal=nav.snap(world,hero.p);
            V waypoint=a.walk.steer(world,nav,a.p,goal,clock);
            float d = dist(waypoint, a.p);
            a.running = d > .035f && dist(goal,a.p)>(a.running?.22f:.53f);
            if (a.running) {
                float desired=heading(waypoint-a.p);
                a.yaw+=remainder(desired-a.yaw,tau)*min(1.f,dt*12);
                float step=min(d,dt*max(speed+1.25f,6.41f));
                auto p=a.p+dir(desired)*step;
                if(world.clearWalk(a.p,p,.26f)){
                    a.p=land(p.x,p.z);
                    a.pace+=step*1.83f;
                }else a.walk.nextUpdate=0;
            }
            if (k == 1 && a.cd <= 0 && health < maxHP() * .71f) {
                a.cd = 6;
                health = min(float(maxHP()), health + 36);
                effects.push_back({hero.p, {}, rgb(0x49ffbf), 0, .71f, 2});
                sound.play("mend", .19f);
            } else if (engage && a.cd <= 0 && dist(a.p, enemies[foe].p) < (k == 0 ? 3.5f : 18) && canHit(a.p,enemies[foe].p)) {
                a.yaw = heading(enemies[foe].p - a.p);
                a.cd = 1.74f + k * .26f;
                a.atk = .47f;
                effects.push_back({a.p + V{0, 1.21f, 0}, enemies[foe].p + V{0, 1, 0}, rgb(k ? 0x76ffcc : 0xffb94d),
                                   0, .34f, k ? 0 : 3});
                damage(foe, 10 + 3.f * k);
            }
        }
    }
    void tick(float dt, Controls in) {
        clock += dt;
        solar += dt * .009f;
        toastTime -= dt;
        saveTime += dt;
        shake = max(0.f, shake - dt);
        sound.update(hero.p);
        erase_if(effects, [&](Effect &e) {
            e.elapsed += dt;
            return e.elapsed > e.duration;
        });
        erase_if(numbers, [&](Floater &n) {
            n.age += dt;
            return n.age > .84f;
        });
        if (dialog) {
            if (in.use)
                interact();
            return;
        }
        yaw += in.turn;
        pitch = clamp(pitch + in.pitch, -.37f, 1.19f);
        zoom = clamp(zoom + in.zoom, 2.8f, 13.f);
        if (in.use)
            interact();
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
        mana = min(100.f, mana + dt * 8);
        for (int i = 3; i >= 0; i--)
            if (in.skills[i]) {
                cast(i);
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
        hero.p = world.move(hero.p, dx * dt);
        float travelled = dist(hero.p,from);
        float h = floorY(hero.p.x, hero.p.z);
        if (!grounded) {
            vertical = max(glide ? -2.27f : -32.f, vertical - dt * (glide ? 12.f : 20.f));
            hero.p.y += vertical * dt;
            // Divert a descending glider to the nearest open edge of a roof.
            if (world.blocked(hero.p)) {
                V edge=nav.snap(world,hero.p);
                hero.p.x=edge.x;
                hero.p.z=edge.z;
                h=edge.y;
            }
            if (hero.p.y <= h) {
                if(h>=0 && !world.walkable(land(hero.p.x,hero.p.z))){
                    hero.p=nav.snap(world,hero.p);
                    h=hero.p.y;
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
        running=running && travelled > dt*.12f;
        strideBlend=lerp(strideBlend,running && grounded ? 1.f : 0.f,1-exp(-dt*14));
        if (running && grounded) {
            pace += travelled * (riding ? 1.09f : 1.84f);
            if ((step -= dt) < 0) {
                sound.play(riding ? "hoof" : "step", riding ? .33f : .23f, 1 + .13f * sin(pace * 1.41f));
                step = pi / (speed * (riding ? 1.1f : 1.87f));
            }
        }
        if (!done() && quest().kind == Ride && nearQuest() && riding)
            complete();
        fight(dt);
        if (saveTime > 12)
            save();
    }
};
