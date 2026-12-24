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
        if (button(x + 1, y + 461, 346, 54, "F2     외모 꾸미기")) {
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
        text(b + 174, y + 540, "연습 결과는 저장되지 않습니다", 16, pale, .5f);
        if (button(cx - 190, h - 130, 380, 56, format("Enter     {}번 여정 이어하기", selected + 1), false, true))
            enter(true);
        else
            text(cx, h - 52, "1 ~ 3   여정 선택       드래그   회전", 17, pale, .5f);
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
            records(x, b, y);
            return;
        }
        if (hasSave && !replace && button(b + 1, y - 72, 346, 52, "F3     저장된 여정 보기")) {
            showRecord(true);
            return;
        }
        if (!replace && button(x + 1, y - 72, 346, 52, "F2     외모 꾸미기")) {
            editStyle();
            return;
        }
        panel(x, y, 348, 442);
        text(x + 174, y + 23, "여행자의 혈통", 24, gold, .5f, bold);
        ornament(x + 174, y + 66, 139);
        for (int i = 0; i < 5; i++)
            if (button(x + 24, y + 89 + i * 51, 300, 42, races[i], a.race == i))
                a.race = i;
        for (int i = 0; i < 2; i++)
            if (button(x + 24 + i * 155, y + 366, 145, 48, i ? "체형  B" : "체형  A", a.body == i))
                a.body = i;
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
        text(b + 27, y + 362, "망토", 18, pale, 0, bold);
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
        text(b + 174, shelf + 15, "봉인 수호자   ·   Lv. 8   ·   저장 안 함", 16, pale, .5f);
        if (button(b + 24, shelf + 53, 300, 51, "F6     보스 전투 연습")) {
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
                         e.type == 2 ? "봉인 수호자"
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
        } else if (!g.done() && !g.dialog) {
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
                 : f.fleeing ? "대피"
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
        map(w - 134, 137, 100, false);
        if (!g.room.inside() && !g.dialog && !g.trial.active && dist(a.p, aerie::dock) < 17) {
            rect(cx - 179, 156, 358, 43, ink, 218, 6);
            text(cx, 165, "8    별바람 비행선 탑승    ·    36초", 18, gold, .5f, bold);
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
        if (!g.dialog && (g.counter > 0 || g.dodgeCue > 0)) {
            rect(cx - 169, h - 216, 338, 48, 0x07283d, 230, 5);
            text(cx, h - 209,
                 g.dodgeCue > 0 ? "완벽 회피    ·    마력 +20"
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
        if (g.toastTime > 0 && g.enemies.back().wind <= 0)
            text(cx, 111, g.toast, 26, gold, .5f, bold, int(255 * sat(g.toastTime * 1.44f)));
        for (int i = 0; i < int(g.log.size()); i++)
            text(28, h - 107 - (g.log.size() - 1 - i) * 23, g.log[i], 15, i + 1 == g.log.size() ? pale : 0xd5d6c7);
        text(28, h - 56,
             g.trial.active ? "우클릭 드래그  시점     H  조작법"
                            : "우클릭 드래그  시점     H  조작법     F2  외모",
             16, white, 0, bold);
        text(w - 31, h - 56,
             g.trial.active ? "G  대형      P  사진      Esc  연습 메뉴" : "B  가방      M  지도      P  사진", 16,
             white, 1, bold);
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
                                : i == 3      ? "체력 86 회복 및 동료 전원 부활"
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
                text(cx, cy - 269, format("{}   ·   보스 전투 연습", jobs[a.job]), 28, gold, .5f, bold);
                auto row = [&](int n, string name, string detail) {
                    float y = cy - 181 + n * 32.f;
                    text(cx - 274, y, name, 17, gold);
                    text(cx - 62, y, detail, 17);
                };
                row(0, "W A S D   /   Shift", "이동   /   달리기");
                row(1, "우클릭 드래그   /   휠", "시점 회전   /   거리 조절");
                row(2, format("1     {}", skillNames[a.job][0]), "길게 눌러 3연타   ·   마지막 타격 +48%");
                row(3, format("2     {}", skillNames[a.job][1]),
                    array<const char *, 3>{"적에게 돌진한 뒤 주변 공격", "냉기 공격   ·   수호자는 감속에 면역",
                                           "표적 주변에 폭발 피해"}[a.job]);
                row(4, format("3     {}", skillNames[a.job][2]), "넓은 범위에 피해   ·   마력 33");
                row(5, format("4     {}", skillNames[a.job][3]), "체력 86 회복   ·   동료 전원 부활");
                row(6, "5     생명 물약", "체력 95 회복   ·   연습마다 3개 지급");
                row(7, "Q    완벽 회피", "공격 직전 0.22초 안에 회피하면 마력 +20");
                row(8, "완벽 회피 후 반격", "3초 안에 적중한 공격 한 번에 피해 +60%");
                row(9, "G    동료 지시", "균형   /   집중 공격   /   집결");
                row(10, "P   /   F8   /   F12", "사진 모드   /   화면 표시   /   촬영");
                row(11, "Esc   /   H", "연습 메뉴   /   조작 안내");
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
                text(cx, cy - 173,
                     format("{}     Lv. {}     {}     {} G", a.name, g.level(), jobs[a.job], a.coins), 21, pale,
                     .5f, bold);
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
            text(w - 54, 43, "F8   안내 숨기기       F11   MP4 저장       F4   내리기", 18, white, 1, bold);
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
    void drawScenery() {
        auto &s = scenery;
        if (s.hidden || ImGui::IsKeyPressed(ImGuiKey_F12, false))
            return;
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
        text(w - 57, 52,
             "8   별바람 비행선      C   풍경 촬영      F8   화면 표시      F12   사진      Esc   나가기", 18,
             pale, 1, bold);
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
            if (!replace && button(68, 68, 212, 48, "F4     풍경 감상"))
                scenery.begin();
        } else if (!view.photo) {
            if (mode == Mode::Game) {
                if (!hidden || g.dialog)
                    hud();
            } else
                menu();
        }
    }
};
