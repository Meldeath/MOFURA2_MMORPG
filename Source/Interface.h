#pragma once
#include "Actors.h"
#include "Scenery.h"
enum class Mode { Create, Game, Bag, Map, Help, Pause };
struct Interface {
    Adventure &g;
    View &view;
    LandscapeTour scenery;
    Weather weather;
    Mode mode = Mode::Create;
    bool quit = false, hasSave = false, replace = false, hidden = false, blockClick = false;
    float portraitNoticeUntil = 0;
    bool portraitSaved = false;
    bool reviewing = false, styleError = false;
    Profile draft;
    struct Save {
        Profile profile{};
        bool exists = false, valid = false;
    };
    array<Save, 3> slots{};
    int selected = 0;
    void showRecord(bool open) {
        if (open && hasSave) {
            if (!reviewing)
                draft = g.hero;
            g.hero = slots[selected].profile;
            reviewing = true;
        } else if (reviewing) {
            g.hero = draft;
            reviewing = false;
        }
        view.rotation = 0;
        replace = false;
    }
    void selectSlot(int n) {
        selected = n;
        hasSave = slots[n].valid;
        g.file = g.slotFile(n, g.testing);
        showRecord(hasSave);
    }
    void readSlots(bool validation = false) {
        int latest = 0;
        auto newest = fs::file_time_type::min();
        for (int i = 0; i < 3; i++) {
            auto path = g.slotFile(i, validation);
            auto &slot = slots[i];
            error_code err;
            slot.exists = fs::exists(path, err);
            slot.valid = slot.exists && g.readProfile(path, slot.profile);
            if (slot.valid) {
                auto stamp = fs::last_write_time(path, err);
                if (!err && stamp > newest) {
                    newest = stamp;
                    latest = i;
                }
            }
        }
        selectSlot(latest);
    }
    char name[44] = "루카";
    ImFont *kr = nullptr, *bold = nullptr, *serif = nullptr;
    ImDrawList *d = nullptr;
    float u = 1, w = 1600, h = 900, mx = 0, my = 0;
    bool clicked = false, hover = false;
    static constexpr unsigned gold = 0xffdc8b, pale = 0xfff2d2, ice = 0x9deaff, brass = 0xc99955, ink = 0x0c1525,
                              white = 0xfaf6ed;
    void init() {
        auto *fonts = ImGui::GetIO().Fonts;
        kr = fonts->AddFontFromFileTTF("C:/Windows/Fonts/malgun.ttf", 17);
        bold = fonts->AddFontFromFileTTF("C:/Windows/Fonts/malgunbd.ttf", 19);
        serif = fonts->AddFontFromFileTTF("C:/Windows/Fonts/palab.ttf", 30);
        check(kr && bold && serif, "Missing Windows fonts");
        g.hero = Profile{};
        if (!g.testing)
            readSlots();
    }
    ImVec2 pt(float x, float y) { return {x * u, y * u}; }
    ImU32 color(unsigned c, int a = 255) { return IM_COL32(c >> 16, (c >> 8) & 255, c & 255, a); }
    void rect(float x, float y, float a, float b, unsigned c, int alpha = 255, float round = 0) {
        d->AddRectFilled(pt(x, y), pt(x + a, y + b), color(c, alpha), round * u);
    }
    void gradient(float x, float y, float a, float b, unsigned c, unsigned e, int opacity = 255) {
        d->AddRectFilledMultiColor(pt(x, y), pt(x + a, y + b), color(c, opacity), color(c, opacity),
                                   color(e, opacity), color(e, opacity));
    }
    void box(float x, float y, float a, float b, unsigned c = brass, float weight = 1, int alpha = 255) {
        d->AddRect(pt(x, y), pt(x + a, y + b), color(c, alpha), 3 * u, weight * u);
    }
    void line(float x, float y, float a, float b, unsigned c, float weight = 1, int alpha = 255) {
        d->AddLine(pt(x, y), pt(a, b), color(c, alpha), weight * u);
    }
    void circle(float x, float y, float r, unsigned c, int a = 255, float thick = 0) {
        if (thick)
            d->AddCircle(pt(x, y), u * r, color(c, a), 56, thick * u);
        else
            d->AddCircleFilled(pt(x, y), u * r, color(c, a), 48);
    }
    void diamond(float x, float y, float r, unsigned c, int a = 255) {
        d->AddQuadFilled(pt(x - r, y), pt(x, y - r), pt(x + r, y), pt(x, y + r), color(c, a));
    }
    void text(float x, float y, string s, float size = 18, unsigned c = white, float align = 0,
              ImFont *font = nullptr, int a = 255) {
        if (!font)
            font = kr;
        float sz = max(10.f, round(size * u));
        auto pos = pt(x, y);
        pos.x = round(pos.x - align * font->CalcTextSizeA(sz, FLT_MAX, 0, s.c_str()).x);
        pos.y = round(pos.y);
        d->AddText(font, sz, {pos.x + 1, pos.y + 1.4f}, color(0x050a12, a * 4 / 5), s.c_str());
        d->AddText(font, sz, pos, color(c, a), s.c_str());
    }
    void ornament(float x, float y, float r) {
        line(x - r, y, x + r, y, brass, 1, 177);
        diamond(x, y, 6, gold);
        diamond(x, y, 3, ink);
        for (float s : {-1, 1})
            diamond(x + 12 * s, y, 2.5f, brass);
    }
    void panel(float x, float y, float a, float b) {
        rect(x - 4, y - 3, a + 8, b + 9, 0x080d15, 142, 7);
        gradient(x, y, a, b, 0x1c3049, 0x081322, 238);
        box(x, y, a, b, brass, 1.45f);
        box(x + 4, y + 4, a - 8, b - 8, 0x5f5960, .8f, 155);
        for (float p : {x, x + a})
            for (float q : {y, y + b}) {
                diamond(p, q, 4, gold);
                diamond(p, q, 2, 0x53392a);
            }
    }
    bool hot(float x, float y, float a, float b) { return mx >= x && mx <= x + a && my >= y && my <= y + b; }
    bool button(float x, float y, float a, float b, string s, bool active = false, bool bright = false) {
        bool over = hot(x, y, a, b);
        hover |= over;
        gradient(x, y, a, b,
                 bright   ? (over ? 0xffeab6 : 0xffde8e)
                 : active ? 0x436381
                 : over   ? 0x345577
                          : 0x23344c,
                 bright   ? 0xba7c2f
                 : active ? 0x254067
                          : 0x101d33);
        box(x, y, a, b, over || active || bright ? gold : 0x776650, over ? 2 : 1);
        if (active)
            diamond(x + 13, y + b / 2, 4, gold);
        text(x + a / 2, y + (b - 19) / 2 - 2, s, 18, bright ? 0x2c1c14 : active || over ? gold : white, .5f, bold);
        if (over && clicked) {
            blockClick = true;
            g.sound.play("menu", .25f);
            return true;
        }
        return false;
    }
    void icon(int k, float x, float y, float r) {
        constexpr unsigned colors[] = {0xe08126, 0x258ddd, 0x954de3, 0x16a879, 0xdb4350, 0x6c93be, 0xa78541};
        V c = rgb(colors[k % 7]);
        for (int i = 11; i >= 0; i--) {
            float a = .26f + .58f * (1 - i / 11.f);
            rect(x - r * i / 11, y - r * i / 11, r * 2 * i / 11, r * 2 * i / 11,
                 (int(c.x * a * 255) << 16) | (int(c.y * a * 255) << 8) | int(c.z * a * 255));
        }
        for (int j = 0; j < 17; j++) {
            float q = sin(j * 44.f) * r * .84f, b = cos(j * 12.f) * r * .84f;
            circle(x + q, y + b, .91f, pale, 110);
        }
        circle(x, y, r * .78f, pale, 160, 1.25f);
        if (k == 0 || k == 5) {
            line(x - r * .6f, y + r * .6f, x + r * .6f, y - r * .6f, white, 4);
            line(x - r * .59f, y, x, y + r * .59f, gold, 3);
            diamond(x + r * .46f, y - r * .46f, 4, white);
        } else if (k == 1) {
            for (int j = 0; j < 3; j++) {
                float a = (j - 1) * r * .29f;
                line(x - r * .56f + a, y + r * .5f + a, x + r * .41f + a, y - r * .47f + a, ice, 2.7f);
                diamond(x + r * .41f + a, y - r * .47f + a, 3, white);
            }
        } else if (k == 2) {
            for (int j = 0; j < 8; j++) {
                float a = j * pi / 4;
                line(x, y, x + cos(a) * r * .81f, y + sin(a) * r * .81f, pale, 1.95f);
            }
            diamond(x, y, r * .41f, white);
        } else if (k == 3) {
            line(x - r * .49f, y, x + r * .49f, y, white, 5);
            line(x, y - r * .49f, x, y + r * .49f, white, 5);
        } else if (k == 4) {
            circle(x, y + r * .16f, r * .45f, white, 255, 2);
            circle(x, y + r * .23f, r * .28f, 0xff7377);
            rect(x - r * .18f, y - r * .59f, r * .36f, r * .31f, gold);
        } else if (k == 7) {
            for (int s : {-1, 1}) {
                line(x, y - r * .34f, x + s * r * .44f, y + r * .27f, ice, 2);
                diamond(x + s * r * .44f, y + r * .27f, r * .21f, white);
            }
            diamond(x, y - r * .34f, r * .25f, gold);
        } else {
            diamond(x, y, r * .61f, gold);
            diamond(x, y, r * .47f, ink);
            diamond(x, y, r * .32f, ice);
        }
        box(x - r, y - r, 2 * r, 2 * r, brass, 1.3f);
    }
    void begin() {
        auto &io = ImGui::GetIO();
        u = min(io.DisplaySize.x / 1540.f, io.DisplaySize.y / 900.f);
        w = io.DisplaySize.x / u;
        h = io.DisplaySize.y / u;
        mx = io.MousePos.x / u;
        my = io.MousePos.y / u;
        clicked = ImGui::IsMouseClicked(0);
        hover = false;
        d = ImGui::GetBackgroundDrawList();
    }
    void enter(bool resume) {
        if (resume && !hasSave)
            return;
        if (!resume && reviewing)
            showRecord(false);
        if (!resume && slots[selected].exists && !replace) {
            replace = true;
            return;
        }
        if (resume)
            g.hero = slots[selected].profile;
        else if (name[0])
            g.hero.name = name;
        reviewing = replace = false;
        g.health = float(g.maxHP());
        g.resetParty();
        mode = Mode::Game;
        g.say(g.zone());
        g.sound.play("accept");
        g.save();
    }
#include "SanctumHud.inl"
#include "BelfryHud.inl"
#include "HighlandHud.inl"
    void practice(bool start) {
        g.setTrial(start);
        if (start && name[0] && !reviewing)
            g.hero.name = name;
        view.boom = -1;
        view.photo = false;
        hidden = replace = false;
        mode = start ? Mode::Game : Mode::Create;
        g.sound.play(start ? "accept" : "menu", .35f);
    }
    void editStyle() {
        if (view.dressing || replace || g.trial.active || view.photo || g.dialog || g.room.playing)
            return;
        if (mode == Mode::Game && (!g.grounded || g.riding || g.rest > 0 || g.attack > 0 || g.evade > 0)) {
            g.say("전투가 끝나면 탈것에서 내려 외모를 꾸밀 수 있습니다");
            return;
        }
        if (mode != Mode::Create && mode != Mode::Game)
            return;
        view.preview = g.hero.style;
        view.turntable = -.116f;
        view.framing = 1.178f;
        view.studioTime = 0;
        portraitNoticeUntil = 0;
        styleError = false;
        view.mood = 0;
        view.dressing = true;
        view.cleanPortrait = false;
        g.sound.play("menu", .31f);
    }
    bool saveRecordStyle() {
        // Never write back a preview's normalised spawn point or any unrelated properties.
        try {
            auto record = json::parse(ifstream(g.file));
            Profile disk = record.get<Profile>();
            if (record.at("version") != 1 || json(disk) != json(slots[selected].profile))
                return false;
            record["style"] = view.preview;
            if (!g.writeRecord(record))
                return false;
            slots[selected].profile.style = view.preview;
            return true;
        } catch (const exception &) {
            return false;
        }
    }
    void closeStyle(bool apply) {
        if (apply) {
            if (reviewing && !saveRecordStyle()) {
                styleError = true;
                view.cleanPortrait = false;
                return;
            }
            view.yangyang = false;
            g.hero.style = view.preview;
            if (mode == Mode::Game)
                g.save();
        }
        view.dressing = false;
        view.cleanPortrait = false;
        view.mood = 0;
        view.boom = -1;
        view.elevation = 0;
        blockClick = true;
        g.sound.play(apply ? "accept" : "menu", .29f);
    }
    void dresser() {
        if (view.cleanPortrait || ImGui::IsKeyPressed(ImGuiKey_F12, false))
            return;
        auto &s = view.preview;
        float cx = w * .5f, x = 62, b = w - 397, y = h * .5f - 265;
        d->AddRectFilledMultiColor(pt(0, 0), pt(w, h * .25f), color(0x0a1123, 186), color(0x0a1123, 186), 0, 0);
        d->AddRectFilledMultiColor(pt(0, h * .72f), pt(w, h), 0, 0, color(0x071020, 210), color(0x071020, 210));
        text(64, 45, "S T A R F A L L", 30, gold, 0, serif);
        text(66, 89, "외모 꾸미기", 23, pale, 0, bold);
        text(w - 63, 47, format("{}   ·   {}", races[g.hero.race], jobs[g.hero.job]), 21, pale, 1, bold);
        text(w - 63, 91, "F8   화면 표시       F12   초상화 저장", 17, gold, 1);
        panel(x, y, 335, 516);
        text(x + 167, y + 23, "머리 모양", 23, gold, .5f, bold);
        ornament(x + 167, y + 68, 132);
        for (int k = 0; k < 4; k++) {
            if (button(x + 23, y + 94 + k * 52, 289, 43, haircuts[k], s.cut == k))
                s.cut = k;
        }
        text(x + 167, y + 317, "머리 색상", 21, gold, .5f, bold);
        auto dyeButton = [&](float x, float y, unsigned col, bool active) {
            bool over = hot(x - 23, y - 23, 46, 46);
            hover |= over;
            circle(x, y, 21, ink);
            circle(x, y, 19, col);
            circle(x - 4, y - 6, 10, 0xfffdf3, 34);
            circle(x, y, 21, active ? gold : over ? pale : 0x637085, 255, active ? 3.5f : 1.f);
            if (active)
                diamond(x, y + 24, 5, gold);
            if (over && clicked) {
                g.sound.play("menu", .25f);
                return true;
            }
            return false;
        };
        for (int k = 0; k < 8; k++)
            if (dyeButton(x + 66 + (k % 4) * 67, y + 380 + (k / 4) * 62, hairTones[k], s.color(g.hero.race) == k))
                s.hair = k;
        panel(b, y, 335, 516);
        text(b + 167, y + 23, "눈동자 색상", 23, gold, .5f, bold);
        ornament(b + 167, y + 68, 132);
        for (int k = 0; k < 6; k++)
            if (dyeButton(b + 85 + (k % 3) * 82, y + 112 + (k / 3) * 61, irisTones[k], s.iris == k))
                s.iris = k;
        if (button(b + 23, y + 221, 289, 45, s.diadem ? "머리 장식     착용" : "머리 장식     숨김", s.diadem))
            s.diadem = !s.diadem;
        ornament(b + 167, y + 297, 132);
        text(b + 167, y + 320, "표정과 자세", 21, gold, .5f, bold);
        for (int k = 0; k < 4; k++)
            if (button(b + 21 + k % 2 * 151, y + 369 + k / 2 * 54, 141, 44,
                       format("{}    {}", k + 1, expressions[k]), view.mood == k))
                view.mood = k;
        text(cx, h - 159, "드래그   회전       휠   확대와 축소       R   정면", 17, pale, .5f, bold);
        if (button(cx - 266, h - 114, 141, 54, "Esc   취소")) {
            closeStyle(false);
            return;
        }
        if (button(cx - 112, h - 114, 148, 54, "기본 외모"))
            s = Appearance{};
        if (button(cx + 49, h - 114, 217, 54,
                   reviewing              ? "외모만 저장"
                   : mode == Mode::Create ? "새 여정에 적용"
                                          : "적용하고 저장",
                   false, true)) {
            closeStyle(true);
            return;
        }
        if (styleError)
            text(cx, h - 43, "외모 저장 실패 · 저장 파일을 확인하고 다시 열어 주세요", 17, 0xff9287, .5f, bold);
        else if (view.studioTime < portraitNoticeUntil)
            text(cx, h - 43,
                 portraitSaved ? "초상화를 Saved 폴더에 저장했습니다" : "저장 실패 · Saved 폴더를 확인하세요", 17,
                 portraitSaved ? gold : 0xff9287, .5f, bold);
        else
            text(cx, h - 43,
                 reviewing ? format("{}번 여정의 외모만 바뀝니다. 진행도는 그대로 유지됩니다", selected + 1)
                 : mode == Mode::Create ? "새 캐릭터에 사용할 외모입니다"
                                        : "표정과 자세는 촬영용이며 저장되지 않습니다",
                 16, pale, .5f);
    }
    void records(float x, float b, float y) {
        float cx = w * .5f;
        auto &a = g.hero;
        panel(x, y, 348, 442);
        text(x + 174, y + 23, "저장된 여정", 23, gold, .5f, bold);
        ornament(x + 174, y + 66, 138);
        for (int k = 0; k < 3; k++) {
            auto &slot = slots[k];
            auto &profile = slot.profile;
            float row = y + 88 + k * 111;
            bool active = selected == k;
            bool over = hot(x + 18, row, 312, 97);
            hover |= over;
            gradient(x + 18, row, 312, 97,
                     active ? 0x365876
                     : over ? 0x304662
                            : 0x182942,
                     active ? 0x172944 : ink);
            box(x + 18, row, 312, 97, active ? gold : over ? pale : 0x544e4a, active ? 2 : 1);
            text(x + 33, row + 31, format("{:02}", k + 1), 25, active ? gold : brass, 0, serif);
            if (slot.valid) {
                d->PushClipRect(pt(x + 82, row + 8), pt(x + 231, row + 52), true);
                text(x + 84, row + 16, profile.name, 22, active ? gold : white, 0, bold);
                d->PopClipRect();
                text(x + 310, row + 19, format("Lv. {}", 1 + profile.xp / 140), 18, gold, 1, bold);
                text(x + 85, row + 54, format("{}   ·   {}", races[profile.race], jobs[profile.job]), 16, pale);
            } else
                text(x + 84, row + 34, slot.exists ? "불러올 수 없는 기록" : "새 캐릭터 만들기", 18, pale);
            if (over && clicked) {
                g.sound.play("menu", .25f);
                selectSlot(k);
                return;
            }
        }
        panel(b, y, 348, 442);
        text(b + 174, y + 23, g.zone(), 23, gold, .5f, bold);
        ornament(b + 174, y + 66, 138);
        text(b + 27, y + 86, "메인 의뢰", 17, pale);
        text(b + 320, y + 86, format("{} / {}", a.quest, quests.size()), 17, gold, 1, bold);
        for (int k = 0; k < 16; k++)
            rect(b + 28 + 18.5f * k, y + 120, 15, 5, k < a.quest ? gold : 0x40516a);
        text(b + 27, y + 145, g.done() ? "바람의 서약 완료" : g.quest().title, 23, white, 0, bold);
        text(b + 27, y + 184, g.done() ? "왕국 자유 탐험" : g.quest().detail, 17, ice);
        line(b + 27, y + 228, b + 320, y + 228, brass, 1, 140);
        auto row = [&](int index, string label, string value) {
            float yy = y + 245 + index * 36;
            text(b + 28, yy, label, 17, pale);
            text(b + 320, yy, value, 17, white, 1, bold);
        };
        row(0, "동료", format("{}명", g.alliesCount()));
        row(1, "탈것", a.quest >= 4 ? mounts[a.mount] : "미획득");
        row(2, "별맞이 잔치", a.delivery == 3 ? "배달 완료" : format("배달 {} / 3", a.delivery));
        row(3, "별고래의 노래", a.song == 2 ? "연주 완료" : a.song == 1 ? "선율 습득" : "시작 전");
        row(4, "달숨 정원",
            a.mirrors == lunar::finish ? "거점 개방" : format("거울 {} / 3", lunar::count(a.mirrors)));
        if (ImGui::IsMouseDragging(0) && hot(cx - 278, 140, 556, h - 340))
            view.rotation += ImGui::GetIO().MouseDelta.x * .012f;
        rect(cx - 205, h - 199, 410, 48, ink, 222, 4);
        d->PushClipRect(pt(cx - 194, h - 199), pt(cx + 194, h - 151), true);
        text(cx, h - 190, format("{}   ·   Lv. {}   {}", a.name, g.level(), jobs[a.job]), 20, pale, .5f, bold);
        d->PopClipRect();
        if (button(x + 1, y + 461, 346, 54, view.yangyang ? "F2     기존 외모 편집" : "F2     외모 꾸미기")) {
            editStyle();
            return;
        }
        if (button(x + 1, y + 527, 346, 54, "F3     새 캐릭터 준비")) {
            showRecord(false);
            return;
        }
        if (button(b + 1, y + 461, 346, 54, "F6     보스 전투 연습")) {
            practice(true);
            return;
        }
        if (button(b + 1, y + 527, 346, 54, "F1    폭풍의 심장    ·    해상 토벌")) {
            openStorm();
            return;
        }
        if (button(cx - 190, h - 130, 380, 56, format("Enter     {}번 여정 이어하기", selected + 1), false, true))
            enter(true);
        else
            text(cx, h - 52, "1 ~ 3   여정 선택     드래그   회전     Ctrl + Y   외형 전환", 17, pale, .5f);
    }
    void create() {
        auto &a = g.hero;
        float cx = w / 2, y = h / 2 - 210, x = 67, b = w - 415;
        d->AddRectFilledMultiColor(pt(0, 0), pt(w, h * .26f), color(0x0c1424, 177), color(0x0c1424, 177), 0, 0);
        d->AddRectFilledMultiColor(pt(0, h * .76f), pt(w, h), 0, 0, color(0x060e20, 208), color(0x060e20, 208));
        text(cx, 32, "S T A R F A L L", 48, gold, .5f, serif);
        ornament(cx, 95, 131);
        text(cx, 108, "바 람 의   서 약", 21, pale, .5f, bold);
        if (reviewing) {
            if (!replace &&
                button(x + 1, y - 69, 346, 49, view.yangyang ? "Y    양양 전신 보기" : "Y    양양으로 전환"))
                view.inspectPlayer();
            records(x, b, y);
            return;
        }
        if (hasSave && !replace && button(b + 1, y - 72, 346, 52, "F3     저장된 여정 보기")) {
            showRecord(true);
            return;
        }
        if (!replace && !view.yangyang && button(x + 183, y - 72, 164, 52, "Y   양양 보기")) {
            view.inspectPlayer();
            return;
        }
        if (!replace && button(x + 1, y - 72, view.yangyang ? 346 : 170, 52,
                               view.yangyang ? "F2     기존 외모 편집" : "F2   외모 꾸미기")) {
            editStyle();
            return;
        }
        panel(x, y, 348, 442);
        if (view.yangyang) {
            text(x + 174, y + 28, "양양", 32, gold, .5f, bold);
            ornament(x + 174, y + 90, 139);
            text(x + 174, y + 117, "플레이어 외형", 20, ice, .5f, bold);
            text(x + 174, y + 165, "전투 특성과 기존 기록은 유지됩니다", 17, pale, .5f);
            if (button(x + 24, y + 225, 300, 54, "Y    전신 보기", false, true))
                view.inspectPlayer();
            if (button(x + 24, y + 293, 300, 49, "기존 캐릭터로 전환"))
                view.yangyang = false;
            text(x + 174, y + 376, "Ctrl + Y    외형 전환", 16, pale, .5f);
        } else {
            text(x + 174, y + 23, "여행자의 혈통", 24, gold, .5f, bold);
            ornament(x + 174, y + 66, 139);
            for (int i = 0; i < 5; i++)
                if (button(x + 24, y + 89 + i * 51, 300, 42, races[i], a.race == i))
                    a.race = i;
            for (int i = 0; i < 2; i++)
                if (button(x + 24 + i * 155, y + 366, 145, 48, i ? "체형  B" : "체형  A", a.body == i))
                    a.body = i;
        }
        panel(b, y, 348, 442);
        text(b + 174, y + 23, "전투 특성", 24, gold, .5f, bold);
        ornament(b + 174, y + 66, 138);
        for (int i = 0; i < 3; i++) {
            float yy = y + 89 + i * 61;
            icon(i, b + 49, yy + 24, 23);
            if (button(b + 84, yy, 240, 48, jobs[i], a.job == i))
                a.job = i;
        }
        text(b + 174, y + 284,
             array<string, 3>{"대검으로 돌진해 적진을 가릅니다.", "별빛으로 먼 곳의 적을 휩씁니다.",
                              "활로 빠르게 연속 공격합니다."}[a.job],
             17, white, .5f);
        ornament(b + 174, y + 327, 138);
        text(b + 27, y + 362, view.yangyang ? "날개" : "망토", 18, pale, 0, bold);
        for (int i = 0; i < 5; i++) {
            float xx = b + 102 + i * 50;
            circle(xx, y + 375, 18, dyes[i]);
            circle(xx, y + 375, 19, i == a.dye ? gold : 0x4a6171, 255, i == a.dye ? 3 : 1);
            if (hot(xx - 22, y + 351, 44, 46) && clicked)
                a.dye = i;
        }
        if (ImGui::IsMouseDragging(0) && hot(cx - 236, 153, 472, 504))
            view.rotation += ImGui::GetIO().MouseDelta.x * .012f;
        if (button(cx - 202, h - 186, 49, 43, "<"))
            view.rotation -= .48f;
        if (button(cx + 153, h - 186, 49, 43, ">"))
            view.rotation += .48f;
        rect(cx - 145, h - 187, 290, 44, ink, 226, 3);
        box(cx - 145, h - 187, 290, 44);
        ImGui::SetNextWindowPos(pt(cx - 145, h - 187));
        ImGui::SetNextWindowSize(pt(290, 44));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, pt(8, 3));
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, pt(6, 5));
        ImGui::Begin("Name", nullptr,
                     ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground |
                         ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoMove);
        ImGui::PushFont(kr, 20 * u);
        ImGui::SetNextItemWidth(272 * u);
        ImGui::InputTextWithHint("##name", "이름 입력", name, sizeof(name));
        ImGui::PopFont();
        ImGui::End();
        ImGui::PopStyleVar(2);
        float shelf = y + 458;
        panel(b, shelf, 348, 127);
        if (!replace && button(b + 24, shelf + 12, 300, 46, "F1     폭풍의 심장    ·    해상 토벌")) {
            openStorm();
            return;
        }
        if (button(b + 24, shelf + 67, 300, 46, "F6     보스 전투 연습")) {
            practice(true);
            return;
        }
        panel(x, shelf, 348, 127);
        for (int i = 0; i < 3; i++) {
            auto &s = slots[i];
            string label = s.valid ? format("{}   Lv.{}", i + 1, 1 + s.profile.xp / 140)
                                   : format("{}   {}", i + 1, s.exists ? "오류" : "빈칸");
            if (button(x + 14 + 108 * i, shelf + 17, 103, 40, label, i == selected)) {
                selectSlot(i);
                return;
            }
        }
        auto &slot = slots[selected];
        auto &pending = slot.profile;
        if (hasSave) {
            d->PushClipRect(pt(x + 16, shelf + 60), pt(x + 332, shelf + 94), true);
            text(x + 174, shelf + 66, pending.name, 19, gold, .5f, bold);
            d->PopClipRect();
            text(x + 174, shelf + 94, format("{}   ·   여정 {} / 16", jobs[pending.job], pending.quest), 16, pale,
                 .5f);
        } else {
            text(x + 174, shelf + 79, slot.exists ? "저장 파일을 읽을 수 없습니다" : "비어 있는 저장 칸입니다", 17,
                 pale, .5f);
        }
        if (replace) {
            rect(cx - 196, h - 134, 392, 49, ink, 236, 4);
            text(cx, h - 122, format("{}번 여정의 기록을 지우고 시작할까요?", selected + 1), 19, gold, .5f, bold);
            if (button(cx - 172, h - 73, 166, 45, "취소"))
                replace = false;
            if (button(cx + 6, h - 73, 166, 45, "덮어쓰기", false, true))
                enter(false);
        } else {
            if (button(cx - 171, h - 130, 342, 52,
                       hasSave ? format("{}번 여정 이어하기", selected + 1) : "새 여정 시작", false, true))
                enter(hasSave);
            if (slot.exists) {
                if (hasSave && button(cx - 171, h - 66, 342, 45, "이 칸에 새 여정 시작"))
                    replace = true;
            } else
                text(cx, h - 56, "캐릭터를 드래그해 회전할 수 있습니다", 16, pale, .5f);
        }
    }
    void bar(float x, float y, float width, float height, float value, unsigned top, unsigned bottom) {
        rect(x - 1, y - 1, width + 2, height + 2, 0x030816);
        gradient(x, y, width * sat(value), height, top, bottom);
        line(x, y, x + width * sat(value), y, pale, 1, 121);
    }
    void crest(float x, float y, float r, unsigned c) {
        circle(x, y, r + 3, ink);
        circle(x, y, r + 1, brass, 255, 2);
        circle(x, y, r - 1, 0x1c3450);
        circle(x, y, r - 4, gold, 180, 1);
        diamond(x, y, r * .72f, c);
        diamond(x, y, r * .49f, ink);
        diamond(x, y, r * .31f, gold);
        for (int j = 0; j < 4; j++) {
            V p = dir(j * pi / 2 + .785f);
            line(x + p.x * r * .24f, y + p.z * r * .24f, x + p.x * r * .68f, y + p.z * r * .68f, pale, 1.62f);
        }
    }
    void map(float x, float y, float r, bool full) {
        V center = full ? V{14, 0, 44} : g.hero.p;
        float s = r / (full ? 104.f : 42.f);
        auto loc = [&](V p) { return ImVec2(x + (p.x - center.x) * s, y - (p.z - center.z) * s); };
        circle(x, y, r + 6, ink);
        circle(x, y, r + 3, brass, 255, 2);
        circle(x, y, r, 0x8b9f62);
        float dr = full ? 5 : 4;
        for (float v = -r; v < r; v += dr) {
            float q = sqrt(max(0.f, r * r - v * v));
            for (float i = -q; i < q; i += dr) {
                float wx = i / s + center.x, wz = center.z - v / s;
                unsigned c = floorY(wx, wz) < .4f    ? 0x468a9f
                             : pathWidth(wx, wz) < 0 ? 0xe7ce8f
                             : wx > 45               ? 0x97826c
                                                     : 0x9eac6b;
                rect(x + i, y + v, min(dr + .3f, q - i), dr + .24f, c);
            }
        }
        auto mark = [&](V p, unsigned c, float size, bool dia = false) {
            if (dist(p, center) * s > r - 4)
                return;
            auto b = loc(p);
            if (dia) {
                diamond(b.x, b.y, size + 2, ink);
                diamond(b.x, b.y, size, c);
            } else
                circle(b.x, b.y, size, c);
        };
        for (auto &o : g.world.props) {
            if (o.key == "oak" || o.key == "pine")
                mark(o.pos, 0x567044, 2.66f);
            if (o.key.starts_with("inn") || o.key.starts_with("tower"))
                mark(o.pos, 0x89533c, 4.2f, true);
        }
        if (!g.done() || g.tracking() || g.hero.seeking || g.hero.gardenGuide) {
            g.guide();
            V prev = g.hero.p;
            for (V p : g.trail) {
                int n = max(1, int(ceil(dist(prev, p) * s / 3)));
                for (int j = 0; j < n; j++) {
                    auto a = loc(mix(prev, p, float(j) / n)), b = loc(mix(prev, p, float(j + 1) / n));
                    if (sq(a.x - x) + sq(a.y - y) < sq(r - 6)) {
                        line(a.x, a.y, b.x, b.y, 0x46351e, 4.6f, 196);
                        line(a.x, a.y, b.x, b.y,
                             g.hero.gardenGuide ? 0x5dfaff
                             : g.hero.seeking   ? 0xdba9ff
                             : g.tracking()     ? 0x74ffce
                                                : 0xffec8b,
                             2.3f, 255);
                    }
                }
                prev = p;
            }
        }
        for (int i = 0; i < g.alliesCount(); ++i)
            mark(g.party[i].p, 0x77f6f6, 3.3f, true);
        for (auto &e : g.enemies)
            if (g.visible(e) && e.hp > 0)
                mark(e.p, 0xb73222, 3.28f);
        if (!g.done()) {
            V obj = g.objective(), v = flat(obj - center);
            if (v.length() * s > r - 11)
                obj = center + v.unit() * ((r - 11) / s);
            mark(obj, 0xffdf45, 7, true);
        }
        if (g.pending() && !g.trial.active) {
            V obj = g.contact().p, delta = flat(obj - center);
            if (g.tracking() && delta.length() * s > r - 11)
                obj = center + delta.unit() * ((r - 11) / s);
            mark(obj, 0x54ffb9, 6, true);
        }
        if (!g.trial.active) {
            for (int k = 0; k < 3; k++)
                mark(lunar::mirrors[k], lunar::aligned(g.hero.mirrors, k) ? 0xffe898 : lunar::colors[k], 3.7f,
                     true);
            if (g.hero.gardenGuide) {
                V obj = lunar::goal(g.hero.mirrors), diff = flat(obj - center);
                if (diff.length() * s > r - 12)
                    obj = center + diff.unit() * ((r - 12) / s);
                mark(obj, 0x5dfaff, 8, true);
            } else
                mark(lunar::center, 0x5dfaff, 6, true);
            mark(quay::center, 0x67e8cc, 5, true);
            mark(land(50.65f, 32), 0x89533c, 4.4f, true);
            if (g.hero.quest != 8)
                mark(reed::seal, g.hero.quest > 8 ? 0xffbd57 : 0x72dce1, 4.8f, true);
            if (full) {
                auto b = loc(quay::center);
                line(b.x, b.y - 6, b.x, b.y - 14, ink, 1.6f);
                rect(b.x - 38, b.y - 34, 76, 21, ink, 218, 4);
                text(b.x, b.y - 32, "물안개정", 14, pale, .5f, bold);
                auto watch = loc(land(50.65f, 32));
                rect(watch.x + 7, watch.y - 3, 83, 21, ink, 218, 4);
                text(watch.x + 48, watch.y - 1, "동쪽 초소", 14, pale, .5f, bold);
                auto seal = loc(reed::seal);
                line(seal.x, seal.y - 6, seal.x, seal.y - 21, ink, 1.6f);
                rect(seal.x - 42, seal.y - 41, 84, 21, ink, 218, 4);
                text(seal.x, seal.y - 39, "폭포 인장", 14, g.hero.quest > 8 ? gold : ice, .5f, bold);
            }
            mark(aerie::dock, 0xffa25e, 7, true);
            if (full) {
                auto port = loc(aerie::dock);
                text(port.x - 3, port.y + 10, "별바람 비행항", 14, ink, .5f, bold);
            }
            for (auto hall : {Hall::Inn, Hall::Observatory}) {
                V p = entrance(hall), delta = flat(p - center);
                if (g.hero.seeking && hall == g.destination() && delta.length() * s > r - 12)
                    p = center + delta.unit() * ((r - 12) / s);
                mark(p, 0xcf9eff, g.hero.seeking && hall == g.destination() ? 8 : 5, true);
            }
        }
        circle(x, y, r, gold, 255, 1.86f);
        text(x, y - r - 15, "N", 19, gold, .5f, serif);
        auto p = loc(g.hero.p);
        V f = dir(g.yaw), a = dir(g.yaw + 2.53f), b = dir(g.yaw - 2.53f);
        for (float t : {13.f, 9.f})
            d->AddTriangleFilled(pt(p.x + f.x * t, p.y - f.z * t), pt(p.x + a.x * t, p.y - a.z * t),
                                 pt(p.x + b.x * t, p.y - b.z * t), color(t > 10 ? ink : white));
    }

    void hallHud() {
        float cx = w * .5f;
        auto &r = g.room;
        panel(30, 30, 343, 91);
        text(54, 43, hallName(r.id), 23, gold, 0, bold);
        text(54, 81, r.inn() ? "해오름 마을    ·    난롯가" : "아스텔 왕성    ·    별의 악기", 17, pale);
        if (!r.playing) {
            rect(w - 296, 33, 267, 68, ink, 198, 4);
            text(w - 164, 39, "J   밖으로    P   사진    F2   외모", 17, white, .5f, bold);
            text(w - 164, 69, "H    실내 조작 안내", 16, pale, .5f);
        }
        auto score = [&](float y) {
            for (int n = 0; n < 5; n++) {
                float x = cx + (n - 2) * 78;
                int k = melody[n];
                bool active = r.listening() ? n == r.next - 1 : n == r.played;
                bool done = !r.listening() && n < r.played;
                if (n < 4)
                    line(x + 24, y, x + 54, y, brass, 2);
                circle(x, y, active ? 29 : 24, ink, 248);
                circle(x, y, active ? 29 : 24, done ? 0x74ffc7 : tones[k - 1], 255, active ? 4 : 2);
                if (done)
                    diamond(x, y + 33, 4, 0x74ffc7);
                text(x, y - 16, to_string(k), 26, tones[k - 1], .5f, bold);
            }
        };
        if (r.playing) {
            panel(cx - 263, 27, 526, 139);
            text(cx, 41,
                 r.listening() ? "다섯 음을 들어 보세요"
                 : r.wrong > 0 ? "어긋난 음입니다   ·   처음부터 다시"
                               : "별고래의 노래",
                 22, r.wrong > 0 ? 0xffaf9c : gold, .5f, bold);
            score(111);
            rect(cx - 297, h - 165, 594, 149, ink, 218, 6);
            for (int i = 0; i < 4; i++) {
                float x = cx + (i - 1.5f) * 114, y = h - 146;
                bool over = hot(x - 51, y, 102, 68);
                hover |= over;
                unsigned hue = tones[i];
                rect(x - 51, y, 102, 68, hue, r.key == i + 1 && r.flash > 0 ? 146 : over ? 97 : 41, 5);
                box(x - 51, y, 102, 68, hue, 2);
                diamond(x - 26, y + 34, 9, hue);
                text(x + 9, y + 15, to_string(i + 1), 27, white, .5f, bold);
            }
            text(cx, h - 62,
                 r.listening() ? "연주를 들은 뒤 차례대로 누르세요"
                               : "1 ~ 4   또는 클릭      Space   다시 듣기      F   그만두기",
                 17, white, .5f);
        } else if (r.wake > 0) {
            panel(cx - 290, h - 161, 580, 106);
            text(cx, h - 147, r.earned ? "별고래의 노래   ·   75골드 획득" : "별고래의 노래    ·    연주 완성", 23,
                 gold, .5f, bold);
            text(cx, h - 104, "K    별고래 부르기 또는 돌려보내기", 18, ice, .5f);
        } else if (r.inn() && r.listening()) {
            panel(cx - 264, h - 196, 528, 151);
            text(cx, h - 181, "난롯가의 선율", 21, gold, .5f, bold);
            score(h - 107);
        } else {
            string hint;
            if (r.inn())
                hint = r.inReach() ? "F    난롯가에서 쉬며 선율 듣기" : "벽난로 앞으로 걸어가세요";
            else if (!g.hero.song)
                hint = "노을사슴 여관에서 선율을 배워 오세요";
            else
                hint = r.inReach() ? "F    수정으로 연주하기" : "네 개의 수정 앞으로 걸어가세요";
            if (g.toastTime > 0)
                hint = g.toast;
            panel(cx - 301, h - 145, 602, 97);
            text(cx, h - 130, hint, 21, gold, .5f, bold);
            text(cx, h - 92,
                 r.inn() && g.hero.song == 1 ? "J    밖으로 나가 보라색 길을 따라 왕립 천문대로"
                                             : "W A S D    이동      우클릭 드래그    시점 회전",
                 17, pale, .5f);
        }
    }
    void hud() {
        if (g.room.inside()) {
            hallHud();
            return;
        }
        auto &a = g.hero;
        auto &q = g.quest();
        float cx = w * .5f;
        auto project = [&](V p) { return view.scene.project(p, w, h); };
        if (g.flinch > 0 || g.dodgeCue > 0) {
            bool cool = g.dodgeCue > 0;
            auto tone =
                color(cool ? 0x23d4f8 : 0xb51b17, int(132 * sat(cool ? g.dodgeCue * 1.24f : g.flinch * 3)));
            d->AddRectFilledMultiColor(pt(0, 0), pt(w * .15f, h), tone, 0, 0, tone);
            d->AddRectFilledMultiColor(pt(w * .85f, 0), pt(w, h), 0, tone, tone, 0);
        }
        if (g.portrait()) {
            float y = h - 221;
            rect(0, 0, w, 37, 0x050c18, 232);
            d->AddRectFilledMultiColor(pt(0, y - 91), pt(w, h), 0, 0, color(ink, 249), color(ink, 249));
            panel(cx - 452, y, 904, 184);
            text(cx - 412, y + 22, g.merchant ? g.contact().name : q.who, 24, gold, 0, bold);
            text(cx + 410, y + 25, g.merchant ? "별맞이 잔치   ·   배달" : q.title, 17, pale, 1);
            line(cx - 414, y + 60, cx + 414, y + 60, brass, 1, 174);
            text(cx - 412, y + 82, g.merchant ? g.contact().speech : q.line, 20, white);
            if (button(cx + 203, y + 85, 210, 49, g.merchant ? string("E   ") + g.contact().accept : "F    확인",
                       false, true))
                g.interact();
            text(cx + 410, y + 145, "Esc   대화 닫기", 14, pale, 1);
            return;
        }
        if (g.pending() && !g.dialog) {
            V pos = g.contact().p;
            float distance = dist(a.p, pos);
            if (g.tracking() || distance < 13) {
                auto pt = project(pos + V{0, 2.99f, 0});
                if (pt.x > 140 && pt.x < w - 140 && pt.y > 125 && pt.y < h - 183)
                    text(pt.x, pt.y, format("{}    {} m", g.contact().name, int(distance)), 17, 0x83ffcd, .5f,
                         bold);
            }
        }
        for (auto &e : g.enemies)
            if (g.visible(e) && e.hp > 0 && dist(e.p, a.p) < 24 &&
                g.world.sight(view.scene.pos(), e.p + V{0, e.type == 2 ? 3.f : 1.21f, 0})) {
                auto pos = project(e.p + V{0, e.type == 2 ? 6.18f : 1.63f, 0});
                float width = e.type == 2 ? 230.f : 88.f;
                if (e.type != 2 || g.target < 0) {
                    text(pos.x, pos.y - 22,
                         e.type == 3 ? (g.raid.frost.on ? "얼음 감옥" : "결계 수정") : e.type == 2 ? (g.raid.frost.on ? "서리 동력핵" : g.raid.active ? "일식의 수호자" : "봉인 수호자")
                         : e.type    ? "가시 짐승"
                                     : "멧돼지",
                         16, 0xffb6a2, .5f, bold);
                    bar(pos.x - width / 2, pos.y, width, 6, e.hp / e.maxhp, 0xff7757, 0xb42a30);
                }
                if (e.type != 2 && e.wind > 0) {
                    bool quick = e.wind <= .22f;
                    bar(pos.x - width / 2, pos.y + 8, width, 4, 1 - e.wind / .56f, quick ? 0x80fff2 : gold,
                        quick ? 0x35bdc4 : 0xff8a21);
                }
                if (e.type == 2 && e.wind > 0) {
                    rect(cx - 143, 102, 286, 43, 0x311221, 218, 4);
                    bool quick = e.wind <= .22f && dist(e.strike, a.p) < e.blast() && g.dodge <= 0;
                    text(cx, 109,
                         quick     ? "Q    지금 회피"
                         : e.comet ? "낙성   ·   보라색 원 이탈"
                                   : "대지 강타   ·   Q 회피",
                         20,
                         quick     ? 0x71fff4
                         : e.comet ? 0xffb3e8
                                   : 0xffbe84,
                         .5f, bold);
                    bar(cx - 141, 140, 282, 4, 1 - e.wind / 1.26f, gold, e.comet ? 0xe144bb : 0xff4619);
                }
            }
        for (auto &n : g.numbers) {
            auto p = project(n.p);
            float side = array<int, 5>{0, -1, 1, -2, 2}[n.lane] * (58 + 24 * n.age);
            float size = (n.text.ends_with('!') ? 38.f : 26.f) + 8 * sat(1 - n.age * 8);
            text(p.x + side, p.y - n.age * 82 + (n.lane % 2) * 18, n.text, size, n.color, .5f, serif,
                 int(255 * sat((.84f - n.age) * 3)));
        }
        for (int j = 0; j < g.alliesCount(); j++) {
            bool mounted = g.party[j].mounted;
            if (view.obscuresPlayer(g.party[j].p, mounted ? 2.8f : 2.f) ||
                dist(g.party[j].p, view.scene.pos()) < (mounted ? 2.15f : 1.25f))
                continue;
            auto p = project(g.party[j].p + V{0, mounted ? 3.05f : 2.27f, 0});
            text(p.x, p.y, allies[j], 15, ice, .5f, bold);
        }
        if (a.gardenGuide && !g.dialog && !g.trial.active) {
            int k = lunar::next(a.mirrors);
            V o = k == 3 ? lunar::center : lunar::mirrors[k];
            float meters = dist(a.p, o);
            if (meters > 3.21f) {
                auto p = project(o + V{0, 4.31f, 0});
                if (p.x < 90 || p.x > w - 355 || p.y < 105 || p.y > h - 192) {
                    float diff = remainder(heading(o - a.p) - g.yaw, tau);
                    p = {cx + clamp(diff / 1.45f, -1.f, 1.f) * (cx - 134), h * .27f};
                }
                p.x = clamp(p.x, 109.f, w - 340.f);
                unsigned hue = k == 3 ? 0x8cfaff : lunar::colors[k];
                rect(p.x - 89, p.y - 39, 178, 31, ink, 183, 4);
                text(p.x, p.y - 35,
                     format("{}    {} m", k == 3 ? string("중앙 구체") : string(lunar::names[k]) + "의 거울",
                            int(meters)),
                     16, hue, .5f, bold);
                diamond(p.x, p.y + 4, 9, ink);
                diamond(p.x, p.y + 4, 6, hue);
            }
        } else if (!g.raid.active && !g.done() && !g.dialog) {
            V o = g.objective();
            float d0 = dist(a.p, o);
            auto p = project(o + V{0, q.kind == Talk ? 3.44f : 2.5f, 0});
            if (p.x < 80 || p.x > w - 85 || p.y < 75 || p.y > h - 176) {
                float diff = remainder(heading(o - a.p) - g.yaw, tau);
                p = {cx + clamp(diff / 1.33f, -1.f, 1.f) * (cx - 55), h * .39f};
            }
            if (q.kind != Boss && q.kind != Hunt || d0 > 17) {
                diamond(p.x, p.y, 11, ink);
                diamond(p.x, p.y, 8, gold);
                diamond(p.x, p.y, 4, ink);
                text(p.x, p.y - 27, d0 < 12 ? q.who : format("{}   {} m", q.who, int(d0)), 17, gold, .5f, bold);
            }
        }
        panel(64, 32, 261, 78);
        crest(61, 70, 41, rgbColor());
        d->PushClipRect(pt(110, 38), pt(219, 68), true);
        text(115, 40, a.name, 19, pale, 0, bold);
        d->PopClipRect();
        text(309, 42, jobs[a.job], 15, gold, 1);
        bar(111, 69, 199, 14, g.health / g.maxHP(), 0x9fd953, 0x368148);
        bar(111, 88, 199, 10, g.mana / 100, 0x55caff, 0x3555b8);
        text(211, 66, format("{} / {}", int(g.health), g.maxHP()), 14, white, .5f, bold);
        circle(85, 99, 15, ink);
        circle(85, 99, 15, brass, 255, 1.5f);
        text(85, 88, to_string(g.level()), 18, gold, .5f, serif);
        for (int i = 0; i < g.alliesCount(); i++) {
            float y = 137 + i * 54.f;
            rect(58, y, 162, 42, ink, 224, 4);
            box(58, y, 162, 42, brass);
            crest(51, y + 20, 22, dyes[i + 1]);
            text(87, y + 3, allies[i], 16, ice, 0, bold);
            auto &f = g.party[i];
            text(205, y + 6,
                 f.hp <= 0   ? "전투 불능"
                 : g.raid.frost.on && g.raid.binds() && i == frost::Chimes::healer ? "결빙"
                 : f.fleeing ? "대피"
                 : g.raid.frost.on ? array<const char *, 3>{"방어", "치유", "공격"}[i]
                 : f.mounted ? "탑승"
                             : array<string, 3>{"기사", "술사", "추적자"}[i],
                 13, f.fleeing ? gold : pale, 1);
            bar(86, y + 27, 120, 7, g.party[i].hp / 100, 0x8bcf69, 0x348958);
        }
        if (g.alliesCount()) {
            float yy = 137 + 54 * g.alliesCount();
            rect(31, yy, 188, 33, ink, 195, 4);
            text(44, yy + 5, format("G    대형   ·   {}", orders[a.formation]), 16, gold, 0, bold);
        }
        if (g.raid.frost.on)
            belfryPanel();
        else if (g.raid.active)
            sanctumPanel();
        else {
            map(w - 134, 137, 100, false);
            if (!g.room.inside() && !g.dialog && !g.trial.active && dist(a.p, aerie::dock) < 17) {
                rect(cx - 179, 156, 358, 43, ink, 218, 6);
                text(cx, 165, "8    비행선 관광       9    직접 조종", 18, gold, .5f, bold);
            } else if (!g.room.inside() && !g.dialog && !g.trial.active && water::nearLanding(a.p)) {
                rect(cx - 159, 156, 318, 43, ink, 218, 6);
                text(cx, 165, "0     달물 나루에서 뱃놀이", 18, gold, .5f, bold);
            }
            rect(w - 232, 228, 196, 32, ink, 236, 5);
            box(w - 232, 228, 196, 32, brass);
            text(w - 134, 232, g.zone(), 17, gold, .5f, bold);
            float x = w - 309, y = 297;
            d->AddRectFilledMultiColor(pt(x - 41, y - 12), pt(w, y + 133), color(ink, 118), color(ink, 183),
                                       color(ink, 116), color(ink, 39));
            text(x, y,
                 g.trial.active ? format("전투 연습     {:.1f}초", g.trial.time)
                                : format("여정   {0:02} / 16", min(a.quest + 1, 16)),
                 17, gold, 0, bold);
            line(x, y + 29, w - 28, y + 29, brass, 1.5f);
            diamond(x + 3, y + 29, 3, gold);
            text(x, y + 39, g.done() ? "왕국의 별지기" : q.title, 21, pale, 0, bold);
            text(x, y + 75,
                 g.done() ? "모든 의뢰 완료" : q.detail + (q.need > 1 ? format("   {}/{}", a.count, q.need) : ""), 16,
                 white, 0, bold);
            if (!g.done() && q.kind == Ride)
                text(x, y + 103, "R  탑승    T  탈것 교체", 16, gold);
            if (a.quest == 14 && a.p.x > 40)
                text(x, y + 103, "M  마을 거점으로 이동", 16, gold);
            if (g.trial.active) {
                rect(x - 15, y + 121, 304, 119, ink, 195, 5);
                text(x, y + 133, format("완벽 회피   {}      3연타   {}", g.trial.perfect, g.trial.finishers), 17, ice,
                     0, bold);
                text(x, y + 172, "1    길게 눌러 연속 공격", 16, pale);
                text(x, y + 204, "Q    강타 직전 회피", 16, pale);
            } else if (g.pending()) {
                rect(x - 15, y + 139, 302, g.tracking() ? 74 : 37, ink, 174, 5);
                text(x, y + 146, format("V    별맞이 잔치   ·   {} / 3", a.delivery), 16, 0x8af4c9, 0, bold);
                if (g.tracking())
                    text(x, y + 178, format("{}   {} m", g.contact().delivery, int(dist(a.p, g.contact().p))), 16,
                         pale);
            }
            float nextLine = y + (g.pending() ? (g.tracking() ? 223 : 184) : 139);
            if (!g.trial.active && g.target < 0) {
                rect(x - 15, nextLine, 302, a.seeking ? 72 : 37, ink, 185, 4);
                text(x, nextLine + 7,
                     a.song == 2 && !a.seeking ? (a.whale ? "K    별고래 돌려보내기" : "K    별고래 부르기")
                                               : format("J    별고래의 노래   ·   {} / 2", a.song),
                     16, 0xdec2ff, 0, bold);
                if (a.seeking)
                    text(x, nextLine + 37,
                         format("{}    {} m", hallName(g.destination()), int(dist(a.p, entrance(g.destination())))),
                         16, pale);
                nextLine += a.seeking ? 81 : 46;
            }
            if (!g.trial.active && g.target < 0) {
                int k = lunar::next(a.mirrors);
                rect(x - 15, nextLine, 302, a.gardenGuide ? 72 : 37, ink, 185, 4);
                text(x, nextLine + 7,
                     k == 3 ? "U    달숨 정원   ·   거점 개방"
                            : format("U    달숨 정원   ·   {} / 3", lunar::count(a.mirrors)),
                     16, 0x8cfaff, 0, bold);
                if (a.gardenGuide)
                    text(x, nextLine + 37,
                         format("{}    {} m", k == 3 ? string("중앙 구체") : string(lunar::names[k]) + "의 거울",
                                int(dist(a.p, k == 3 ? lunar::center : lunar::mirrors[k]))),
                         16, pale);
                nextLine += a.gardenGuide ? 81 : 46;
            }
            if (g.celebrates()) {
                float sy = nextLine;
                rect(x - 15, sy, 302, 37, ink, 178, 4);
                text(x, sy + 7,
                     g.festival.active()
                         ? format("별맞이 잔치   ·   {}초", int(ceil(Festival::duration - g.festival.age)))
                         : "F9    별맞이 잔치 다시 보기",
                     16, gold, 0, bold);
            }
            if (g.target >= 0) {
                auto &e = g.enemies[g.target];
                panel(cx - 172, 29, 344, 58);
                text(cx, 35,
                     e.type == 2 ? (e.enraged() ? "봉인 수호자  ·  격노" : "봉인 수호자")
                     : e.type    ? "가시 짐승"
                                 : "멧돼지",
                     19, 0xffc88b, .5f, bold);
                text(cx + 148, 37, format("{}%", int(ceil(100 * e.hp / e.maxhp))), 16, pale, 1, bold);
                bar(cx - 151, 64, 302, 10, e.hp / e.maxhp, 0xff6e51, 0xa61c26);
            }
        }
        if (!g.dialog && (g.counter > 0 || g.dodgeCue > 0)) {
            rect(cx - 169, h - 216, 338, 48, 0x07283d, 230, 5);
            text(cx, h - 209,
                 g.dodgeCue > 0 ? "완벽 회피    ·    마력 +20"
                 : !g.trial.active && g.stormRecord.bolt()
                     ? format("폭풍 반격    +60% · 낙뢰    {:.1f}초", g.counter)
                     : format("반격    피해 +60%    {:.1f}초", g.counter),
                 21, 0x88fff3, .5f, bold);
            bar(cx - 166, h - 171, 332, 3, g.counter / 3, 0x9bfff1, 0x3cb2c9);
        }
        if (g.chainTime > 0 && !g.dialog && !g.usable() && !g.canTrade()) {
            for (int j = 0; j < 3; j++) {
                float px = cx + (j - 1) * 32;
                diamond(px, h - 134, 12, ink);
                diamond(px, h - 134, 9, j < g.chain ? g.chain == 3 ? 0x8bffef : gold : 0x566b82);
            }
            bar(cx - 56, h - 117, 112, 3, g.chainTime / 1.18f, gold, brass);
        }
        if (weather.winter && !g.trial.active) {
            rect(27, h - 219, 166, 32, ink, 180, 5);
            text(37, h - 214, format("F5   겨울    ·    {}", weather.label()), 16, 0xb7edff, 0, bold);
        }
        if (!g.raid.active && g.toastTime > 0 && g.enemies.back().wind <= 0)
            text(cx, 111, g.toast, 26, gold, .5f, bold, int(255 * sat(g.toastTime * 1.44f)));
        for (int i = 0; i < int(g.log.size()); i++)
            text(28, h - 107 - (g.log.size() - 1 - i) * 23, g.log[i], 15, i + 1 == g.log.size() ? pale : 0xd5d6c7);
        text(28, h - 56,
             g.trial.active ? "우클릭 드래그  시점     H  조작법"
                            : "우클릭 드래그  시점     H  조작법     F2  외모",
             16, white, 0, bold);
        text(w - 31, h - 56,
             g.raid.active ? "T 유지  표적 추적     Esc  메뉴" : g.trial.active ? "G  대형      P  사진      Esc  연습 메뉴"
                            : "O  두 대륙   F11  던전   F1  토벌   B  가방   M  지도",
             16, white, 1, bold);
        float left = cx - 236;
        panel(left - 16, h - 105, 504, 78);
        for (int i = 0; i < 7; i++) {
            float xx = left + 31 + i * 68.f, yy = h - 66;
            bool order = i == 6 && g.trial.active;
            icon(order ? 7 : i, xx, yy, 28);
            constexpr const char *keys[] = {"1", "2", "3", "4", "5", "Q", "R"};
            rect(xx - 27, yy - 27, 17, 18, ink, 231);
            text(xx - 18, yy - 28, order ? "G" : keys[i], 15, pale, .5f, bold);
            float wait = i < 4 ? g.cd[i] : i == 5 ? g.dodge : 0;
            if (wait > 0) {
                rect(xx - 27, yy - 27, 54, 54, ink, 178);
                text(xx, yy - 13, format("{:.1f}", wait), 21, white, .5f, bold);
            }
            if (i == 4)
                text(xx + 23, yy + 6, to_string(a.potions), 16, white, 1, bold);
            if (hot(xx - 28, yy - 28, 56, 56) && !g.dialog && mode == Mode::Game) {
                string label = i < 4    ? skillNames[a.job][i]
                               : i == 4 ? "생명 물약"
                               : i == 5 ? "회피"
                                        : mounts[a.mount];
                constexpr const char *tips[][3] = {
                    {"가까운 적을 대검으로 공격", "적 앞으로 돌진해 주변을 공격",
                     "빛의 기둥으로 넓은 범위를 공격"},
                    {"별빛을 발사해 먼 적을 공격", "일반 적의 이동 속도를 2.3초간 감소",
                     "별을 떨어뜨려 넓은 범위를 공격"},
                    {"먼 적에게 빠르게 화살을 발사", "폭발로 표적 주변까지 공격", "회오리로 넓은 범위를 공격"}};
                string detail = i < 3         ? tips[a.job][i]
                                : i == 3      ? (!g.trial.active && g.belfry.earned(0) ? "체력 110 회복 및 동료 전원 부활" : "체력 86 회복 및 동료 전원 부활")
                                : i == 4      ? "물약 1개를 사용해 체력 95 회복"
                                : i == 5      ? "이동 방향으로 회피 · 제자리에서 후퇴"
                                : a.quest < 4 ? "목동의 의뢰 완료 후 사용 가능"
                                              : "탑승 또는 하차 · T로 탈것 변경";
                if (order) {
                    label = format("동료 지시  ·  {}", orders[a.formation]);
                    detail = format("클릭하면 {} 대형으로 변경", orders[(a.formation + 1) % 3]);
                }
                int prompts =
                    int(g.usable()) + int(g.canTrade()) + int(g.nearby() != Hall::Outside) + int(g.shrine() >= 0);
                float tipY = yy - (prompts                            ? 196.f + 49.f * (prompts - 1)
                                   : g.counter > 0 || g.chainTime > 0 ? 196.f
                                                                      : 129.f);
                panel(xx - 168, tipY, 336, 77);
                if (i < 4)
                    label += format("    ·    마력 {}", array<int, 4>{0, 17, 33, 26}[i]);
                text(xx, tipY + 10, label, 18, gold, .5f, bold);
                text(xx, tipY + 41, detail, 16, pale, .5f);
            }
        }
        bar(cx - 251, h - 18, 502, 5, (a.xp % 140) / 140.f, 0xf5ce63, 0xb36c24);
        if (int k = g.shrine(); k >= 0) {
            string prompt = k == 3 ? (a.mirrors == lunar::finish ? "별빛 다시 보기" : "거울 찾기")
                                   : format("{}의 거울    {}", lunar::names[k],
                                            lunar::aligned(a.mirrors, k) ? "연결 확인" : "돌리기");
            unsigned col = k == 3 ? 0x99ffff : lunar::colors[k];
            rect(cx - 166, h - 174, 332, 45, ink, 226, 4);
            box(cx - 166, h - 174, 332, 45, col);
            text(cx, h - 165, "F     " + prompt, 19, col, .5f, bold);
        }
        if (g.nearby() != Hall::Outside) {
            float y0 = h - 174 - (int(g.usable()) + int(g.canTrade())) * 49;
            rect(cx - 166, y0, 332, 45, ink, 229, 4);
            box(cx - 166, y0, 332, 45, 0xdfb5ff);
            text(cx, y0 + 9, format("J     {}    들어가기", hallName(g.nearby())), 19, 0xe2c5ff, .5f, bold);
        }
        if (g.canTrade() && !g.dialog) {
            float sy = h - (g.usable() ? 223.f : 174.f);
            rect(cx - 153, sy, 306, 45, ink, 225, 4);
            box(cx - 153, sy, 306, 45, 0x71e6bb);
            text(cx, sy + 9, string("E     ") + g.contact().name + "    배달", 19, 0x8bf8cb, .5f, bold);
        }
        if (g.usable() && !g.dialog) {
            rect(cx - 148, h - 174, 296, 45, ink, 215, 4);
            box(cx - 148, h - 174, 296, 45);
            text(cx, h - 165, "F     " + q.who + "    " + (q.kind == Talk ? "대화" : "조사"), 19, pale, .5f, bold);
        }
        if (g.dialog && !g.portrait()) {
            panel(cx - 346, h - 312, 692, 178);
            text(cx - 317, h - 294, q.who, 22, gold, 0, bold);
            text(cx - 317, h - 249, q.line, 19);
            if (button(cx + 164, h - 192, 158, 40, "F    확인", false, true))
                g.interact();
        }
    }
    unsigned rgbColor() { return dyes[g.hero.dye]; }
    void menu() {
        float cx = w / 2, cy = h / 2;
        auto &a = g.hero;
        rect(0, 0, w, h, 0x050d1b, 139);
        if (g.raid.active && mode == Mode::Pause) {
            sanctumMenu();
            return;
        }
        if (g.trial.active && mode == Mode::Pause) {
            const auto &t = g.trial;
            panel(cx - 315, cy - 274, 630, 548);
            text(cx, cy - 241, "전 투   연 습", 18, ice, .5f, bold);
            text(cx, cy - 197,
                 t.result > 0   ? "수호자 격파"
                 : t.result < 0 ? "여행자 쓰러짐"
                                : "잠시 쉬어가기",
                 32, gold, .5f, bold);
            ornament(cx, cy - 142, 260);
            text(cx, cy - 111, format("{}     ·     {:.1f}초", jobs[a.job], t.time), 20, pale, .5f, bold);
            for (int i = 0; i < 3; i++) {
                float x = cx + (i - 1) * 176;
                rect(x - 82, cy - 60, 164, 85, 0x203347, 188, 4);
                text(x, cy - 51, array<string, 3>{"직접 준 피해", "완벽 회피", "3연타"}[i], 16, ice, .5f);
                text(x, cy - 23, to_string(array<int, 3>{t.damage, t.perfect, t.finishers}[i]), 30, gold, .5f,
                     serif);
            }
            if (!t.result && button(cx - 208, cy + 51, 416, 48, "계속하기"))
                mode = Mode::Game;
            if (t.result)
                text(cx, cy + 62, "연습 결과는 여정에 저장되지 않습니다", 17, pale, .5f);
            if (button(cx - 208, cy + 114, 416, 50, "F6    다시 도전", false, true))
                practice(true);
            if (button(cx - 208, cy + 178, 416, 49, "캐릭터 선택으로 돌아가기"))
                practice(false);
            return;
        }
        if (mode == Mode::Map) {
            panel(cx - 507, cy - 367, 1014, 734);
            map(cx - 161, cy + 12, 304, true);
            text(cx + 303, cy - 323, "왕국 지도", 31, gold, .5f, bold);
            ornament(cx + 303, cy - 274, 137);
            text(cx + 303, cy - 258, "활성화된 거점으로 이동", 17, pale, .5f);
            for (int i = 0; i < 4; i++) {
                int stage = array<int, 4>{0, 5, 8, 15}[i];
                string title = array<string, 4>{"해오름 마을", "풍차 언덕", "동쪽 초소", "아스텔 왕성"}[i];
                if (button(cx + 160, cy - 215 + i * 63, 290, 51,
                           title + (a.quest < stage ? "    ·    잠김" : "")) &&
                    a.quest >= stage) {
                    g.travel(array<V, 4>{land(0, 0), land(-25, 18), land(45, 32), land(-4, 79)}[i]);
                    mode = Mode::Game;
                }
            }
            line(cx + 168, cy + 185, cx + 187, cy + 185,
                 a.gardenGuide  ? 0x5dfaff
                 : a.seeking    ? 0xdba9ff
                 : g.tracking() ? 0x54ffb9
                                : gold,
                 3);
            text(cx + 198, cy + 173, "길 안내", 17, gold);
            diamond(cx + 177, cy + 220, 7, 0xffdf45);
            text(cx + 198, cy + 208, "현재 목표", 17);
            diamond(cx + 177, cy + 255, 6, ice);
            text(cx + 198, cy + 243, "파티원", 17);
            circle(cx + 305, cy + 185, 5, 0xee6655);
            text(cx + 325, cy + 173, "적", 17);
            diamond(cx + 305, cy + 220, 6, 0x54ffb9);
            text(cx + 325, cy + 208, "배달 목적지", 17);
            diamond(cx + 305, cy + 255, 6, 0xcf9eff);
            text(cx + 325, cy + 243, "여관과 천문대", 17, 0xdec2ff);
            if (button(cx + 160, cy + 37, 290, 51,
                       a.quest >= 8 ? "별바람 비행항으로 이동" : "별바람 비행항    ·    잠김") &&
                a.quest >= 8) {
                g.travel(aerie::arrival);
                g.yaw = heading(aerie::dock - aerie::arrival);
                g.pitch = -.236f;
                view.boom = -1;
                mode = Mode::Game;
            }
            if (button(cx + 160, cy + 100, 290, 51,
                       a.mirrors == lunar::finish ? "달숨 정원으로 이동"
                       : a.gardenGuide            ? "달숨 정원 안내 끄기"
                                                  : "달숨 정원 길 안내")) {
                if (a.mirrors == lunar::finish)
                    g.travel(lunar::arrival);
                else
                    g.toggleGarden();
                mode = Mode::Game;
            }
        } else {
            panel(cx - 317, cy - 300, 634, 600);
            ornament(cx, cy - 206, 254);
            if (mode == Mode::Help && g.room.inside()) {
                text(cx, cy - 269, "별고래의 노래", 28, gold, .5f, bold);
                const char *lines[] = {"여관 난롯가에서 F로 쉬며 다섯 음을 배웁니다.",
                                       "왕립 천문대의 수정 앞으로 가서 F를 누르세요.",
                                       "선율이 끝나면 1 ~ 4 키나 화면의 버튼으로 연주합니다.",
                                       "Space로 다시 듣고 F로 연주를 끝낼 수 있습니다.",
                                       "처음 완성하면 별고래와 75골드를 받습니다.",
                                       "K를 눌러 별고래를 부르거나 돌려보내세요.",
                                       "W A S D    이동      우클릭 드래그    시점 회전",
                                       "P    사진      J    밖으로 나가기",
                                       "실내에서 저장한 여정은 건물 앞에서 이어집니다."};
                for (int i = 0; i < 9; i++)
                    text(cx, cy - 183 + 41 * i, lines[i], 18, i == 4 ? gold : pale, .5f);
            } else if (mode == Mode::Help && g.trial.active) {
                text(cx, cy - 269,
                     format("{}   ·   {}", jobs[a.job], g.raid.active ? g.raid.name() : "보스 전투 연습"), 28,
                     gold, .5f, bold);
                auto row = [&](int n, string name, string detail) {
                    float y = cy - 181 + n * 32.f;
                    text(cx - 274, y, name, 17, gold);
                    text(cx - 62, y, detail, 17);
                };
                row(0, "W A S D   /   Shift", "이동   /   달리기");
                row(1, "우클릭 드래그   /   휠", "시점 회전   /   거리 조절");
                row(2, format("1     {}", skillNames[a.job][0]), "길게 눌러 3연타   ·   마지막 타격 +48%");
                row(3, format("2     {}", skillNames[a.job][1]),
                    array<const char *, 3>{"적에게 돌진한 뒤 주변 공격",
                                           "냉기 공격   ·   수호자는 감속에 면역",
                                           "표적 주변에 폭발 피해"}[a.job]);
                row(4, format("3     {}", skillNames[a.job][2]), "넓은 범위에 피해   ·   마력 33");
                row(5, format("4     {}", skillNames[a.job][3]), "체력 86 회복   ·   동료 전원 부활");
                row(6, "5     생명 물약",
                    g.raid.active ? "체력 95 회복   ·   던전 전용" : "체력 95 회복   ·   연습마다 3개 지급");
                row(7, "Q    완벽 회피", g.raid.frost.on ? "쌍날 적중 직전 0.22초에 회피하면 마력 +20" : "공격 직전 0.22초 안에 회피하면 마력 +20");
                row(8, "완벽 회피 후 반격", "3초 안에 적중한 공격 한 번에 피해 +60%");
                row(9, "G    동료 지시", "균형   /   집중 공격   /   집결");
                if (g.raid.frost.on) {
                    row(10, "E    도발", "파티원 대신 빙창을 받습니다");
                    row(11, "F    반사", "1.15초간 방어   ·   반사 두 번에 무력화");
                } else if (g.raid.active) {
                    row(10, "E    시전 차단", "절멸을 끊으면 3초간 피해 +40%");
                    row(11, "Tab   /   T", "다음 표적   /   길게 눌러 표적 추적");
                } else {
                    row(10, "P   /   F8   /   F12", "사진 모드   /   화면 표시   /   촬영");
                    row(11, "Esc   /   H", "연습 메뉴   /   조작 안내");
                }
            } else if (mode == Mode::Help) {
                text(cx, cy - 269, "조작 안내", 28, gold, .5f, bold);
                const char *controls[][2] = {
                    {"W A S D   /   Shift", "이동   /   달리기"},
                    {"우클릭 드래그   /   휠", "시점 회전   /   거리 조절"},
                    {"F   /   Tab", "상호작용   /   대상 전환"},
                    {"좌클릭 또는 1   /   2 · 3 · 4", "기본 공격   /   전투 기술과 회복"},
                    {"Q   /   5", "회피   /   생명 물약"},
                    {"Space   /   공중에서 Space", "점프   /   활공 전환"},
                    {"R   /   T", "탑승 및 하차   /   탈것 교체"},
                    {"G", "동료 대형과 전투 지시 변경"},
                    {"E   /   V   /   F9", "배달 대화   /   길 안내   /   잔치"},
                    {"B   /   M", "가방과 강화   /   지도와 거점 이동"},
                    {"P / F5 / F7 / F8 / F10 / F12", "사진 / 겨울 / 날씨 / 화면 / 시간 / 촬영"},
                    {"J  /  K  /  U", "실내 안내 및 입장  /  별고래  /  달숨 정원"},
                    {"F2   /   사진 모드의 1 ~ 4", "외모 꾸미기   /   표정과 자세"},
                    {"Esc   /   H", "일시 정지   /   조작 안내"}};
                for (int i = 0; i < int(size(controls)); i++) {
                    text(cx - 275, cy - 182 + i * 28, controls[i][0], 17, gold);
                    text(cx + 3, cy - 182 + i * 28, controls[i][1], 17);
                }
            } else if (mode == Mode::Bag) {
                text(cx, cy - 269, "여행 가방", 28, gold, .5f, bold);
                text(cx, cy - 209,
                     g.stormRecord.bonus()
                         ? format("폭풍의 문장   ·   생명력 +{}    /    반격 시 연쇄 낙뢰 +{}{}",
                                  g.stormRecord.bonus(), g.stormRecord.bolt(),
                                  g.stormRecord.port.restored() ? "   /   초당 마력 +2" : "")
                     : g.rest > 0 ? "전투가 끝난 뒤 F1으로 토벌에 도전하세요"
                                  : "F1    폭풍의 심장 토벌로 문장 획득",
                     17, ice, .5f, bold);
                if (g.sanctum.earned(0))
                    text(cx, cy - 241,
                         g.sanctum.earned(1)
                             ? "일식의 인장   ·   3연타 회복 +8    /    완벽 회피 시 기술 대기시간 -1.5초"
                             : "일식의 인장   ·   3연타 회복 +8",
                         16, gold, .5f, bold);
                if (g.belfry.earned(0))
                    text(cx, cy - 143, g.belfry.earned(1)
                         ? "서리의 인장   ·   4번 기술 회복량 +24    /    동료 공격 피해 +20%"
                         : "서리의 인장   ·   4번 기술 회복량 +24", 16, ice, .5f, bold);
                text(cx, cy - 173,
                     format("{}     Lv. {}     {}     {} G", a.name, g.level(), jobs[a.job], a.coins), 21,
                     pale, .5f, bold);
                icon(0, cx - 230, cy - 73, 36);
                text(cx - 164, cy - 98, format("별의 유물   +{}", a.upgrade), 22, gold);
                text(cx - 164, cy - 65, "강화할 때마다 기본 위력 12.6% 증가", 17);
                if (button(cx + 77, cy - 28, 192, 45, a.upgrade < 6 ? "강화    65 G" : "최대 강화") &&
                    a.coins >= 65 && a.upgrade < 6) {
                    a.coins -= 65;
                    a.upgrade++;
                    g.sound.play("accept");
                    g.save();
                }
                icon(4, cx - 230, cy + 87, 36);
                text(cx - 164, cy + 57, format("생명 물약   × {}", a.potions), 22, gold);
                text(cx - 164, cy + 94, "생명력 95 회복", 17);
                if (a.bread > 0 && button(cx - 264, cy + 131, 279, 42, format("별빵 × {}    모두 회복", a.bread)))
                    g.eat();
                if (button(cx + 77, cy + 126, 192, 45, "구입    15 G") && a.coins >= 15) {
                    a.coins -= 15;
                    a.potions++;
                    g.save();
                }
            } else {
                text(cx, cy - 269, "잠시 쉬어가기", 28, gold, .5f, bold);
                if (button(cx - 186, cy - 167, 372, 51, "계속하기", false, true))
                    mode = Mode::Game;
                if (button(cx - 186, cy - 99, 372, 51, "조작 안내"))
                    mode = Mode::Help;
                if (button(cx - 186, cy - 31, 372, 51, g.sound.muted ? "소리 켜기" : "소리 끄기")) {
                    g.sound.muted = !g.sound.muted;
                    g.sound.update(a.p, g.room.id);
                }
                if (button(cx - 186, cy + 37, 372, 51, g.room.inside() ? "밖으로 나가기" : "마을로 귀환")) {
                    if (g.room.inside())
                        g.leaveHall();
                    else
                        g.travel(land(0, 0));
                    mode = Mode::Game;
                }
                if (button(cx - 186, cy + 105, 372, 51, "저장 후 종료"))
                    quit = true;
                text(cx, cy + 221, "S T A R F A L L", 21, brass, .5f, serif);
                return;
            }
        }
        if (button(cx + (mode == Mode::Map ? 191 : -113), cy + (mode == Mode::Map ? 292 : 219), 226, 49,
                   "닫기    Esc"))
            mode = Mode::Game;
    }
    void drawDirector() {
        auto &editor = scenery.director;
        auto &list = editor.preview ? editor.show : editor.seq;
        if (editor.preview && list.voyage) {
            float cx = w * .5f, t = editor.playhead;
            int k = editor.segment;
            const char *labels[] = {"출항 준비", "이륙", "선수 갑판", "달물 강 상공", "귀항", "별빛 정박장"};
            d->AddRectFilledMultiColor(pt(0, 0), pt(w, 154), color(ink, 215), color(ink, 215), 0, 0);
            d->AddRectFilledMultiColor(pt(0, h - 156), pt(w, h), 0, 0, color(ink, 238), color(ink, 238));
            text(54, 36, "S T A R W I N D     /     0" + to_string(k + 1), 19, gold, 0, serif);
            text(54, 68, format("별바람 비행선    ·    {}", labels[k]), 30, pale, 0, bold);
            text(w - 54, 43, "9   직접 조종       F8   안내 숨기기       F11   MP4 저장       F4   내리기", 18,
                 white, 1, bold);
            text(w - 54, 78, format("{:04.1f}초   /   36초    ·    고도 {:.1f} m", t, aerie::at(t).p.y), 17, ice,
                 1, bold);
            for (int i = 0; i < 6; i++) {
                float x = cx - 342 + i * 114;
                rect(x, h - 98, 109, 3, white, 118);
                float f = clamp(t / 6 - i, 0.f, 1.f);
                if (f > 0)
                    rect(x, h - 98, 109 * f, 3, gold);
            }
            text(cx, h - 68,
                 editor.notice > 0 ? editor.label
                 : editor.worker   ? "영상 저장 중    ·    Saved/Films"
                                   : format("Space    {}       좌우 방향키    1초 이동       8    다시 탑승       "
                                            "Enter    편집으로",
                                            editor.hold ? "재생" : "일시 정지"),
                 18, pale, .5f, bold);
            return;
        }
        int n = list.count();
        int active = editor.preview ? editor.segment : editor.selected;
        float cx = w * .5f;
        auto q = editor.current;
        d->AddRectFilledMultiColor(pt(0, 0), pt(w, 157), color(ink, 228), color(ink, 228), 0, 0);
        d->AddRectFilledMultiColor(pt(0, h - 245), pt(w, h), 0, 0, color(ink, 240), color(ink, 240));
        text(54, 37, "S T A R F A L L     /     D I R E C T O R", 19, gold, 0, serif);
        text(54, 71, editor.preview ? (editor.hold ? "일시 정지" : "동선 재생") : "풍경 촬영", 32, pale, 0, bold);
        text(w - 54, 38, "F8   화면 표시      F11   MP4 저장      F12   사진      C   촬영 닫기", 18, white, 1,
             bold);
        if (editor.preview) {
            text(w - 54, 73, "Space   재생과 정지      좌우 방향키   1초 이동      Enter   편집으로", 17, gold, 1,
                 bold);
        } else {
            text(w - 54, 73,
                 "WASD   이동      E / Q   높이      휠   화각      F5   계절      F7   날씨      F10   시간대",
                 17, gold, 1, bold);
        }
        rect(cx - 595, h - 186, 1190, 156, ink, 223, 9);
        box(cx - 594, h - 185, 1188, 154, brass, 1, 143);
        float left = cx - 562, right = cx + 562;
        text(left, h - 170, format("구도   {:02} / {:02}     ·     총 {}초", active + 1, n, list.length()), 18,
             gold, 0, bold);
        string detail = q.snow ? "겨울" : "기본";
        if (n) {
            const auto &v = list.marks[active];
            detail = format("{}초    ·    {}", v.duration,
                            active == n - 1     ? "마지막 구도"
                            : v.cut             ? "장면 전환"
                            : list.hard[active] ? "자동 전환"
                                                : "부드러운 이동");
        }
        text(cx, h - 170, editor.preview ? format("{:05.2f}초", editor.playhead) : detail, 18, white, .5f, bold);
        text(right, h - 170,
             format("{}    /    {:.0f}°    /    높이 {:.1f} m", q.snow ? "겨울" : "기본", q.lens, q.p.y), 17, ice,
             1, bold);
        float cell = (right - left) / cinema::capacity;
        for (int k = 0; k < cinema::capacity; k++) {
            float x = left + k * cell;
            unsigned col = k == active ? gold : k < n ? (list.marks[k].snow ? ice : 0x87d3b4) : 0x46596c;
            rect(x, h - 130, cell - 5, 28, col, k == active ? 238 : k < n ? 138 : 81, 3);
            if (k < n) {
                text(x + (cell - 5) * .5f, h - 128, format("{:02}", k + 1), 16, k == active ? ink : white, .5f,
                     bold);
                if (k < n - 1 && list.hard[k])
                    line(x + cell - 3, h - 133, x + cell - 3, h - 100, gold, 2);
            }
        }
        if (editor.preview) {
            float r = editor.playhead / list.length();
            line(left, h - 74, right, h - 74, 0x46596c, 3);
            line(left, h - 74, left + 1124 * r, h - 74, gold, 3);
            diamond(left + 1124 * r, h - 74, 7, gold);
        } else {
            text(cx, h - 91,
                 "K   추가      Shift+K   교체      PgUp / PgDn   구도 선택      ↑ / ↓   초 조절      X   장면 "
                 "전환      Backspace   삭제      Z   되돌리기",
                 16, pale, .5f, bold);
            text(cx, h - 61,
                 "Enter   내 동선 재생       L   예시 보기       1 ~ 7   장소       8   비행선       R   구도 "
                 "초기화",
                 16, gold, .5f, bold);
        }
        if (editor.notice > 0 || editor.worker) {
            rect(cx - 320, h - 254, 640, 46, ink, 221, 5);
            text(cx, h - 244,
                 editor.notice > 0 ? editor.label : "영상 저장 중    ·    촬영 화면을 닫아도 계속됩니다", 18, ice,
                 .5f, bold);
        }
    }
    void drawHelm() {
        const auto &a = scenery.pilot;
        float cx = .5f * w;
        bool docked = a.stage == a.Moored || a.stage == a.Complete;
        bool landing = a.stage == a.Returning || a.stage == a.Settling;
        bool racing = a.stage == a.Roaming;
        d->AddRectFilledMultiColor(pt(0, 0), pt(w, 210), color(ink, 229), color(ink, 229), 0, 0);
        d->AddRectFilledMultiColor(pt(0, h - 211), pt(w, h), 0, 0, color(ink, 238), color(ink, 238));
        text(47, 32, "S T A R W I N D     /     P I L O T", 19, gold, 0, serif);
        text(47, 64, "별바람 조종석", 32, pale, 0, bold);
        for (int k = 0; k < aerie::checkpoints; k++) {
            float x = 56 + k * 33;
            if (k < 5)
                line(x, 124, x + 33, 124, brass, 1.6f, 205);
            diamond(x, 124, 9, ink);
            diamond(x, 124, 7, k < a.passed ? ice : k == a.passed ? gold : 0x788394);
            if (k >= a.passed)
                diamond(x, 124, 4, ink);
        }
        text(249, 110, format("{} / 6", a.passed), 19, white, 0, bold);
        text(w - 48, 31, a.assisted ? "보조 비행" : "수동 비행", 17, ice, 1, bold);
        text(w - 48, 54, format("{:02}  :  {:05.2f}", int(a.run) / 60, fmodf(a.run, 60.f)), 34, white, 1, serif);
        float best = a.records.best[a.assisted ? 1 : 0];
        text(w - 48, 102,
             a.records.locked           ? "기록 저장 불가"
             : (a.done() && a.improved) ? "최고 기록 갱신"
             : best > 0                 ? format("최고 기록     {:.2f}초", best)
                                        : "첫 기록 도전",
             17, gold, 1, bold);
        // Bearing scale and the next gate's relative direction.
        float bearing = a.ship.yaw * 180 / pi;
        for (int j = -54; j <= 54; j++) {
            float x = (j * 5 - bearing) * 3.35f;
            if (abs(x) > 254)
                continue;
            int alpha = int(245 * sat((264 - abs(x)) / 46));
            line(cx + x, 49, cx + x, j % 3 ? 55 : 62, pale, j % 3 ? 1 : 2, alpha);
            if (j % 9 == 0)
                text(cx + x, 22,
                     array<const char *, 8>{"N", "NE", "E", "SE", "S", "SW", "W", "NW"}[(j / 9 + 8) % 8], 18,
                     white, .5f, serif, alpha);
        }
        line(cx - 255, 48, cx + 255, 48, brass, 1, 178);
        float dx = clamp(a.error() * 180 / pi * 3.35f, -252.f, 252.f);
        diamond(cx, 48, 7, ink);
        diamond(cx, 48, 4, white);
        if (!landing && a.stage != a.Complete) {
            diamond(cx + dx, 49, 11, ink);
            diamond(cx + dx, 49, 8, gold);
            float delta = a.goal().y - a.ship.p.y;
            string adjust = !racing            ? "자동 상승"
                            : abs(delta) < 3.f ? "고도 적정"
                                               : format("{} {:.0f}m", delta > 0 ? "E 상승" : "Q 하강", abs(delta));
            rect(cx - 192, 77, 384, 43, ink, 201, 7);
            text(cx, 86, format("{}    ·    {:.0f}m    ·    {}", aerie::ports[a.passed], a.distance(), adjust), 18,
                 pale, .5f, bold);
        }
        if (scenery.director.notice > 0 || scenery.director.worker) {
            rect(cx - 320, 139, 640, 45, ink, 215, 7);
            text(cx, 149,
                 scenery.director.notice > 0 ? scenery.director.label : "영상 저장 중    ·    Saved/Films", 18,
                 ice, .5f, bold);
        } else if (a.frozen || (racing && (a.bound || a.time - a.lastHit < 1.12f))) {
            string msg = a.frozen   ? "일시 정지    ·    P  계속"
                         : a.bound  ? "항로 경계    ·    방향 전환"
                         : a.done() ? "여섯 고리 통과    ·    R  귀항"
                                    : format("빛고리 통과     {} / 6", a.passed);
            rect(cx - 202, 140, 404, 45, ink, 215, 7);
            text(cx, 148, msg, 21, ice, .5f, bold);
        }
        // North-up chart. The arrow denotes the bow, not the camera.
        float x = 134, y = h - 140;
        circle(x, y, 102, ink, 222);
        circle(x, y, 98, brass, 230, 1.45f);
        circle(x, y, 88, 0x536575, 171, 1);
        for (int j = 0; j < 48; j++) {
            float k = tau * j / 48;
            float r = j % 3 ? 91 : 87;
            line(x + sin(k) * r, y - cos(k) * r, x + sin(k) * 95, y - cos(k) * 95, brass, j % 3 ? 1 : 2, 178);
        }
        auto mapPoint = [&](V p) { return ImVec2(x + (p.x - 15) * .784f, y - (p.z - 34) * .784f); };
        for (int j = -31; j < 110; j += 4) {
            auto b = mapPoint({river(float(j)), 0, float(j)}), c = mapPoint({river(j + 4.f), 0, j + 4.f});
            line(b.x, b.y, c.x, c.y, 0x5795ab, 4.8f, 146);
        }
        auto home = mapPoint(aerie::dock), prev = home;
        for (int j = 0; j <= 6; j++) {
            auto b = j == 6 ? home : mapPoint(a.gates[j]);
            line(prev.x, prev.y, b.x, b.y, j < a.passed ? ice : gold, 1.34f, 146);
            diamond(b.x, b.y, j == a.passed ? 7 : 4, j == a.passed ? gold : j < a.passed ? ice : 0xabb1bd);
            if (j == a.passed)
                circle(b.x, b.y, 11 + sin(a.time * 5), gold, 198, 1.2f);
            prev = b;
        }
        text(x, y - 89, "N", 14, gold, .5f, serif);
        auto here = mapPoint(a.ship.p);
        auto at = [&](float angle, float r) {
            return pt(here.x + sin(a.ship.yaw + angle) * r, here.y - cos(a.ship.yaw + angle) * r);
        };
        circle(here.x, here.y, 10, ink, 210);
        d->AddTriangleFilled(at(0, 11), at(2.46f, 8), at(-2.46f, 8), color(white));
        rect(w - 280, h - 198, 237, 146, ink, 205, 8);
        text(w - 257, h - 181, "속도", 17, pale, 0, bold);
        text(w - 66, h - 186, format("{:04.1f} m/s", a.velocity), 22, white, 1, bold);
        bar(w - 256, h - 149, 188, 5, sat(a.velocity / 19.75f), ice, 0x277488);
        text(w - 257, h - 131, "고도", 17, pale, 0, bold);
        text(w - 66, h - 137, format("{:04.1f} m", a.ship.p.y), 22, white, 1, bold);
        bar(w - 256, h - 101, 188, 5, sat(a.ship.p.y / 90), gold, brass);
        text(w - 257, h - 87, array<const char *, 3>{"추적 시점", "갑판 시점", "측면 시점"}[a.view], 16, pale);
        text(w - 65, h - 87,
             a.steering ? "조종 보조"
             : a.bound  ? "경계"
                        : scenery.weather.label(),
             16, ice, 1, bold);
        if (docked) {
            bool finish = a.stage == a.Complete;
            string headline = !finish      ? "별바람 비행항"
                              : !a.done()  ? "비행항 복귀"
                              : a.improved ? "최고 기록 갱신"
                                           : "항로 완주";
            rect(cx - 320, h - 224, 640, 119, ink, 219, 9);
            text(cx, h - 211, headline, 24, gold, .5f, bold);
            text(cx, h - 172,
                 finish && a.done() ? format("빛고리 6개 통과    ·    {:.2f}초    ·    {}", a.run,
                                             a.assisted ? "보조 비행" : "수동 비행")
                                    : "빛고리 6개를 순서대로 통과하세요",
                 18, pale, .5f, bold);
            text(cx, h - 140, "Space   이륙      W   전진      G 누르기   방향과 고도 보조", 17, ice, .5f, bold);
        } else {
            string title = landing               ? "자동 귀항 중"
                           : a.stage == a.Rising ? "이륙 중"
                           : a.done()
                               ? "항로 완주    ·    R  귀항"
                               : "W  전진     S  감속     A / D  선회     E / Q  상승과 하강     Shift  가속";
            rect(cx - 355, h - 126, 710, 72, ink, 162, 8);
            text(cx, h - 121, title, 19, pale, .5f, bold);
            text(cx, h - 87, "G 누르기   조종 보조      V   시점      P   정지      R   귀항", 17, ice, .5f, bold);
        }
        text(cx, h - 42,
             "F5  계절     F7  날씨     F10  시간대     F8  안내     F11  최근 60초 저장     F12  사진     F4  "
             "나가기",
             16, pale, .5f, bold);
    }
    void drawCanopy() {
        auto &s = scenery.skiff;
        auto &a = s.trail;
        auto &editor = scenery.director;
        float cx = w * .5f;
        float t = s.time;
        bool floor = a.landed(t);
        d->AddRectFilledMultiColor(pt(0, 0), pt(w, 186), color(ink, 235), color(ink, 235), 0, 0);
        d->AddRectFilledMultiColor(pt(0, h - 152), pt(w, h), 0, 0, color(ink, 227), color(ink, 227));
        text(45, 32, "S K Y   G A R D E N", 17, gold, 0, serif);
        text(43, 55, "꽃비의 하늘정원", 32, pale, 0, bold);
        text(w - 46, 33, format("바람 깃털    {} / 3", a.count()), 20, pale, 1, bold);
        for (int k = 0; k < 3; k++) {
            float x = w - 133 + k * 39.f;
            circle(x, 81, 11, ink, 196);
            diamond(x, 81, 7, a.found[k] >= 0 ? 0x6ffff5 : 0x787584);
        }
        string action;
        int gate = a.upcoming(t);
        if (s.frozen)
            action = "일시 정지     ·     P   계속";
        else if (a.launch < 0)
            action = "F    바람길로 뛰어들기";
        else if (!floor) {
            if (gate < 3) {
                float dx = canopy::lanes[gate] - a.lane;
                action = abs(dx) < 1.63f ? "이 위치를 유지하세요"
                         : dx < 0        ? "A    왼쪽으로"
                                         : "D    오른쪽으로";
                rect(cx - 134, 78, 268, 12, ink, 192, 6);
                rect(cx + canopy::lanes[gate] * 26 - 42, 79, 84, 10, 0x44ead7, 203, 4);
                diamond(cx + a.lane * 26, 84, 9, gold);
            } else
                action = a.count() == 3 ? "하늘정원에 착륙합니다" : "놓친 깃털은 정원에서 모으세요";
        } else if (a.done())
            action = a.age(t) < 5 ? "꽃망울이 열립니다" : "M    별빛 항로에 별 새기기";
        else if (a.ready())
            action = "F    천년목 깨우기";
        else {
            V delta = a.destination() - a.foot;
            float angle = remainderf(heading(delta) - a.yaw, tau);
            string side = abs(angle) < .27f    ? "앞쪽"
                          : abs(angle) > 2.68f ? "뒤쪽"
                          : angle < 0          ? "왼쪽"
                                               : "오른쪽";
            action = format("{}    ·    {}   {:.0f} m", a.count() < 3 ? "깃털 모으기" : "황금 문양으로", side,
                            delta.length());
        }
        if (s.guide && !s.frozen && !floor && gate < 3)
            action = format("바람길    ·    {}번째 고리", gate + 1);
        text(cx, 38, action, 22, a.ready() ? gold : white, .5f, bold);
        if (editor.worker || editor.notice > 0) {
            rect(cx - 300, h - 165, 600, 46, ink, 225, 8);
            text(cx, h - 155, editor.notice > 0 ? editor.label : "영상 저장 중", 19, ice, .5f, bold);
        }
        rect(cx - 392, h - 102, 784, 82, ink, 193, 9);
        string controls = !floor ? (a.launch < 0 ? "A / D   좌우 비행     F   이륙"
                                                 : "A / D   좌우 비행     청록색 고리 통과")
                                 : "WASD   이동     Shift   달리기     우클릭 / 방향키   시선";
        string guide = (s.autoVisit || s.guide) ? "자동 탐험 중" : "Enter   자동 탐험";
        text(cx, h - 91, controls + "       " + guide, 18, white, .5f, bold);
        text(cx, h - 51,
             "P   정지     R   다시 비행     F8   안내     F11   영상     F12   사진     I   궁전     F4   "
             "나가기",
             17, gold, .5f, bold);
    }
    void drawPalace() {
        auto &s = scenery.skiff;
        auto &a = s.walk;
        auto &editor = scenery.director;
        float cx = w * .5f;
        d->AddRectFilledMultiColor(pt(0, 0), pt(w, 164), color(ink, 224), color(ink, 224), 0, 0);
        d->AddRectFilledMultiColor(pt(0, h - 143), pt(w, h), 0, 0, color(ink, 236), color(ink, 236));
        text(47, 32, "S O L A R I U M", 18, gold, 0, serif);
        text(45, 56, "여명의 궁전", 34, pale, 0, bold);
        text(w - 45, 35, s.frozen ? "일시 정지" : s.guide ? "자동 탐험" : "자유 탐험", 18, ice, 1, bold);
        text(w - 45, 67, format("채광 장치     {} / 2", a.count()), 18, pale, 1, bold);
        int k = a.target();
        string action = array<string, 5>{"궁전 문 열기", "초승달 장치 켜기", "태양 장치 켜기", "채광창 열기",
                                         "해가 깨어나는 시간"}[k];
        if (s.frozen)
            action = "P    계속";
        else if (a.unfold(s.time) >= 1)
            action = "F    꽃비의 하늘정원으로";
        else if (a.opened >= 0 && s.time - a.opened < 2.38f)
            action = "회랑으로 가는 문이 열립니다";
        else if (k < 4) {
            if (a.ready())
                action = "F     " + action;
            else {
                V target = k == 0 ? V{} : k == 3 ? palace::dais : palace::lenses[k - 1];
                if (k > 0 && a.pos.z < 1.27f) {
                    target = {0, 0, 2};
                    action = "회랑 안으로";
                }
                V delta = target - a.pos;
                float angle = remainderf(heading(delta) - a.yaw, tau);
                string side = abs(angle) < .26f    ? "앞쪽"
                              : abs(angle) > 2.66f ? "뒤쪽"
                              : angle > 0          ? "오른쪽"
                                                   : "왼쪽";
                action = format("{}    ·    {}   {:.0f} m", action, side, flat(delta).length());
            }
        }
        text(cx, 44, action, 21, a.ready() ? gold : pale, .5f, bold);
        if (editor.worker || editor.notice > 0) {
            rect(cx - 300, h - 165, 600, 46, ink, 225, 8);
            text(cx, h - 155, editor.notice > 0 ? editor.label : "영상 저장 중", 19, ice, .5f, bold);
        }
        rect(cx - 402, h - 102, 804, 82, ink, 193, 9);
        text(cx, h - 91,
             "WASD   이동     Shift   달리기     우클릭 드래그 / 방향키   시선     F   작동     G 누르기   "
             "자동 탐험",
             18, white, .5f, bold);
        text(cx, h - 51,
             "P   정지     R   다시 시작     F8   안내     F11   최근 60초 저장     F12   사진     L   열도  "
             "   F4   나가기",
             17, gold, .5f, bold);
    }
    void drawDawn() {
        auto &a = scenery.skiff;
        auto &editor = scenery.director;
        float cx = w * .5f, elapsed = dawn::finale(a);
        d->AddRectFilledMultiColor(pt(0, 0), pt(w, 174), color(ink, 216), color(ink, 216), 0, 0);
        d->AddRectFilledMultiColor(pt(0, h - 138), pt(w, h), 0, 0, color(ink, 226), color(ink, 226));
        text(47, 34, "D A W N    I S L E S", 18, gold, 0, serif);
        text(45, 61, "새벽의 열도", 34, pale, 0, bold);
        int k = a.sea.next(a.pos());
        string hint;
        if (a.frozen)
            hint = "일시 정지     ·     P   계속";
        else if (k < 0)
            hint = elapsed < dawn::revealStart ? "세 등대에 불이 켜졌습니다"
                   : elapsed < 9               ? "떠오르는 여명의 궁전"
                   : dawn::vista(a)            ? "여명의 궁전"
                                               : "자유 항해";
        else {
            V delta = dawn::towers[k] - a.pos();
            float theta = remainderf(heading(delta) - a.yaw, tau);
            string arrow = abs(theta) < .19f ? "앞쪽" : theta < 0 ? "왼쪽" : "오른쪽";
            hint = delta.length() <= dawn::signal
                       ? format("Space    {} 등대 밝히기", orrery::names[k])
                       : format("{} 등대     ·     {}   {:.0f} m", orrery::names[k], arrow, delta.length());
        }
        text(cx, 44, hint, 23, white, .5f, bold);
        constexpr const char *gifts[] = {"점등 시 폭풍포 충전 +5", "다음 등대   ·   회피 강화",
                                         "다음 등대   ·   첫 피해 방어", "등대의 축복 완성"};
        rect(w - 380, 122, 338, 80, ink, 202, 8);
        text(w - 211, 132, "F1    폭풍의 심장 토벌", 19, gold, .5f, bold);
        text(w - 211, 165, gifts[a.sea.count()], 17, ice, .5f, bold);
        text(w - 44, 38, format("등대    {} / 3", a.caught), 22, gold, 1, bold);
        text(w - 44, 77,
             dawn::vista(a) ? "전경 감상"
             : a.guide      ? "자동 항해"
                            : format("{:.1f} m/s", abs(a.speed)),
             18, pale, 1, bold);
        if (!dawn::vista(a)) {
            float x = 132, y = h - 139;
            circle(x, y, 99, ink, 200);
            circle(x, y, 95, brass, 237, 1.7f);
            circle(x, y, 78, 0x98d6db, 103, 1);
            text(x, y - 94, "N", 14, gold, .5f, serif);
            for (int i = 0; i < 3; i++) {
                V offset = dawn::towers[i] * 1.59f;
                unsigned tint = dawn::colors[i];
                float xx = x + offset.x, yy = y - offset.z;
                circle(xx, yy, dawn::signal * 1.59f, tint, i == k ? 219 : 108, 1);
                if (a.sea.lit[i] >= 0)
                    diamond(xx, yy, 7, tint);
                else
                    circle(xx, yy, 6, tint, 255, 2);
            }
            V p = a.pos() * 1.59f;
            auto tip = [&](float angle, float r) {
                return pt(x + p.x + sin(a.yaw + angle) * r, y - p.z - cos(a.yaw + angle) * r);
            };
            d->AddTriangleFilled(tip(0, 10), tip(2.51f, 7), tip(-2.51f, 7), color(white));
            if (a.pos().length() > 47 && !a.guide)
                text(cx, 89, "항해 경계입니다. 방향을 돌리세요", 18, gold, .5f, bold);
        }
        if (editor.worker || editor.notice > 0) {
            rect(cx - 300, h - 168, 600, 46, ink, 225, 8);
            text(cx, h - 159, editor.notice > 0 ? editor.label : "영상 저장 중", 19, ice, .5f, bold);
        }
        rect(cx - 389, h - 101, 778, 82, ink, 182, 9);
        text(cx, h - 91,
             elapsed >= 9     ? "F   여명의 궁전 상륙      V   시점 전환      F12   사진"
             : dawn::vista(a) ? "V   배로 시점 전환      F12   사진"
                              : "W / S   전후진     A / D   방향     Shift   가속     Space   점등     G "
                                "누르기   자동 항해",
             18, white, .5f, bold);
        text(cx, h - 52,
             "V   시점     P   정지     R   다시 시작     F8   안내     F11   최근 60초 저장     J   천구의  "
             "   F4   나가기",
             17, gold, .5f, bold);
    }
    void drawOrrery() {
        auto &a = scenery.skiff;
        auto &c = a.chart;
        auto &editor = scenery.director;
        float cx = w * .5f;
        d->AddRectFilledMultiColor(pt(0, 0), pt(w, 182), color(ink, 215), color(ink, 215), 0, 0);
        d->AddRectFilledMultiColor(pt(0, h - 155), pt(w, h), 0, 0, color(ink, 237), color(ink, 237));
        rect(cx - 393, h - 102, 786, 83, ink, 185, 9);
        text(47, 36, "S T A R B L O O M", 19, gold, 0, serif);
        text(45, 64, "별꽃 천구의", 34, pale, 0, bold);
        text(w - 46, 41,
             a.frozen       ? "일시 정지"
             : c.complete() ? "별자리 완성"
             : a.guide      ? "자동 정렬"
                            : "수동 정렬",
             18, ice, 1, bold);
        if (!c.complete()) {
            int count = 0;
            for (int k = 0; k < 3; k++) {
                float y = h * .5f - 113 + k * 74;
                bool active = c.focus == k;
                unsigned tint = orrery::colors[k];
                rect(45, y, 256, 66, ink, active ? 225 : 178, 6);
                if (active) {
                    box(45, y, 256, 66, tint, 1.3f, 216);
                    rect(45, y + 8, 3, 50, tint, 244);
                }
                circle(78, y + 33, 16, tint, 215, 1.2f);
                text(78, y + 20, to_string(k + 1), 19, tint, .5f, serif);
                text(111, y + 18, orrery::names[k], 20, active ? white : pale, 0, bold);
                if (c.locked(k)) {
                    ++count;
                    text(278, y + 21, "고정", 17, ice, 1, bold);
                } else
                    text(278, y + 20, format("{}시", orrery::target[k]), 18, gold, 1, bold);
            }
            text(w - 46, 76, format("고정    {} / 3", count), 18, pale, 1, bold);
            string tip = c.miss > 0                 ? "문양을 별 위로 옮기세요"
                         : c.distance(c.focus) == 0 ? "Space    문양 고정"
                                                    : "문양을 같은 색의 별 위에 놓으세요";
            text(cx, 43, a.frozen ? "P   계속" : tip, 21, c.miss > 0 ? 0xffaf86 : pale, .5f, bold);
            text(cx, h - 90, "1 · 2 · 3   고리 선택      A / D   회전      Space   고정      G 누르기   자동 정렬",
                 19, white, .5f, bold);
        } else {
            text(cx, 47,
                 a.frozen    ? "P   계속"
                 : c.win < 3 ? "세 문양이 하나로 이어졌습니다"
                             : "별꽃이 피는 밤",
                 23, pale, .5f, bold);
            text(cx, h - 91, "L   새벽의 열도 출항      V   시점 전환      F12   사진", 18, white, .5f, bold);
        }
        if (editor.worker || editor.notice > 0) {
            rect(cx - 306, h - 182, 612, 44, ink, 207, 8);
            text(cx, h - 175, editor.notice > 0 ? editor.label : "영상 저장 중", 18, ice, .5f, bold);
        }
        text(cx, h - 51,
             "P   정지      R   초기화      F8   안내      F11   최근 60초 저장      B   배로 돌아가기      F4   "
             "나가기",
             17, gold, .5f, bold);
    }
    void drawGrotto() {
        auto &a = scenery.skiff;
        auto &editor = scenery.director;
        float cx = w * .5f;
        d->AddRectFilledMultiColor(pt(0, 0), pt(w, 178), color(ink, 222), color(ink, 222), 0, 0);
        d->AddRectFilledMultiColor(pt(0, h - 165), pt(w, h), 0, 0, color(ink, 231), color(ink, 231));
        text(47, 30, "T H E    O R R E R Y", 18, gold, 0, serif);
        text(46, 58, "별울림 동굴", 33, pale, 0, bold);
        text(w - 46, 32, a.guide ? "자동 항해" : "수동 항해", 18, ice, 1, bold);
        text(w - 46, 64, format("{:.1f}   km/h", 3.6f * abs(a.speed)), 26, pale, 1, serif);
        float age = a.time - a.hit;
        for (int j = 0; j < 3; j++) {
            float x = cx + (j - 1) * 57;
            if (j < 2)
                line(x + 13, 46, x + 44, 46, brass, 1.4f, 194);
            circle(x, 46, 15, brass, 177, 1.4f);
            diamond(x, 46, 10, j < a.caught ? ice : j == a.caught ? gold : brass);
            if (j >= a.caught)
                diamond(x, 46, 6, ink);
        }
        string hint;
        if (a.frozen)
            hint = "일시 정지    /    P   계속";
        else if (a.done())
            hint = "J    별꽃 천구의 작동";
        else if (a.caught > 0 && age < 1.75f)
            hint = "수문이 열립니다";
        else if (a.caught == 3)
            hint = "빛을 따라 천구의로";
        else {
            float distance = vault::gates[a.caught] - a.z;
            hint = distance <= 10.5f
                       ? (a.guide ? "수문에 접근 중" : "Space   물결로 수문 열기")
                       : format("{} 수문    ·    {:.1f} m", array{"초승달", "수정", "태양"}[a.caught], distance);
        }
        text(cx, 79, hint, 21, age < 1.75f ? ice : pale, .5f, bold);
        if (editor.worker || editor.notice > 0) {
            rect(cx - 302, h - 183, 604, 43, ink, 181, 9);
            text(cx, h - 175, editor.notice > 0 ? editor.label : "영상 저장 중", 18, ice, .5f, bold);
        }
        text(cx, h - 103,
             "W / S   전후진      A / D   좌우      Shift   가속      Space   수문 열기      G 누르기   자동 항해 "
             "     V   시점",
             19, pale, .5f, bold);
        text(cx, h - 58,
             "P   정지      R   다시 시작      F8   안내      F11   최근 60초 저장      F12   사진      0   달물 "
             "나루      F4   나가기",
             17, gold, .5f, bold);
    }
    void drawBoat() {
        const auto &a = scenery.skiff;
        auto &editor = scenery.director;
        float cx = .5f * w;
        d->AddRectFilledMultiColor(pt(0, 0), pt(w, 202), color(ink, 213), color(ink, 213), 0, 0);
        d->AddRectFilledMultiColor(pt(0, h - 173), pt(w, h), 0, 0, color(ink, 232), color(ink, 232));
        text(48, 30, "M O O N R I V E R", 18, gold, 0, serif);
        text(46, 57, "달물 나루", 34, pale, 0, bold);
        text(48, 106, format("연꽃등    {} / 6", a.caught), 18, ice, 0, bold);
        // Route diagram. Each flower's horizontal position matches its river kilometre.
        auto mapX = [&](float z) {
            return cx - 224 + 448 * sat((z - water::start) / (water::finish - water::start));
        };
        float x = mapX(a.z);
        line(cx - 224, 54, cx + 224, 54, pale, 1.4f, 131);
        line(cx - 224, 54, x, 54, ice, 2.3f, 240);
        for (int k = 0; k < water::flowers; k++) {
            float u = mapX(water::bloom(k).z);
            diamond(u, 54, 10, ink);
            diamond(u, 54, 8, k < a.caught ? ice : k == a.caught ? gold : 0x9599a4);
            if (k >= a.caught)
                diamond(u, 54, 5, ink);
        }
        line(x, 32, x, 43, gold, 2);
        diamond(x, 32, 5, gold);
        string hint = "연꽃등 수집 완료    ·    B   폭포 뒤 동굴로";
        if (!a.done()) {
            V b = water::bloom(a.caught);
            float delta = b.x - water::channel(b.z) - a.x;
            hint = format("{}    ·    {:.1f} m",
                          b.z < a.z - 1   ? "뒤로   S"
                          : delta < -.86f ? "왼쪽   A"
                          : delta > .86f  ? "오른쪽   D"
                                          : "앞으로   W",
                          dist(a.pos(), b));
        }
        if (a.guide && !a.done()) {
            hint = format("연꽃등   {}    ·    {:.1f} m", a.caught + 1, dist(a.pos(), water::bloom(a.caught)));
        }
        text(cx, 76, a.frozen ? "일시 정지    /    P   계속" : hint, 19, pale, .5f, bold);
        text(w - 48, 31, a.guide ? "자동 항해" : "수동 항해", 18, ice, 1, bold);
        text(w - 113, 54, format("{:.1f}", abs(a.speed) * 3.6f), 38, pale, 1, serif);
        text(w - 48, 71, "km/h", 18, gold, 1, serif);
        text(w - 48, 107,
             format("{}    /    {}", array{"선미", "뱃머리", "측면"}[a.view],
                    scenery.weather.kind == Weather::Auto && !scenery.weather.winter ? "맑음"
                                                                                     : scenery.weather.label()),
             17, pale, 1, bold);
        if (editor.worker || editor.notice > 0) {
            rect(cx - 304, h - 191, 608, 44, ink, 186, 9);
            text(cx, h - 182, editor.notice > 0 ? editor.label : "영상 저장 중", 18, ice, .5f, bold);
        }
        text(cx, h - 107,
             "W   전진      S   후진      A / D   좌우      Shift   가속      G 누르기   자동 항해      V   시점  "
             "    P   정지      R   다시 시작",
             19, pale, .5f, bold);
        text(cx, h - 61,
             "F5   계절      F7   날씨      F10   시간대      F8   안내      F11   최근 60초 저장      F12   사진 "
             "     F4   나가기",
             17, gold, .5f, bold);
    }
    // Align the local chart with the helm or the walker's gaze. All marks use gameplay coordinates.
    void atlasCompass(const water::Skiff &a, int alpha) {
        float x = 148, y = h - 182;
        int k = atlas::location(a);
        const auto &t = a.trail;
        bool flying = k == 5 && !t.landed(a.time);
        float yaw = k == 4 ? a.walk.yaw : k == 5 ? (flying ? 0.f : t.yaw) : k == 2 ? 0.f : a.yaw;
        V origin = k == 4   ? a.walk.pos
                   : k == 5 ? (flying ? V{t.lane, 0, t.phase(a.time) * 86} : t.foot)
                            : a.pos();
        float scale = array<float, 6>{4.9f, 3.95f, 1, 1.43f, 4.6f, flying ? 2.57f : 5.41f}[k];
        V right = dir(yaw + pi / 2), forward = dir(yaw);
        auto map = [&](V pos) {
            V delta = pos - origin;
            return V{dot(delta, right) * scale, 0, dot(delta, forward) * scale};
        };
        auto stroke = [&](V p, V q, unsigned c, float weight, int opacity) {
            line(x + p.x, y - p.z, x + q.x, y - q.z, c, weight, alpha * opacity / 255);
        };
        unsigned accent = atlas::hues[k];
        circle(x, y + 3, 99, ink, alpha / 3);
        circle(x, y, 96, ink, alpha * 9 / 10);
        circle(x, y, 93, gold, alpha * 4 / 5, 1.7f);
        circle(x, y, 90, brass, alpha / 2, 1);
        for (int j = 0; j < 60; j++) {
            V v = dir(tau * j / 60 - yaw);
            stroke(v * float(j % 5 ? 86 : 81), v * 89, j % 5 ? ice : gold, j % 5 ? 1 : 2, j % 5 ? 127 : 233);
        }
        circle(x, y, 78, accent, alpha / 3, 1);
        circle(x, y, 56, ice, alpha / 7, 1);
        circle(x, y, 31, ice, alpha / 8, 1);
        for (int i = 0; i < 8; i++) {
            V v = dir(i * pi / 4 - yaw);
            stroke(v * 8, v * 77, ice, 1, i % 2 ? 24 : 45);
        }
        if (a.chart.active) {
            // The moving needle and the fixed stop use the same twelve positions as the puzzle.
            int j = a.chart.focus;
            for (int i = 0; i < 12; i++) {
                V v = dir(orrery::tick * i);
                if (i % 3 == 0)
                    text(x + v.x * 64, y - v.z * 64 - 10, to_string(i ? i : 12), 16, pale, .5f, serif, alpha);
                else
                    diamond(x + v.x * 64, y - v.z * 64, 2.6f, ice, alpha * 3 / 4);
            }
            V aim = dir(orrery::tick * orrery::target[j]);
            V hand = dir(orrery::tick * a.chart.angle[j]);
            stroke(aim * 22, aim * 58, gold, 1.6f, 182);
            diamond(x + aim.x * 52, y - aim.z * 52, 8, gold, alpha);
            diamond(x + aim.x * 52, y - aim.z * 52, 4, ink, alpha);
            stroke({}, hand * 46, orrery::colors[j], 4, 248);
            circle(x + hand.x * 46, y - hand.z * 46, 5, orrery::colors[j], alpha);
            diamond(x, y, 8, gold, alpha);
            diamond(x, y, 4, ink, alpha);
        } else {
            V north = dir(-yaw) * 91;
            circle(x + north.x, y - north.z, 11, ink, alpha);
            text(x + north.x, y - north.z - 10, "N", 16, gold, .5f, serif, alpha);
            // Sample the river banks, palace walls or gliding path in local space.
            auto trace = [&](auto path, int n, unsigned hue, int strength, float weight) {
                V v = map(path(0.f));
                for (int i = 1; i <= n; i++) {
                    V p = map(path(float(i) / n));
                    if (p.length() < 76 && v.length() < 76)
                        stroke(v, p, hue, weight, strength);
                    v = p;
                }
            };
            V goal{};
            auto mark = [&](V place, bool selected, bool done) {
                V q = map(place);
                if (selected) {
                    goal = q;
                    return;
                }
                if (q.length() > 70)
                    return;
                circle(x + q.x, y - q.z, 5, ink, alpha);
                diamond(x + q.x, y - q.z, 5, done ? gold : ice, done ? alpha * 2 / 3 : alpha);
                if (!done)
                    diamond(x + q.x, y - q.z, 2, ink, alpha);
            };
            if (k < 2) {
                for (float side : {-1.f, 1.f})
                    trace(
                        [&](float u) {
                            float z = clamp(origin.z + 40 * (u - .5f), k ? vault::entry : water::start,
                                            k ? vault::endZ : water::finish);
                            return V{k ? vault::center(z) + side * (vault::limit(z) + 1.35f)
                                       : water::channel(z) + side * (water::margin(z) + 1.27f),
                                     0, z};
                        },
                        80, accent, 176, 2);
                if (!k) {
                    for (int i = 0; i < 6; i++)
                        mark(water::bloom(i), i == a.caught, i < a.caught);
                } else {
                    for (int i = 0; i < 4; i++) {
                        float z = i == 3 ? 115.f : vault::gates[i];
                        mark({vault::center(z), 0, z}, i == a.caught, i < a.caught);
                    }
                }
            } else if (k == 3) {
                trace([](float u) { return dir(tau * u) * dawn::radius; }, 144, ice, 123, 1.5f);
                int next = a.sea.next(origin);
                for (int i = 0; i < 3; i++) {
                    auto p = dawn::towers[i];
                    trace([&](float u) { return p + dir(tau * u) * dawn::shoal; }, 40, dawn::colors[i], 163,
                          2);
                    mark(p, i == next, a.sea.lit[i] >= 0);
                }
            } else if (k == 4) {
                for (float side : {-1.f, 1.f})
                    trace(
                        [&](float u) {
                            float z = lerp(palace::startZ, 25.5f, u);
                            return V{side * (z < 0 ? 3.f : 5.2f), 0, z};
                        },
                        94, accent, 180, 2);
                auto &walk = a.walk;
                int j = walk.target();
                mark({}, !j, walk.opened >= 0);
                for (int i = 0; i < 2; i++)
                    mark(palace::lenses[i], i + 1 == j, walk.light(i) >= 0);
                mark(palace::dais, j == 3, false);
                if (j > 0 && origin.z < 1.27f)
                    goal = map({0, 0, 2});
            } else if (flying) {
                int gate = t.upcoming(a.time);
                // Spread the steering lanes across the dial independently of the forward distance.
                for (int i = 0; i < 3; i++)
                    mark({t.lane + (canopy::lanes[i] - t.lane) * 2, 0, 86 * canopy::gates[i]}, i == gate,
                         t.found[i] >= 0);
                if (gate == 3)
                    goal = map(canopy::landing);
                for (float side : {-1.f, 1.f})
                    trace([&](float u) { return V{side * 9.6f - t.lane, 0, 86 * u}; }, 86, ice, 103, 1.5f);
            } else {
                trace(
                    [](float u) {
                        auto p = V{0, 0, 95} + dir(u * tau) * 10.53f;
                        p.z = min(101.f, p.z);
                        return p;
                    },
                    84, accent, 176, 2);
                int next = t.goal();
                for (int i = 0; i < 3; i++)
                    mark(canopy::flowers[i], i == next, t.found[i] >= 0);
                mark(canopy::altar, next == 3, false);
            }
            float len = goal.length(), pulse = .5f + .5f * sin(4.6f * a.time);
            V target = len > .01f ? goal.unit() * clamp(len, 19.f, 65.f) : V{0, 0, 19};
            for (float i = 14; i < target.length() - 10; i += 6) {
                V q = target.unit() * i;
                circle(x + q.x, y - q.z, 1.35f, white, alpha * 4 / 5);
            }
            float tx = x + target.x, ty = y - target.z;
            circle(tx, ty, 10 + 3 * pulse, gold, int(alpha * (.85f - .63f * pulse)), 1.6f);
            diamond(tx, ty, 8, gold, alpha);
            diamond(tx, ty, 4, ink, alpha);
            diamond(tx, ty, 2, pale, alpha);
            d->AddTriangleFilled(pt(x, y - 12), pt(x - 8, y + 9), pt(x, y + 5), color(white, alpha));
            d->AddTriangleFilled(pt(x, y - 12), pt(x, y + 5), pt(x + 8, y + 9), color(0x5cdeff, alpha));
        }
        rect(x - 112, y + 106, 224, 33, ink, alpha * 4 / 5, 5);
        text(x, y + 112, atlas::progressLabel(a), 16, pale, .5f, bold, alpha);
    }
    int atlasButton(float x, float y) const {
        if (y < h - 94 || y > h - 40)
            return 0;
        float f = x - w * .5f;
        return f >= -252 && f <= -10 ? 1 : f >= 10 && f <= 252 ? 2 : 0;
    }
    void drawReel() {
        auto &list = scenery.reel;
        auto &s = scenery.studio;
        float cx = w * .5f;
        int hit = list.hit(mx, my, w, h);
        int n = int(list.shots.size());
        unsigned accent = atlas::hues[s.chapter];
        d->AddRectFilledMultiColor(pt(0, 0), pt(w, 181), color(ink, 243), color(ink, 243), 0, 0);
        d->AddRectFilledMultiColor(pt(0, h - 423), pt(w, h - 263), 0, 0, color(ink, 237), color(ink, 237));
        gradient(0, h - 263, w, 263, ink, 0x081322, 237);
        auto button = [&](int id, float x, float y, float width, float height, string label,
                          bool main = false, bool enabled = true) {
            unsigned bg = main ? (hit == id ? 0xffedb1 : gold) : (hit == id ? 0x294664 : 0x132634);
            rect(x, y, width, height, enabled ? bg : ink, enabled ? 247 : 156, 5);
            if (!main && enabled)
                box(x, y, width, height, hit == id ? gold : 0x719294, 1, hit == id ? 240 : 114);
            text(x + width * .5f, y + height * .5f - 12, label, height > 50 ? 19 : 17,
                 enabled ? (main ? ink : pale) : 0x748490, .5f, bold);
        };
        button(33, 44, 34, 143, 56, "Tab   사진관");
        text(215, 29, "S T A R F A L L    /    R E E L", 15, gold, 0, serif);
        text(213, 53, "별빛 편집실", 31, pale, 0, bold);
        if (list.demo)
            button(34, 445, 34, 143, 56, "N   새로 시작");
        auto &fmt = list.preview();
        button(35, w - 576, 34, 150, 56, format("F10   {}", fmt.label));
        button(31, w - 410, 34, 162, 56, "Space   전체 재생", false, n > 0);
        button(30, w - 230, 34, 186, 56, "F11   MP4 저장", true, n > 0);
        if (n > 0) {
            auto &take = list.shots[list.selected];
            text(cx, 32,
                 format("장면   {:02}  /  {:02}      ·      {}초      ·      {}", list.selected + 1, n,
                        take.seconds, s.live ? "탐험의 순간" : "여행 영상"),
                 17, accent, .5f, bold);
            text(cx, 58, atlas::names[s.chapter], 29, pale, .5f, bold);
            float left = cx - 610, ry = h - 302;
            auto at = [&](int f) { return left + 1220.f * f / list.length(); };
            line(left, ry, cx + 610, ry, ink, 12);
            for (int j = 0; j < n; j++) {
                const auto &shot = list.shots[j];
                float a = at(list.start(j)), b = at(list.start(j + 1));
                bool active = j == list.selected;
                unsigned tone = atlas::hues[shot.source.chapter];
                line(a + 2, ry, b - 2, ry, tone, active ? 7 : 5, active ? 255 : 146);
                if (j && shot.dissolve)
                    diamond(a, ry, 4, pale);
                float cw = list.cardWidth(), px = list.cardX(cx, j), x = px - cw / 2, y = h - 272;
                rect(x, y, cw, 123, 0x020610, 255, 3);
                float tw = min(cw - 4, 160.f), th = tw * 9 / 16;
                float ix = px - tw * .5f, iy = y + 47 - th * .5f;
                if (list.images[j]) {
                    auto b = atlas::Studio::framing(320, 180, fmt.cropFor(shot.source.crop));
                    float u0 = b.x / 320.f, u1 = (b.x + b.w) / 320.f, v0 = b.y / 180.f,
                          v1 = (b.y + b.h) / 180.f;
                    d->AddImage(ImTextureRef(list.images[j]), pt(ix + tw * u0, iy + th * v0),
                                pt(ix + tw * u1, iy + th * v1), {u0, v0}, {u1, v1});
                }
                rect(x + 2, y + 2, 32, 25, active ? gold : ink, 240, 2);
                text(x + 18, y + 3, format("{:02}", j + 1), 18, active ? ink : pale, .5f, serif);
                rect(x + 1, y + 92, cw - 2, 30, active ? 0x2b4052 : 0x13222e);
                text(x + 10, y + 95, atlas::names[shot.source.chapter], 16, pale, 0, bold);
                text(x + cw - 9, y + 95, format("{}초", shot.seconds), 16, active ? gold : tone, 1, bold);
                box(x, y, cw, 123,
                    active          ? gold
                    : hit == 40 + j ? white
                                    : tone,
                    active ? 2 : 1, active || hit == 40 + j ? 255 : 118);
            }
            float cursor = at(list.head);
            line(cursor, ry - 13, cursor, ry + 13, gold, 2);
            diamond(cursor, ry, hit == 32 || list.drag ? 10 : 8, gold);
            diamond(cursor, ry, 3, ink);
            text(left - 20, ry - 13, format("{:02}.{:02}", list.head / 30, (list.head % 30) * 100 / 30), 20,
                 gold, 1, serif);
            text(cx + 630, ry - 13, format("{} s", list.length() / 30), 20, pale, 0, serif);
            text(cx, h - 354,
                 format("{} × {}      ·      {}      ·      {}      ·      {}      ·      {}", fmt.width,
                        fmt.height, s.crop == 0 ? "16 : 9" : s.ratios[s.crop], s.grades[s.grade],
                        take.modes[take.motion],
                        list.selected == 0 ? "시작 암전"
                        : take.dissolve    ? "암전 전환"
                                           : "바로 전환"),
                 18, pale, .5f, bold);
        } else {
            text(cx, h - 338, "사진관에서 마음에 드는 구도를 고른 뒤 K로 담으세요", 25, pale, .5f, bold);
            text(cx, h - 294, "2–8초씩 최대 여덟 장면을 연결할 수 있습니다", 18, ice, .5f);
            button(12, cx - 239, h - 251, 230, 71, "K   현재 구도 추가", true);
            button(11, cx + 9, h - 251, 230, 71, "F6   예시 불러오기");
        }
        array<string, 10> labels{"–   1초 줄이기", "+   1초 늘리기", "앞으로 이동", "뒤로 이동",
                                 "V   줌 변경",    "T   전환 변경",  "Del   삭제",  "Enter   구도",
                                 "P   여기부터",   "Ctrl Z   복원"};
        for (int j = 0; j < 10; j++) {
            bool enabled = j == 9 ? list.undoReady : j == 7 || n > 0;
            if ((j == 2 || j == 5) && list.selected == 0)
                enabled = false;
            if (j == 3 && list.selected == n - 1)
                enabled = false;
            if (n && ((j == 0 && list.shots[list.selected].seconds <= 2) ||
                      (j == 1 && list.shots[list.selected].seconds >= 8)))
                enabled = false;
            button(j + 1, cx + (j - 4.5f) * 141 - 66, h - 124, 132, 48, labels[j], false, enabled);
        }
        text(cx, h - 47,
             list.demo ? "예시 영상     ·     편집하면 자동 저장됩니다      /      1–8   선택      Shift + "
                         "방향키   순서 변경      Enter   구도 수정"
                       : "1–8   선택      Shift + 방향키   순서 변경      Enter   구도 수정 후 U로 교체      "
                         "Tab   사진관      /      변경 시 자동 저장",
             17, 0xbdd5de, .5f);
    }
    void drawFormats() {
        auto &list = scenery.reel;
        auto &fmt = list.preview();
        float x = w - 450;
        rect(x + 5, 111, 410, 454, 0x000811, 115, 9);
        gradient(x, 105, 406, 453, 0x142c40, 0x071424, 250);
        box(x, 105, 406, 453, brass, 1, 185);
        text(x + 21, 121, "영상 출력 규격", 23, pale, 0, bold);
        text(x + 385, 126, "30 FPS   /   H.264", 16, gold, 1, serif);
        for (int j = 0; j < int(atlas::formats.size()); ++j) {
            auto &f = atlas::formats[j];
            float y = 166 + 53.f * j;
            bool focus = j == list.cursor;
            bool selected = j == list.output;
            unsigned accent = focus ? gold : selected ? ice : pale;
            if (focus)
                rect(x + 14, y, 378, 49, 0x37536b, 225, 4);
            else if (selected)
                rect(x + 14, y, 378, 49, 0x183946, 195, 4);
            text(x + 35, y + 12, to_string(j + 1), 19, accent, .5f, serif);
            float k = 31.f / max(f.width, f.height), a = k * f.width, b = k * f.height;
            box(x + 78 - a / 2, y + 24 - b / 2, a, b, accent, 1.6f);
            text(x + 112, y + 11, f.label, 19, accent, 0, bold);
            text(x + 351, y + 13, format("{} × {}", f.width, f.height), 18, accent, 1, serif);
            if (selected)
                diamond(x + 374, y + 24, 5, ice);
        }
        text(x + 22, 492, fmt.crop < 0 ? "장면별 비율 유지" : "화면을 가득 채움", 17, ice, 0, bold);
        text(x + 384, 492, format("약 {} MB", int(ceil((fmt.rate + .192f) * list.length() / 240))), 17, pale,
             1, bold);
        text(x + 203, 524, "1–6   선택       Enter   적용       Esc   취소", 16, pale, .5f);
    }
    void drawReelNotice() {
        auto &list = scenery.reel;
        auto &dir = scenery.director;
        bool warning = list.blocked || list.failed;
        string label = list.blocked     ? "편집 파일이 변경되었거나 손상되어 자동 저장을 중지했습니다"
                       : list.failed    ? "편집 파일 저장 실패   ·   저장 폴더 확인"
                       : dir.notice > 0 ? dir.label
                       : dir.worker     ? format("영상 저장 중    {}%    ·    Saved/Films", dir.progress)
                       : list.timer > 0 ? list.message
                                        : "";
        if (label.empty())
            return;
        rect(w / 2 - 303, 132, 606, 46, ink, 205, 6);
        text(w / 2, 142, label, 18, warning ? 0xffaa83 : ice, .5f, bold);
        if (dir.worker && dir.notice <= 0 && !warning) {
            line(w / 2 - 288, 175, w / 2 + 288, 175, 0x36506d, 2);
            line(w / 2 - 288, 175, w / 2 - 288 + 5.76f * dir.progress, 175, ice, 2);
        }
    }
    void drawStudio() {
        auto &s = scenery.studio;
        if (s.shutter)
            return;
        auto display = ImGui::GetIO().DisplaySize;
        auto b = scenery.reel.opened
                     ? atlas::ReelViewport(unsigned(display.x), unsigned(display.y)).bounds(s.crop)
                     : s.bounds(unsigned(display.x), unsigned(display.y));
        float x = b.x / u, y = b.y / u, r = (b.x + b.w) / u, bottom = (b.y + b.h) / u;
        float cx = w * .5f, cy = h * .5f;
        if (s.crop || scenery.reel.opened) {
            rect(0, 0, x, h, 0x020610);
            rect(r, 0, w - r, h, 0x020610);
            rect(x, 0, r - x, y, 0x020610);
            rect(x, bottom, r - x, h - bottom, 0x020610);
        }
        if (s.hidden && s.notice <= 0)
            return;
        if (s.notice > 0) {
            int a = int(255 * sat(s.notice * 3));
            rect(cx - 203, 123, 406, 46, ink, a * 4 / 5, 6);
            text(cx, 134, s.success ? "Saved / Photos 에 사진을 저장했습니다" : "사진을 저장하지 못했습니다",
                 18, s.success ? ice : 0xffae84, .5f, bold, a);
            if (s.hidden)
                return;
        }
        if (s.grid) {
            for (float q : {1.f / 3, 2.f / 3}) {
                float a = lerp(x, r, q), b0 = lerp(y, bottom, q);
                line(a, y, a, bottom, white, 1, 102);
                line(x, b0, r, b0, white, 1, 102);
            }
        }
        if (s.depth > 0) {
            float a = clamp(w * s.fx, x + 19, r - 19), b0 = clamp(h * s.fy, y + 19, bottom - 19);
            float extent = 13 + 8 * sq(1 - s.pulse);
            for (float i : {-1.f, 1.f})
                for (float j : {-1.f, 1.f}) {
                    float px = a + i * extent, py = b0 + j * extent;
                    line(px, py, px - i * 9, py, ice, 2, 210);
                    line(px, py, px, py - j * 9, ice, 2, 210);
                }
            circle(a, b0, 2, ice);
        }
        d->AddRectFilledMultiColor(pt(0, 0), pt(w, 168), color(ink, 212), color(ink, 212), 0, 0);
        d->AddRectFilledMultiColor(pt(0, h - 230), pt(w, h), 0, 0, color(ink, 244), color(ink, 244));
        int hit = s.action(mx, my, w, h);
        text(47, 31, "S T A R F A L L     /     S T U D I O", 16, gold, 0, serif);
        text(45, 56, atlas::names[s.chapter], 32, pale, 0, bold);
        text(48, 100, s.live ? "탐험 중인 순간" : "별빛 사진관", 17, ice, 0, bold);
        for (int k = 0; k < 6; ++k) {
            float px = cx + (k - 2.5f) * 61;
            bool selected = k == s.chapter && !s.live;
            circle(px, 63, 24, selected ? gold : ink, selected ? 252 : 184);
            circle(px, 63, 24, hit == k ? white : gold, selected || hit == k ? 238 : 122, 1.3f);
            text(px, 50, format("0{}", k + 1), 20, selected ? ink : white, .5f, serif);
            if (selected)
                diamond(px, 96, 4, gold);
        }
        auto &list = scenery.reel;
        for (auto [x0, width0, id, label] : array<tuple<float, float, int, string>, 3>{
                 {{308.f, 102.f, 16, "K   추가"},
                  {420.f, 149.f, 17, format("Tab   편집실   {}", list.shots.size())},
                  {w - 350, 126.f, 18, format("U   {}번 교체", list.selected + 1)}}}) {
            if (id == 18 && list.shots.empty())
                continue;
            rect(x0, 35, width0, 56, hit == id ? 0x365068 : ink, 208, 6);
            text(x0 + width0 / 2, 50, label, 18, id == 17 ? gold : pale, .5f, bold);
        }
        rect(w - 212, 35, 168, 56, hit == 12 ? 0xffefbe : gold, 255, 7);
        circle(w - 182, 63, 12, ink, 255, 2);
        circle(w - 182, 63, 7, ink);
        text(w - 116, 49, "F12   촬영", 21, ink, .5f, bold);
        text(w - 46, 103, format("{} × {}    PNG", b.w, b.h), 17, pale, 1, bold);
        if (!s.live) {
            float ry = h - 146, left = cx - s.rail / 2;
            text(left - 32, ry - 12, s.playing ? "Space   멈춤" : "Space   재생", 18, hit == 13 ? gold : pale,
                 1, bold);
            line(left, ry, left + s.rail, ry, ink, 8, 140);
            line(left, ry, left + s.rail, ry, pale, 2, 148);
            for (int i = 0; i <= 30; ++i) {
                float px = left + i * s.rail / 30;
                line(px, ry - (i % 5 ? 2 : 6), px, ry + (i % 5 ? 2 : 6), pale, 1, 143);
            }
            float current = left + s.rail * float(s.frame) / s.lengths[s.chapter];
            line(left, ry, current, ry, gold, 3);
            diamond(current, ry, hit == 11 || s.scrub ? 11 : 8, gold);
            diamond(current, ry, 3, ink);
            text(cx + s.rail / 2 + 32, ry - 13,
                 format("{:02}.{:02}  /  {} s", s.frame / 30, (s.frame % 30) * 100 / 30,
                        s.lengths[s.chapter] / 30),
                 19, pale, 0, serif);
        }
        text(46, h - 105, format("{:.2f} ×", s.zoom), 24, pale, 0, serif);
        text(46, h - 72, format("EV   {:+.2f}", s.ev), 18, gold, 0, serif);
        array<string, 5> choices{format("C   비율   {}", s.ratios[s.crop]),
                                 format("V   색감   {}", s.grades[s.grade]),
                                 format("X   흐림   {}", s.depths[s.depth]),
                                 s.grid ? "G   격자   켬" : "G   격자   끔", "R   초기화"};
        for (int j = 0; j < 5; ++j) {
            float px = cx + (j - 2) * 175;
            bool active = j == 0   ? s.crop > 0
                          : j == 1 ? s.grade > 0
                          : j == 2 ? s.depth > 0
                          : j == 3 ? s.grid
                                   : false;
            rect(px - 83, h - 113, 166, 51, hit == j + 6 ? 0x365068 : ink, 215, 6);
            text(px, h - 100, choices[j], 17, active ? gold : pale, .5f, bold);
            if (active)
                line(px - 52, h - 62, px + 52, h - 62, gold, 1.7f);
        }
        text(w - 48, h - 97, scenery.route.browsing ? "Home   기본 장면" : "Home   현재 순간", 18,
             hit == 15 ? gold : pale, 1, bold);
        text(cx, h - 40,
             "1–6   장소      우클릭 드래그   시선      휠   확대      클릭   초점      Q / E   노출      F8 "
             "  안내      Esc   돌아가기",
             17, ice, .5f, bold);
    }
    void drawAtlas() {
        auto &r = scenery.route;
        auto &a = scenery.skiff;
        float cx = w * .5f;
        int alpha = int(255 * sat(1 - 2.07f * r.cover()));
        if (!alpha)
            return;
        if (r.browsing) {
            float scale = .5f * h / atlas::extent(w, h);
            d->AddRectFilledMultiColor(pt(0, 0), pt(w, 142), color(ink, alpha / 2), color(ink, alpha / 2), 0,
                                       0);
            if (!r.reel)
                d->AddRectFilledMultiColor(pt(0, h - 144), pt(w, h), 0, 0, color(ink, alpha * 9 / 10),
                                           color(ink, alpha * 9 / 10));
            text(52, 38, "S T A R F A L L     /     A T L A S", 17, gold, 0, serif, alpha);
            text(49, 64, r.finished() ? "여섯 별의 귀환" : "별빛 항로", 42, pale, 0, bold, alpha);
            if (!r.reel) {
                rect(cx - 142, 43, 284, 51, ink, alpha * 4 / 5, 6);
                box(cx - 142, 43, 284, 51, brass, 1, alpha);
                text(cx, 55, "F1    폭풍의 심장    ·    해상 토벌", 19, gold, .5f, bold, alpha);
            }
            text(w - 54, 42, format("항로의 별     {}  /  6", r.journal.progress()), 21, pale, 1, bold,
                 alpha);
            for (int i = 0; i < 6; i++) {
                float x = w - 61 - (5 - i) * 29.f;
                diamond(x, 91, 7, r.journal.has(i) ? gold : 0x3f6385, alpha);
                if (!r.journal.has(i))
                    diamond(x, 91, 4, ink, alpha);
            }
            if (r.journal.blocked || r.journal.writeFailed)
                text(w - 54, 117,
                     r.journal.blocked ? "기록을 읽지 못해 원본을 보존합니다" : "항로 기록 저장 실패", 18,
                     0xffab88, 1, bold, alpha);
            bool ending = r.finished() && r.finale < 10.47f;
            if (ending) {
                float k = smooth((r.finale - 4) / 1.22f) * smooth((10.49f - r.finale) / 1.38f);
                rect(cx - 255, h - 109, 510, 60, ink, int(k * alpha * .86f), 7);
                text(cx, h - 96, "여섯 별이 하나의 길을 밝혔습니다", 27, pale, .5f, bold, int(k * alpha));
            } else {
                for (int k = 0; k < 6; k++) {
                    auto p = atlas::anchor(k, w, h);
                    float y = p.y + 2.23f * scale;
                    bool focused = r.focus == k;
                    unsigned labelColor = focused ? gold : 0xcee6ff;
                    float width = k == 5 ? 203.f : 166.f;
                    rect(p.x - width / 2, y, width, 39, ink, alpha * 4 / 5, 6);
                    if (focused)
                        line(p.x - width / 2 + 2, y + 39, p.x + width / 2 - 2, y + 39, gold, 1.46f, alpha);
                    text(p.x, y + 7, format("0{}   {}", k + 1, atlas::names[k]), 19, labelColor, .5f, bold,
                         alpha);
                    if (r.journal.has(k))
                        diamond(p.x - width / 2, y + 19, 6, gold, alpha);
                    if (r.saved(k)) {
                        float end = p.x + width / 2 - 2;
                        rect(end - 8, y - 1, 16, 24, 0x61eadf, alpha, 1);
                        d->AddTriangleFilled(pt(end - 8, y + 23), pt(end + 8, y + 23), pt(end, y + 16),
                                             color(ink, alpha));
                        diamond(end, y + 8, 4, ink, alpha);
                    }
                }
            }
            if (!r.reel) {
                if (!ending) {
                    const auto *point = r.saved(r.focus);
                    const auto &slot = r.bookmarks.slots[r.focus];
                    if (slot.failed || slot.blocked)
                        text(cx, h - 149, slot.blocked ? "위치 기록 보호 중" : "위치 저장 실패", 20, 0xffab88,
                             .5f, bold, alpha);
                    else if (point) {
                        int secs = int(point->time);
                        rect(cx - 122, h - 175, 244, 66, ink, alpha * 4 / 5, 7);
                        text(cx, h - 168, format("저장됨     {:02}분 {:02}초", secs / 60, secs % 60), 16,
                             0x94fff1, .5f, bold, alpha);
                        text(cx, h - 144, atlas::progressLabel(*point), 20, pale, .5f, bold, alpha);
                    } else
                        text(cx, h - 149, atlas::subtitles[r.focus], 21, pale, .5f, bold, alpha);
                    int hovered = atlasButton(mx, my);
                    for (int k = 1; k <= 2; k++) {
                        float x = cx + (k == 1 ? -252 : 10);
                        rect(x, h - 94, 242, 54,
                             k == 2 ? (hovered == k ? 0xffedb9 : 0xffd783)
                                    : (hovered == k ? 0x285379 : 0x122f51),
                             alpha, 6);
                        text(x + 121, h - 80,
                             k == 2                   ? "Enter    연속 탐험"
                             : r.hasReturn() || point ? "F    이어서 조작"
                                                      : "F    직접 조작",
                             20, k == 2 ? ink : pale, .5f, bold, alpha);
                    }
                    text(52, h - 92, "1–6   장소 선택     A / D   이동", 17, ice, 0, bold, alpha);
                    text(52, h - 61, "Shift + Enter   처음부터 감상", 17, pale, 0, bold, alpha);
                    text(w - 51, h - 75,
                         r.journal.stamps == atlas::full ? "R   결말 다시 보기     F9   사진관     Esc   나가기"
                                                         : "F8   안내     F9   사진관     Esc   나가기",
                         17, ice, 1, bold, alpha);
                }
            }
        } else {
            int k = r.chapter;
            if (r.reel) {
                int fade = int(alpha * smooth((5.3f - r.play) / 1.4f));
                if (fade > 0) {
                    rect(46, h - 130, 4, 68, gold, fade);
                    text(66, h - 133, format("0{}    /    06", k + 1), 18, gold, 0, serif, fade);
                    text(64, h - 107, atlas::names[k], 32, pale, 0, bold, fade);
                }
                return;
            }
            d->AddRectFilledMultiColor(pt(0, 0), pt(w, 162), color(ink, alpha * 9 / 10),
                                       color(ink, alpha * 9 / 10), 0, 0);
            d->AddRectFilledMultiColor(pt(0, h - 146), pt(w, h), 0, 0, color(ink, alpha), color(ink, alpha));
            text(48, 30, format("A T L A S     /     0{}   —   06", k + 1), 17, gold, 0, serif, alpha);
            text(46, 55, atlas::names[k], 32, pale, 0, bold, alpha);
            auto &slot = r.bookmarks.slots[k];
            if (r.compass && !r.guided && !r.credited)
                atlasCompass(a, alpha);
            if (!r.guided && !r.credited)
                text(w - 48, h - 54, r.compass ? "Tab   나침반 끄기" : "Tab   나침반 켜기", 16, ice, 1, bold,
                     alpha);
            if (slot.blocked || slot.failed || r.journal.writeFailed || r.journal.blocked)
                text(w - 48, 102, slot.blocked || r.journal.blocked ? "기존 기록 보호 중" : "저장 실패", 17,
                     0xffab88, 1, bold, alpha);
            else if (!r.credited && !r.showcase && (r.restored > 0 || (a.frozen && slot.point)))
                text(w - 48, 102, a.frozen ? "위치 저장 완료" : "저장 위치에서 재개", 17, 0x94fff1, 1, bold,
                     a.frozen ? alpha : int(alpha * smooth(r.restored / .6f)));
            text(w - 48, 38,
                 a.frozen     ? "일시 정지"
                 : r.showcase ? "처음부터 감상"
                 : r.guided   ? "연속 탐험"
                 : a.guide    ? "자동 안내"
                              : "직접 조작",
                 19, ice, 1, bold, alpha);
            text(w - 48, 69, format("항로의 별    {} / 6", r.journal.progress()), 17, pale, 1, bold, alpha);
            string tip = atlas::subtitles[k], help;
            auto direction = [](V delta, float yaw) {
                float ang = remainderf(heading(delta) - yaw, tau);
                string side = abs(ang) < .22f    ? "정면"
                              : abs(ang) > 2.67f ? "뒤쪽"
                              : ang > 0          ? "오른쪽"
                                                 : "왼쪽";
                return format("{}   {:.0f} m", side, flat(delta).length());
            };
            if (r.credited) {
                tip = r.guided ? "항로의 별을 얻었습니다"
                      : k == 5 ? "F    별빛 항로로 돌아가기"
                               : "F    다음 장소로";
            } else if (k == 0 && a.caught < 6) {
                V d = water::bloom(a.caught) - a.pos();
                tip = format("연꽃등   {} / 6     ·     {}", a.caught, direction(d, a.yaw));
                help = "W / S   전후진      A / D   좌우      Shift   가속      V   시점";
            } else if (k == 1) {
                if (a.caught < 3) {
                    float gap = vault::gates[a.caught] - a.z;
                    tip = gap <= 10.5f ? "Space   수문 열기"
                                       : format("수문   {} / 3     ·     {:.0f} m", a.caught, gap);
                } else
                    tip = "동굴 끝의 별꽃 천구의로";
                help = "W / S   전후진      A / D   좌우      Shift   가속      V   시점";
            } else if (k == 2) {
                int j = a.chart.focus;
                tip = a.chart.distance(j) == 0
                          ? "Space   문양 고정"
                          : format("{}    ·    {}시 방향으로", orrery::names[j], orrery::target[j]);
                help = "1 · 2 · 3   고리 선택      A / D   회전      Space   고정";
            } else if (k == 3) {
                int j = a.sea.next(a.pos());
                if (j >= 0) {
                    V d = dawn::towers[j] - a.pos();
                    tip = d.length() <= dawn::signal
                              ? "Space   등대 밝히기"
                              : format("등대   {} / 3     ·     {}", a.caught, direction(d, a.yaw));
                }
                help = "W / S   전후진      A / D   방향      Shift   가속      V   시점";
            } else if (k == 4) {
                auto &p = a.walk;
                int j = p.target();
                V target = j == 0 ? V{} : j == 3 ? palace::dais : palace::lenses[clamp(j - 1, 0, 1)];
                if (j > 0 && p.pos.z < 1.27f)
                    target = {0, 0, 2};
                tip =
                    array<string, 5>{"궁전 문 열기", "초승달 켜기", "태양 켜기", "채광창 열기", "채광창"}[j];
                tip = p.ready() ? "F    " + tip : tip + "    ·    " + direction(target - p.pos, p.yaw);
                help = "WASD   이동      Shift   달리기      우클릭 드래그 / 방향키   시선";
            } else if (k == 5) {
                auto &p = a.trail;
                if (p.launch < 0)
                    tip = "F   바람길로 뛰어들기";
                else if (!p.landed(a.time)) {
                    int gate = p.upcoming(a.time);
                    if (gate < 3) {
                        float dx = canopy::lanes[gate] - p.lane;
                        tip = abs(dx) < 1.63f ? "현재 위치 유지" : dx < 0 ? "A   왼쪽으로" : "D   오른쪽으로";
                        rect(cx - 134, 78, 268, 12, ink, alpha * 3 / 4, 6);
                        rect(cx + canopy::lanes[gate] * 26 - 42, 79, 84, 10, 0x44ead7, alpha, 4);
                        diamond(cx + p.lane * 26, 84, 9, gold, alpha);
                    } else
                        tip = "하늘정원에 착륙합니다";
                } else
                    tip = p.ready() ? "F    천년목 깨우기"
                                    : format("{}    ·    {}", p.count() == 3 ? "황금 문양" : "바람 깃털",
                                             direction(p.destination() - p.foot, p.yaw));
                help = p.landed(a.time) ? "WASD   이동      우클릭 드래그 / 방향키   시선"
                                        : "A / D   좌우 비행      청록색 고리 통과";
            }
            if (a.frozen)
                tip = "P    계속";
            else if (r.guided && !r.credited)
                tip = atlas::subtitles[k];
            text(cx, 40, tip, 21, r.credited ? gold : white, .5f, bold, alpha);
            text(cx, h - 93, r.guided ? "Enter   직접 조작으로 전환" : help, 18, white, .5f, bold, alpha);
            text(cx, h - 54,
                 r.guided
                     ? "M   별빛 항로     P   정지     R   다시 시작     F8   안내     F9   사진관     F11   영상     F12   "
                       "사진"
                     : "Enter   연속 탐험     G 길게   자동 안내     M   별빛 항로     P   정지     R   다시 "
                       "시작     F8   안내     F9   사진관     F11   영상     F12   사진",
                 17, gold, .5f, bold, alpha);
        }
        auto &editor = scenery.director;
        if (editor.worker || editor.notice > 0) {
            rect(cx - 320, h - 202, 640, 42, ink, 215, 8);
            text(cx, h - 193, editor.notice > 0 ? editor.label : "영상 저장 중", 18, ice, .5f, bold);
        }
    }
