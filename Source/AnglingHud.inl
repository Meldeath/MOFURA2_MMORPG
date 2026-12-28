void drawAngling() {
    using namespace angling;
    using A = Session;
    auto &a = scenery.fishing;
    auto &book = a.book;
    auto &ledger = g.stormRecord;
    constexpr unsigned mint = 0x81ffe0, coral = 0xff9477, blue = 0x90caff;
    float cx = w * .5f;
    bool failed = ledger.blocked || ledger.failed;
    auto label = [&](int id) {
        return book.fish[id].count ? string(species[id])
               : id % 3 == 2       ? string("전설의 물고기")
                                   : string("미발견 어종");
    };
    auto chip = [&](float x, float y, float width, string title, bool active = false, bool locked = false) {
        bool over = !locked && hot(x, y, width, 48);
        rect(x, y, width, 48, active ? (over ? 0xffedb1 : gold) : over ? 0x295269 : 0x0d2235, 241, 6);
        if (!active)
            box(x, y, width, 48, locked ? 0x526673 : brass, 1.1f, 187);
        text(x + width * .5f, y + 10, title, 18, active ? ink : locked ? 0x92a8bb : pale, .5f, bold);
    };
    auto fade = [&](float y, float y2, int top, int bottom) {
        d->AddRectFilledMultiColor(pt(0, y), pt(w, y2), color(ink, top), color(ink, top), color(ink, bottom),
                                   color(ink, bottom));
    };
    fade(0, 194, 228, 0);
    fade(h - 260, h, 0, 238);
    if (a.paused) {
        rect(0, 0, w, h, ink, 134);
        panel(cx - 324, h * .5f - 144, 648, 288);
        text(cx, h * .5f - 103, "일시 정지", 34, pale, .5f, bold);
        text(cx, h * .5f - 33, "P 또는 Enter로 계속합니다.  X로 줄을 걷습니다.", 19, gold, .5f, bold);
        chip(cx - 239, h * .5f + 48, 223, "F1   돌아가기");
        chip(cx + 16, h * .5f + 48, 223, "Enter   계속", true);
        return;
    }
    if (a.journal) {
        float col = 405, mid = cx + w * .125f;
        rect(29, 31, col, h - 61, ink, 233, 10);
        text(58, 55, "별비늘 도감", 30, pale, 0, bold);
        text(404, 65, format("{} / 9", book.known()), 21, mint, 1, bold);
        line(59, 114, 404, 114, brass, 1.1f);
        for (int j = 0; j < 9; ++j) {
            int i = j % 3;
            float y = 175 + 184 * (j / 3) + 43 * i;
            if (i == 0)
                text(59, y - 37, places[j / 3], 18, gold, 0, bold);
            bool on = j == a.page;
            if (on || hot(49, y, 365, 42))
                rect(49, y, 365, 42, on ? 0x274964 : 0x193947, 236, 5);
            diamond(72, y + 21, 5, book.fish[j].count ? hues[j] : 0x566780);
            text(91, y + 7, label(j), 18, on ? pale : book.fish[j].count ? ice : 0x98a9be, 0, bold);
            text(393, y + 8,
                 book.fish[j].count ? format("{:.1f} cm", book.fish[j].best * .1f)
                 : book.unlocked(j) ? "—"
                                    : "잠김",
                 17, on ? mint : pale, 1, bold);
        }
        text(60, h - 177, "세 낚시터에서 한 종씩 잡으면", 17, pale, 0, bold);
        text(60, h - 143, book.allWaters() ? "호위전 시작 충전량 +2 적용 중" : "호위전 시작 충전량 +2", 18,
             book.allWaters() ? mint : gold, 0, bold);
        text(60, h - 99,
             book.master() ? "토벌전 시작 충전량 +2 적용 중" : "9종 완성 시 토벌전 시작 충전량 +2", 17,
             book.master() ? mint : gold, 0, bold);
        text(mid, 50,
             format("{}    /    {}", places[a.page / 3],
                    a.page % 3 == 2   ? "전설"
                    : a.page % 3 == 1 ? "희귀"
                                      : "일반"),
             20, gold, .5f, bold);
        text(mid, 93, label(a.page), 40, pale, .5f, bold);
        auto &f = book.fish[a.page];
        string desc = f.count ? format("최대  {:.1f} cm     ·     {}마리", f.best * .1f, f.count)
                      : book.unlocked(a.page) ? "이 어종의 무리를 선택해 낚아 보세요"
                                              : "이 낚시터에서 일반과 희귀 어종을 먼저 잡으세요";
        rect(mid - 294, 158, 588, 46, ink, 200, 6);
        text(mid, 167, desc, 19, mint, .5f, bold);
        float y = h - 208;
        rect(mid - 478, y - 26, 956, 103, ink, 231, 7);
        text(mid - 451, y + 4, format("조개   {}", book.shells), 20, gold, 0, bold);
        chip(mid - 303, y, 349,
             book.silk ? "비단줄   ·   장력 완화 적용 중" : "Q   비단줄   ·   장력 완화   /   8개", false,
             book.silk);
        chip(mid + 64, y, 389,
             book.spool ? "황동 릴   ·   감기 속도 +24% 적용 중"
                        : "E   황동 릴   ·   감기 속도 +24%   /   12개",
             false, book.spool);
        rect(mid - 349, h - 291, 698, 40, ink, 211, 5);
        text(mid, h - 284,
             failed     ? "기록 저장 불가   ·   이번 실행 중에만 적용됩니다"
             : a.notice ? "이미 보유했거나 조개가 부족합니다"
                        : "↑ ↓   어종 선택     ·     잡은 물고기의 최대 크기를 기록합니다",
             18, failed || a.notice ? coral : pale, .5f, bold);
        chip(mid - 284, h - 103, 248, "J   도감 닫기");
        chip(mid - 14, h - 103, 298, "Enter   이 무리로 이동", true);
        return;
    }
    if (a.phase == A::Landed) {
        text(cx, 52,
             a.first      ? "도감에 새 어종 등록"
             : a.personal ? "최대 크기 경신"
                          : "낚시 성공",
             22, mint, .5f, bold);
        text(cx, 94, species[a.id()], 46, pale, .5f, bold);
        rect(cx - 198, 169, 396, 54, ink, 212, 7);
        text(cx, 176, format("{:.1f} cm     ·     조개 +{}", a.mm * .1f, a.reward), 24, gold, .5f, bold);
        rect(cx - 441, h - 237, 882, 102, ink, 229, 7);
        string detail = format("던지기  {}%    ·    챔질  {:.2f}초    ·    도감  {} / 9    ·    조개  {}",
                               int(100 * a.accuracy), a.hookTicks / 120.f, book.known(), book.shells);
        text(cx, h - 224, detail, 20, pale, .5f, bold);
        string next = book.master() ? "도감 완성   ·   폭풍의 심장 시작 충전량 +2"
                      : a.first && a.rank() != 2 && book.seen(a.spot) == 2
                          ? "이 낚시터의 전설 어종이 나타났습니다"
                      : book.allWaters() ? "세 낚시터 탐험 완료   ·   호위전 시작 충전량 +2"
                                         : "세 낚시터에서 한 종씩 잡으면 호위전 시작 충전량 +2";
        text(cx, h - 181, failed ? "저장 불가   ·   이번 실행 중에만 적용됩니다" : next, 19,
             failed ? coral : mint, .5f, bold);
        chip(cx - 377, h - 104, 211, "F1   돌아가기");
        chip(cx - 143, h - 104, 286, "Enter   다시 낚기", true);
        chip(cx + 166, h - 104, 211, "J   도감");
        return;
    }
    text(43, 25, "S T A R F A L L    /    F I S H I N G", 15, gold, 0, serif);
    text(42, 56, format("별비늘 낚시     ·     {}", places[a.spot]), 26, pale, 0, bold);
    text(43, 101, format("도감  {} / 9    ·    조개  {}", book.known(), book.shells), 18, mint, 0, bold);
    text(w - 47, 36, "P   일시 정지      F1   돌아가기", 17, pale, 1, bold);
    if (failed)
        text(w - 47, 78, "기록 저장 불가", 17, coral, 1, bold);
    if (a.phase == A::Missed) {
        const char *reason[] = {"물고기 무리를 벗어났습니다", "너무 일찍 챘습니다",  "입질을 놓쳤습니다",
                                "줄이 끊어졌습니다",          "줄이 느슨해졌습니다", "물고기가 달아났습니다"};
        const char *tips[] = {"움직이는 눈금이 초록색 구간에 들어올 때 놓으세요",
                              "작은 물결은 기다리고 느낌표가 뜨면 F를 누르세요",
                              "느낌표가 사라지기 전에 F를 누르세요",
                              "장력이 붉은 구간에 닿기 전에 F를 놓으세요",
                              "눈금이 왼쪽 끝에 닿기 전에 다시 감으세요",
                              "물고기 방향으로 A나 D를 누르면 더 빨리 감깁니다"};
        panel(cx - 395, h * .5f - 123, 790, 252);
        text(cx, h * .5f - 88, reason[a.cause], 31, pale, .5f, bold);
        text(cx, h * .5f - 28, tips[a.cause], 19, mint, .5f, bold);
        chip(cx - 143, h * .5f + 43, 286, "Enter   다시 낚기", true);
        return;
    }
    if (a.phase == A::Aim) {
        for (int j = 0; j < 3; ++j)
            chip(cx - 308 + 211 * j, 36, 194, format("{}    {}", j + 1, places[j]), j == a.spot);
        chip(w - 234, 110, 190, "J   도감과 장비");
    }
    if (a.phase == A::Aim || a.phase == A::Charging) {
        for (int k = 0; k < 3; ++k) {
            auto q = view.scene.project(a.shoal(k), w, h);
            bool on = a.rank() == k;
            auto name = k == 0                          ? "일반"
                        : k == 1                        ? "희귀"
                        : book.unlocked(a.spot * 3 + 2) ? "전설"
                                                        : "전설  ·  잠김";
            float y = q.y - 81;
            rect(q.x - 80, y, 160, 36, ink, on ? 239 : 179, 6);
            if (on)
                box(q.x - 80, y, 160, 36, gold, 1.3f);
            text(q.x, y + 5, format("{}   {:.1f}m", name, a.depth(k)), 17, on ? gold : pale, .5f, bold);
            if (book.fish[a.spot * 3 + k].count) {
                diamond(q.x - 78, y + 18, 9, ink);
                diamond(q.x - 78, y + 18, 6, mint);
            }
        }
        bool ready = book.unlocked(a.id());
        string action = !ready                   ? "이곳의 일반과 희귀 어종을 먼저 잡으세요"
                        : a.phase == A::Charging ? "초록 구간에서 놓으세요"
                                                 : "F 또는 좌클릭을 누른 채 거리를 맞추세요";
        rect(cx - 429, h - 188, 858, 150, ink, 232, 9);
        text(cx, h - 172, action, 22, ready ? pale : coral, .5f, bold);
        if (a.phase == A::Aim && book.fish[a.id()].count) {
            rect(cx - 166, h - 238, 332, 43, ink, 207, 6);
            text(cx, h - 231,
                 format("{}    ·    최대 {:.1f} cm", species[a.id()], book.fish[a.id()].best * .1f), 19, gold,
                 .5f, bold);
        }
        float start = cx - 342, barW = 684, y = h - 116;
        float m = (a.depth(a.rank()) - 5) / 16, d = a.radius() / 16;
        rect(start, y, barW, 13, 0x45536a, 240, 5);
        rect(start + barW * (m - d), y, barW * 2 * d, 13, 0x38cfac, 245, 5);
        line(start + barW * m, y - 4, start + barW * m, y + 18, pale, 3);
        if (a.phase == A::Charging) {
            float x = start + barW * a.power();
            diamond(x, y + 6, 13, ink);
            diamond(x, y + 6, 10, gold);
        }
        text(cx, h - 86,
             a.phase == A::Charging
                 ? format("현재   {:.1f} m     /     목표   {:.1f} m", a.castDistance(), a.depth(a.rank()))
                 : "A D   무리 선택        1 ~ 3   낚시터 이동        J   도감과 장비",
             18, mint, .5f, bold);
        return;
    }
    if (a.phase != A::Fight) {
        bool bite = a.phase == A::Bite;
        auto q = view.scene.project(a.strikePoint(), w, h);
        if (bite) {
            circle(q.x, q.y - 95, 34, ink, 235);
            circle(q.x, q.y - 95, 34, gold, 244, 3);
            text(q.x, q.y - 127, "!", 44, gold, .5f, serif);
        }
        rect(cx - 326, h - 166, 652, 116, ink, 235, 8);
        text(cx, h - 147,
             bite                   ? "지금 F 또는 좌클릭으로 채세요!"
             : a.phase == A::Flight ? "찌를 던지는 중"
                                    : "느낌표가 뜰 때까지 기다리세요",
             25, bite ? gold : pale, .5f, bold);
        if (bite)
            bar(cx - 243, h - 86, 486, 9, 1.f - a.age / float(a.window()), gold, coral);
        else
            text(cx, h - 92, "X   줄 걷기", 17, mint, .5f, bold);
        return;
    }
    text(cx, 35,
         format("남은 거리   {:.1f} m    ·    {}초", max(0.f, (1 - a.progress) * (a.range - 2.64f)),
                32 - a.age / 120),
         23, pale, .5f, bold);
    bar(cx - 233, 83, 466, 9, sat(a.progress), mint, blue);
    rect(cx - 402, h - 205, 804, 173, ink, 238, 9);
    bool high = a.tension > .75f;
    string act = a.slack       ? "줄이 느슨합니다   ·   지금 감으세요"
                 : high        ? "장력이 높습니다   ·   잠시 놓으세요"
                 : a.surge()   ? "물고기가 뛰어오릅니다"
                 : a.warning() ? "곧 뛰어오릅니다"
                               : "F 또는 좌클릭으로 감으세요";
    text(cx, h - 188, act, 22, high || a.slack ? coral : pale, .5f, bold);
    float x = cx - 330, y = h - 128;
    rect(x, y, 660, 14, 0x5176ae, 246, 4);
    rect(x + 82, y, 414, 14, 0x49c5aa);
    rect(x + 496, y, 164, 14, 0xe0604f, 246, 4);
    diamond(x + 660 * a.tension, y + 7, 14, ink);
    diamond(x + 660 * a.tension, y + 7, 10, pale);
    text(x, h - 92, "풀림", 18, blue, 0, bold);
    bool following = a.steering == a.pull();
    text(cx, h - 93,
         following      ? "물고기 방향 일치   ·   감기 속도 증가"
         : a.pull() < 0 ? "A  또는 화면 왼쪽을 누르세요"
                        : "D  또는 화면 오른쪽을 누르세요",
         18, following ? mint : gold, .5f, bold);
    float side = cx + a.pull() * 368.f;
    for (int j = 0; j < 2; ++j) {
        float edge = side - j * 12.f * a.pull();
        line(edge - a.pull() * 10, h - 180, edge, h - 170, following ? mint : gold, 3);
        line(edge - a.pull() * 10, h - 160, edge, h - 170, following ? mint : gold, 3);
    }
    text(x + 660, h - 92, "끊어짐", 18, coral, 1, bold);
}
