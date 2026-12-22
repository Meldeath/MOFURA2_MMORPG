#pragma once
#include "Actors.h"
enum class Mode { Create, Game, Bag, Map, Help, Pause };
struct Interface {
    Adventure &g;
    View &view;
    Mode mode = Mode::Create;
    bool quit = false, hasSave = false, replace = false;
    Profile pending{};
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
        hasSave = !g.testing && g.load();
        pending = g.hero;
        g.hero = Profile{};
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
        if (resume)
            g.hero = pending;
        else if (name[0])
            g.hero.name = name;
        g.health = float(g.maxHP());
        g.resetParty();
        mode = Mode::Game;
        g.say(g.zone());
        g.sound.play("accept");
        g.save();
    }
    void create() {
        auto &a = g.hero;
        float cx = w / 2, y = h / 2 - 210, x = 67, b = w - 415;
        d->AddRectFilledMultiColor(pt(0, 0), pt(w, h * .26f), color(0x0c1424, 177), color(0x0c1424, 177), 0, 0);
        d->AddRectFilledMultiColor(pt(0, h * .76f), pt(w, h), 0, 0, color(0x060e20, 208), color(0x060e20, 208));
        text(cx, 32, "S T A R F A L L", 48, gold, .5f, serif);
        ornament(cx, 95, 131);
        text(cx, 108, "바 람 의   서 약", 21, pale, .5f, bold);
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
        if (button(cx - 171, h - 130, 342, 52, replace ? "기존 여정 덮어쓰기" : "새 여정 시작", false, true)) {
            if (!hasSave || replace)
                enter(false);
            else
                replace = true;
        }
        if (hasSave && button(cx - 171, h - 66, 342, 45, "이어하기    ·    " + pending.name))
            enter(true);
        if (!hasSave)
            text(cx, h - 56, "캐릭터를 드래그해 회전할 수 있습니다", 16, pale, .5f);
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
                unsigned c = floorY(wx, wz) < .4f     ? 0x468a9f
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
        if(!g.done()){
            g.guide();
            V prev=g.hero.p;
            for(V p:g.trail){
                int n=max(1,int(ceil(dist(prev,p)*s/3)));
                for(int j=0;j<n;j++){
                    auto a=loc(mix(prev,p,float(j)/n)),b=loc(mix(prev,p,float(j+1)/n));
                    if(sq(a.x-x)+sq(a.y-y)<sq(r-6)){
                        line(a.x,a.y,b.x,b.y,0x46351e,4.6f,196);
                        line(a.x,a.y,b.x,b.y,0xffec8b,2.3f,255);
                    }
                }
                prev=p;
            }
        }
        for(int i=0;i<g.alliesCount();++i)mark(g.party[i].p,0x77f6f6,3.3f,true);
        for (auto &e : g.enemies)
            if (g.visible(e) && e.hp > 0)
                mark(e.p, 0xb73222, 3.28f);
        if (!g.done()) {
            V obj = g.objective(), v = flat(obj - center);
            if (v.length() * s > r - 11)
                obj = center + v.unit() * ((r - 11) / s);
            mark(obj, 0xffdf45, 7, true);
        }
        circle(x, y, r, gold, 255, 1.86f);
        text(x, y - r - 15, "N", 19, gold, .5f, serif);
        auto p = loc(g.hero.p);
        V f = dir(g.yaw), a = dir(g.yaw + 2.53f), b = dir(g.yaw - 2.53f);
        for (float t : {13.f, 9.f})
            d->AddTriangleFilled(pt(p.x + f.x * t, p.y - f.z * t), pt(p.x + a.x * t, p.y - a.z * t),
                                 pt(p.x + b.x * t, p.y - b.z * t), color(t > 10 ? ink : white));
    }

    void hud() {
        auto &a = g.hero;
        auto &q = g.quest();
        float cx = w * .5f;
        auto project = [&](V p) { return view.scene.project(p, w, h); };
        for (auto &e : g.enemies)
            if (g.visible(e) && e.hp > 0 && dist(e.p, a.p) < 24) {
                auto pos = project(e.p + V{0, e.type == 2 ? 6.18f : 1.63f, 0});
                float width = e.type == 2 ? 230.f : 88.f;
                if(e.type!=2||g.target<0){
                text(pos.x, pos.y - 22,
                     e.type == 2 ? "봉인 수호자"
                     : e.type    ? "가시 짐승"
                                 : "멧돼지",
                     16, 0xffb6a2, .5f, bold);
                bar(pos.x - width / 2, pos.y, width, 6, e.hp / e.maxhp, 0xff7757, 0xb42a30);
                }
                if (e.wind > 0) {
                    rect(cx - 143, 102, 286, 43, 0x311221, 218, 4);
                    text(cx,109,e.comet?"낙성   ·   보라색 원 이탈":"대지 강타   ·   Q 회피",20,
                         e.comet?0xffb3e8:0xffbe84,.5f,bold);
                    bar(cx-141,140,282,4,1-e.wind/1.26f,gold,e.comet?0xe144bb:0xff4619);
                }
            }
        for (auto &n : g.numbers) {
            auto p = project(n.p);
            text(p.x, p.y - n.age * 82, n.text, 29, n.color, .5f, serif, int(255 * sat((.84f - n.age) * 3)));
        }
        for (int j = 0; j < g.alliesCount(); j++) {
            if(view.obscuresPlayer(g.party[j].p,2)||dist(g.party[j].p,view.scene.pos())<1.25f)continue;
            auto p = project(g.party[j].p + V{0, 2.27f, 0});
            text(p.x, p.y, allies[j], 15, ice, .5f, bold);
        }
        if (!g.done() && !g.dialog) {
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
        text(115, 40, a.name, 19, pale, 0, bold);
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
            text(205, y + 6, array<string, 3>{"기사", "술사", "추적자"}[i], 13, pale, 1);
            bar(86, y + 27, 120, 7, g.party[i].hp / 100, 0x8bcf69, 0x348958);
        }
        map(w - 134, 137, 100, false);
        rect(w - 232, 228, 196, 32, ink, 236, 5);
        box(w - 232, 228, 196, 32, brass);
        text(w - 134, 232, g.zone(), 17, gold, .5f, bold);
        float x = w - 309, y = 297;
        d->AddRectFilledMultiColor(pt(x-41,y-12),pt(w,y+133),color(ink,118),color(ink,183),color(ink,116),color(ink,39));
        text(x, y, format("여정   {0:02} / 16", min(a.quest + 1, 16)), 17, gold, 0, bold);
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
        if (g.target >= 0) {
            auto &e = g.enemies[g.target];
            panel(cx - 172, 29, 344, 58);
            text(cx, 35, e.type == 2 ? (e.enraged()?"봉인 수호자  ·  격노":"봉인 수호자") : e.type ? "가시 짐승" : "멧돼지", 19, 0xffc88b, .5f, bold);
            text(cx+148,37,format("{}%",int(ceil(100*e.hp/e.maxhp))),16,pale,1,bold);
            bar(cx - 151, 64, 302, 10, e.hp / e.maxhp, 0xff6e51, 0xa61c26);
        }
        if (g.toastTime > 0&&g.enemies.back().wind<=0)
            text(cx, 111, g.toast, 26, gold, .5f, bold, int(255 * sat(g.toastTime * 1.44f)));
        for (int i = 0; i < int(g.log.size()); i++)
            text(28, h - 107 - (g.log.size() - 1 - i) * 23, g.log[i], 15, i + 1 == g.log.size() ? pale : 0xd5d6c7);
        text(28, h - 56, "우클릭 드래그  시점     H  조작법", 16, white, 0, bold);
        text(w - 31, h - 56, "B  가방      M  지도      P  사진", 16, white, 1, bold);
        float left = cx - 236;
        panel(left - 16, h - 105, 504, 78);
        for (int i = 0; i < 7; i++) {
            float xx = left + 31 + i * 68.f, yy = h - 66;
            icon(i, xx, yy, 28);
            constexpr const char *keys[] = {"1", "2", "3", "4", "5", "Q", "R"};
            rect(xx - 27, yy - 27, 17, 18, ink, 231);
            text(xx - 18, yy - 28, keys[i], 15, pale, .5f, bold);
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
                rect(xx - 78, yy - 85, 156, 36, ink, 224, 4);
                text(xx, yy - 81, label, 17, gold, .5f, bold);
            }
        }
        bar(cx - 251, h - 18, 502, 5, (a.xp % 140) / 140.f, 0xf5ce63, 0xb36c24);
        if (g.usable() && !g.dialog) {
            rect(cx - 148, h - 174, 296, 45, ink, 215, 4);
            box(cx - 148, h - 174, 296, 45);
            text(cx, h - 165, "F     " + q.who + "    " + (q.kind == Talk ? "대화" : "조사"), 19, pale, .5f, bold);
        }
        if (g.dialog) {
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
        if (mode == Mode::Map) {
            panel(cx - 507, cy - 367, 1014, 734);
            map(cx - 161, cy + 12, 304, true);
            text(cx + 303, cy - 297, "왕국 지도", 31, gold, .5f, bold);
            ornament(cx + 303, cy - 238, 137);
            text(cx + 303, cy - 204, "활성화된 거점으로 이동", 17, pale, .5f);
            for (int i = 0; i < 4; i++) {
                int stage = array<int, 4>{0, 5, 8, 15}[i];
                string title = array<string, 4>{"해오름 마을", "풍차 언덕", "동쪽 초소", "아스텔 왕성"}[i];
                if (button(cx + 160, cy - 147 + i * 63, 290, 51,
                           title + (a.quest < stage ? "    ·    잠김" : "")) &&
                    a.quest >= stage) {
                    g.travel(array<V, 4>{land(0, 0), land(-25, 18), land(45, 32), land(-4, 79)}[i]);
                    mode = Mode::Game;
                }
            }
            line(cx+168,cy+132,cx+187,cy+132,gold,3);
            text(cx+198,cy+120,"목표까지 가는 길",17,gold);
            diamond(cx+177,cy+162,7,0xffdf45);
            text(cx+198,cy+150,"현재 목표",17);
            diamond(cx+177,cy+192,6,ice);
            text(cx+198,cy+180,"파티원",17);
            circle(cx+177,cy+222,5,0xee6655);
            text(cx+198,cy+210,"적",17);
        } else {
            panel(cx - 317, cy - 300, 634, 600);
            ornament(cx, cy - 206, 254);
            if (mode == Mode::Help) {
                text(cx, cy - 269, "조작 안내", 28, gold, .5f, bold);
                const char *controls[][2] = {{"W A S D   /   Shift", "이동   /   달리기"},
                                             {"우클릭 드래그   /   휠", "시점 회전   /   거리 조절"},
                                             {"F   /   Tab", "상호작용   /   대상 전환"},
                                             {"좌클릭 또는 1   /   2 · 3 · 4", "기본 공격   /   전투 기술과 회복"},
                                             {"Q   /   5", "회피   /   생명 물약"},
                                             {"Space   /   공중에서 Space", "점프   /   활공 전환"},
                                             {"R   /   T", "탑승 및 하차   /   탈것 교체"},
                                             {"B   /   M", "가방과 강화   /   지도와 거점 이동"},
                                             {"P   /   F10   /   F12", "사진 모드   /   시간 전환   /   촬영"},
                                             {"Esc   /   H", "일시 정지   /   조작 안내"}};
                for (int i = 0; i < 10; i++) {
                    text(cx - 275, cy - 174 + i * 37, controls[i][0], 17, gold);
                    text(cx + 3, cy - 174 + i * 37, controls[i][1], 17);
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
                    g.sound.update(a.p);
                }
                if (button(cx - 186, cy + 37, 372, 51, "마을로 귀환")) {
                    g.travel(land(0, 0));
                    mode = Mode::Game;
                }
                if (button(cx - 186, cy + 105, 372, 51, "저장 후 종료"))
                    quit = true;
                text(cx, cy + 221, "S T A R F A L L", 21, brass, .5f, serif);
                return;
            }
        }
        if (button(cx + (mode == Mode::Map ? 191 : -113), cy + (mode == Mode::Map ? 262 : 219), 226, 49,
                   "닫기    Esc"))
            mode = Mode::Game;
    }
    void draw() {
        begin();
        if (mode == Mode::Create)
            create();
        else if (!view.photo) {
            if (mode == Mode::Game)
                hud();
            else
                menu();
        }
    }
};