#include "StormHud.inl"
#include "MoonbayHud.inl"
#include "ConvoyHud.inl"
#include "AnglingHud.inl"
#include "HarborHud.inl"
    void drawScenery() {
        auto &s = scenery;
        if (s.fishing.active) {
            drawAngling();
            return;
        }
        if (s.escort.active) {
            drawConvoy();
            return;
        }
        if (s.salvage.active) {
            drawBay();
            return;
        }
        if (s.port.active && !s.port.inRaid) {
            drawHarbor();
            return;
        }
        if (s.raid.active) {
            drawStorm();
            return;
        }
        if (s.studio.active) {
            auto &st = s.studio;
            int first = d->VtxBuffer.Size;
            if (st.overlay > 0)
                drawStudio();
            if (st.overlay < 1) {
                for (int j = first; j < d->VtxBuffer.Size; ++j) {
                    auto &c = d->VtxBuffer[j].col;
                    c = (c & ~IM_COL32_A_MASK) |
                        (ImU32((c >> IM_COL32_A_SHIFT) * st.overlay) << IM_COL32_A_SHIFT);
                }
            }
            if (st.flash > 0)
                rect(0, 0, w, h, pale, int(st.flash * 255));
            if (st.fade > 0)
                rect(0, 0, w, h, ink, int(st.fade * 255));
            if (s.reel.opened && !s.reel.playing) {
                drawReel();
                if (s.reel.choosing)
                    drawFormats();
            }
            if (!st.shutter && !s.reel.playing && !s.reel.choosing &&
                (s.reel.opened || (!st.hidden && st.notice <= 0)))
                drawReelNotice();
            return;
        }
        if (s.hidden || ImGui::IsKeyPressed(ImGuiKey_F12, false))
            return;
        if (s.route.active) {
            drawAtlas();
            return;
        }
        if (s.skiff.active) {
            if (s.skiff.trail.active)
                drawCanopy();
            else if (s.skiff.walk.active)
                drawPalace();
            else if (s.skiff.sea.active)
                drawDawn();
            else if (s.skiff.chart.active)
                drawOrrery();
            else if (s.skiff.cavern)
                drawGrotto();
            else
                drawBoat();
            return;
        }
        if (s.pilot.active) {
            drawHelm();
            return;
        }
        if (s.director.open) {
            drawDirector();
            return;
        }
        float cx = w * .5f;
        d->AddRectFilledMultiColor(pt(0, 0), pt(w, 177), color(ink, 184), color(ink, 184), 0, 0);
        d->AddRectFilledMultiColor(pt(0, h - 178), pt(w, h), 0, 0, color(ink, 218), color(ink, 218));
        text(57, 44, format("S T A R F A L L      /      0{}    —    0{}", s.index + 1, s.count()), 21, gold, 0,
             serif);
        text(57, 84, s.flight.active ? "자유 비행" : s.current().place, 34, pale, 0, bold);
        text(57, 137, "M    별빛 항로      ·      여섯 장소 연속 탐험", 19, ice, 0, bold);
        text(w - 57, 52,
             "8   비행선    9   조종    0   뱃놀이    B   동굴    J   천구의    L   열도    I   궁전    O   하늘정원    C   "
             "촬영   "
             "   F8   화면 표시 "
             "     F12   "
             "사진     "
             " Esc  "
             " 나가기",
             18, pale, 1, bold);
        text(w - 57, 86,
             format("F5   {}     /     {}     /     F7   날씨   ·   {}", s.weather.winter ? "겨울 종료" : "첫눈",
                    s.grove            ? "7   기본 코스로"
                    : s.weather.winter ? "7   달숨 정원"
                    : s.stormRoute     ? "7   달숨 정원     Tab   소나기 여정"
                                       : "7   달숨 정원     Tab   기본 여정",
                    s.weather.label()),
             18, gold, 1, bold);
        if (s.flight.active) {
            text(cx, h - 109,
                 "W A S D   이동      Q   하강      E   상승      Shift   빠르게      드래그   시점      휠   "
                 "확대와 축소",
                 18, pale, .5f, bold);
            text(cx, h - 68, "F10   시간대      R   처음 구도      Space   자동 이동 재개", 18, gold, .5f, bold);
            return;
        }
        for (int k = 0; k < s.count(); k++) {
            float x = cx - 42.5f * s.count() + 3 + 85 * k;
            rect(x, h - 100, 76, 3, 0xc5daeb, 118);
            if (k == s.index) {
                rect(x, h - 100, 76 * sat(s.phase / s.seconds), 3, gold);
                diamond(x + 76 * sat(s.phase / s.seconds), h - 98, 6, gold);
            }
        }
        text(cx, h - 68,
             format("1 ~ {}   장소      WASD   자유 비행      Space   {}      드래그   시점      휠   확대와 축소 "
                    "     F10   시간대",
                    s.count(), s.paused ? "자동 이동" : "시점 고정"),
             18, pale, .5f, bold);
    }
    void draw() {
        begin();
        if (view.fitting) {
            text(31, h - 40,
                 "H   전투 연습      Esc   돌아가기      드래그   회전      휠   확대      R   초기화", 15,
                 0xbcbfc7);
            return;
        }
        if (g.trek.active) {
            rangeHud();
            return;
        }
        if (scenery.active) {
            drawScenery();
            return;
        }
        if (view.dressing) {
            dresser();
            return;
        }
        if (mode == Mode::Create) {
            create();
            if (!replace && button(w * .5f - 153, 106, 306, 46, "F11    4인 파티 던전"))
                openSanctum();
            if (!replace && button(w - 351, 67, 284, 51, "O     두 대륙 탐험", false, true))
                openRange();
            if (!replace && button(68, 68, 212, 48, "F4     풍경 감상"))
                scenery.begin();
        } else if (!view.photo) {
            if (g.raid.lobby)
                sanctumLobby();
            else if (mode == Mode::Game) {
                if (!hidden || g.dialog)
                    hud();
            } else
                menu();
        }
    }
};
