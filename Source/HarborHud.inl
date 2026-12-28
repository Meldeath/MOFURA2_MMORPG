void drawHarbor() {
    using H = harbor::Voyage;
    using namespace harbor;
    auto &a = scenery.port;
    constexpr unsigned mint = 0x84ffe0, coral = 0xff8267, honey = 0xffda88, blue = 0x123451;
    bool course = a.mode == H::Course, result = a.mode == H::Result;
    float cx = w * .5f, top = h * .5f - 363;
    int dock = a.port();
    auto best = [&](int i) { return a.log.best[i] ? H::timeText(a.log.best[i]) : string("--:--.--"); };
    auto button = [&](float x, float y, float width, string name, unsigned c, bool active = true) {
        rect(x, y, width, 52, active && hot(x, y, width, 52) ? 0x215265 : 0x0b2034, 244, 6);
        box(x, y, width, 52, c, 1, active ? 190 : 67);
        text(x + width * .5f, y + 12, name, 20, c, .5f, bold, active ? 255 : 166);
    };
    auto ocean = [&](float x, float y, float r, bool big) {
        float scale = r / H::radius;
        auto px = [&](V p) { return x + p.x * scale; };
        auto py = [&](V p) { return y - p.z * scale; };
        circle(x, y, r + 5, ink, 219);
        circle(x, y, r, 0x14384d, 208);
        for (int k = 1; k <= 3; ++k)
            circle(x, y, r * k / 3, k == 3 ? honey : ice, k == 3 ? 207 : 60, 1);
        for (int j = 0; j < 24; ++j) {
            float b = tau * j / 24;
            line(x + r * sin(b), y - r * cos(b), x + (r - (j % 3 ? 4 : 10)) * sin(b),
                 y - (r - (j % 3 ? 4 : 10)) * cos(b), honey, 1, 160);
        }
        line(x - r + 6, y, x + r - 6, y, ice, 1, 61);
        line(x, y - r + 6, x, y + r - 6, ice, 1, 61);
        text(x, y - r - 26, "N", 17, honey, .5f, serif);
        for (int i = 0; i < 6; ++i) {
            V p = i == 4 ? H::tower : i == 5 ? H::market : H::rock(i);
            circle(px(p), py(p), scale * 6.2f, 0x759394, 168);
        }
        V origin = a.boat.pos(), prev = origin;
        for (int j = a.gate; j <= (course ? a.count() : a.gate); ++j) {
            V q = course ? a.mark(j) : a.goal();
            line(px(prev), py(prev), px(q), py(q), j == a.gate ? honey : mint, big ? 2.4f : 1.5f,
                 j == a.gate ? 240 : 149);
            if (course && j < a.count()) {
                V span = a.edge(j) * H::post;
                line(px(q - span), py(q - span), px(q + span), py(q + span), j == a.gate ? honey : mint, 3);
            }
            prev = q;
        }
        for (int j = 0; j < a.hazards(); ++j) {
            V p = a.eddy(j);
            circle(px(p), py(p), scale * 3.35f, coral, 235);
            circle(px(p), py(p), scale * 3.35f + 2, coral, 182, 1);
        }
        for (int j = 0; j < 5; ++j) {
            V p = H::pier(j);
            float X = px(p), Y = py(p);
            bool marked = !course && a.target == j;
            if (marked)
                circle(X, Y, big ? 23 : 12, honey, 255, 2);
            if (big) {
                circle(X, Y, 16, 0x071623);
                circle(X, Y, 16, colors[j], 220, 1.5f);
                text(X, Y - 13, to_string(j + 1), 19, colors[j], .5f, bold);
            } else
                diamond(X, Y, 6, colors[j]);
        }
        V f = dir(a.boat.yaw), v{f.z, 0, -f.x};
        auto point = [&](V q) { return pt(px(origin) + q.x, py(origin) - q.z); };
        float m = big ? 1.5f : 1;
        circle(px(origin), py(origin), 9 * m, ink, 164);
        d->AddTriangleFilled(point(f * (12 * m)), point(v * (6 * m) - f * (6 * m)),
                             point(v * (-6 * m) - f * (6 * m)), color(white, 255));
    };
    auto warning = [&]() {
        if (g.stormRecord.blocked || g.stormRecord.failed) {
            rect(cx - 240, h - 41, 480, 35, ink, 241, 5);
            text(cx, h - 37, "저장 불가   ·   이번 플레이에만 적용됩니다", 18, coral, .5f, bold);
        }
    };
    if (a.chart) {
        rect(0, 0, w, h, ink, 155);
        panel(cx - 620, top, 1240, 726);
        text(cx - 570, top + 28, "별등대 군도", 36, honey, 0, bold);
        text(cx - 568, top + 80, "항해도    /    일시 정지", 18, ice);
        text(cx - 4, top + 34, format("등대 복원   {} / 4", a.lights()), 27, honey, 0, bold);
        text(cx - 4, top + 77,
             course ? "붉은 소용돌이는 방어막으로 통과하세요."
                    : "번호를 누르거나 목적지를 선택하면 항로가 표시됩니다.",
             18, pale);
        ocean(cx - 306, top + 361, 222, true);
        for (int i = 0; i <= 4; ++i) {
            float x = cx - 4, y = top + 118 + i * 89;
            bool on = course ? a.run == i : a.target == i;
            rect(x, y, 579, 80, (!course && hot(x, y, 579, 80)) || on ? 0x194053 : 0x0b1d30, 238, 6);
            rect(x, y, 4, 80, colors[i]);
            if (on)
                box(x, y, 579, 80, colors[i], 1, 188);
            text(x + 21, y + 10, format("{}    {}", i + 1, places[i]), 20, colors[i], 0, bold);
            text(x + 21, y + 45,
                 i == 4          ? "순회 경주   ·   관문 14개"
                 : a.log.best[i] ? format("{} 점등 완료", relics[i])
                 : a.ready(i)    ? format("{} 운반 가능", relics[i])
                                 : string(tasks[i]),
                 17, pale);
            if (a.log.best[i] && a.log.best[i] <= H::goalTime(i)) {
                diamond(x + 352, y + 26, 9, honey);
                text(x + 367, y + 13, "금메달", 17, honey, 0, bold);
            }
            text(x + 555, y + 10, best(i), 22, honey, 1, bold);
            text(x + 555, y + 46, "금메달   " + H::timeText(H::goalTime(i)), 16, ice, 1);
        }
        text(cx + 285, top + 573,
             a.log.restored() ? "복원 완료   ·   필드에서 초당 마력 +2"
                              : "등불 네 개를 항구로 운반하면 초당 마력 +2",
             18, mint, .5f, bold);
        line(cx - 574, top + 613, cx + 575, top + 613, brass);
        button(cx - 573, top + 635, 224, "M    항해 계속", mint);
        button(cx - 320, top + 635, 268, course ? "X    중단 후 항구로" : "X    항구로 귀환", pale);
        if (course)
            button(cx - 26, top + 635, 255, "R    다시 출발", honey);
        button(cx + 358, top + 635, 215, "F1    토벌 메뉴", ice);
        warning();
        return;
    }
    if (result) {
        bool medal = a.elapsed() <= H::goalTime(a.run);
        float x = 66, y = h * .5f - 212;
        panel(x, y, 412, 425);
        text(x + 32, y + 27, a.run == 4 ? "군도 순회 경주" : relics[a.run], 22, colors[a.run], 0, bold);
        text(x + 31, y + 68,
             a.raised     ? "등대에 불을 밝혔습니다"
             : a.run == 4 ? "순회 경주 완주"
                          : "운반 완료",
             31, honey, 0, bold);
        line(x + 33, y + 128, x + 378, y + 128, brass);
        text(x + 31, y + 142, H::timeText(a.elapsed()), 41, pale, 0, bold);
        text(x + 379, y + 158, medal ? "금메달" : "완주", 22, medal ? honey : ice, 1, bold);
        text(x + 33, y + 209,
             format("정중앙   {} / {}      소용돌이   +{}초", a.perfect, a.count(), a.fouls * 2), 18, ice);
        text(x + 33, y + 245, format("개인 최고   {}   {}", best(a.run), a.newBest ? "신기록" : ""), 19, mint,
             0, bold);
        text(x + 33, y + 282, "금메달 목표   " + H::timeText(H::goalTime(a.run)), 18, pale);
        line(x + 33, y + 327, x + 378, y + 327, brass);
        text(x + 33, y + 345, format("등대 복원    {} / 4", a.lights()), 21, honey, 0, bold);
        text(x + 33, y + 382,
             a.log.restored() ? "필드에서 초당 마력 +2 적용 중" : "네 층을 완성하면 초당 마력 +2", 17, pale);
        button(cx - 261, h - 114, 238, "R    다시 도전", ice);
        button(cx, h - 114, 261, "Enter    항구로", honey);
        warning();
        return;
    }
    rect(42, 36, 349, 110, ink, 208, 8);
    text(65, 50, course ? (a.run == 4 ? "군도 순회 경주" : format("{} 운반", relics[a.run])) : "별등대 군도",
         27, honey, 0, bold);
    text(66, 99,
         course ? format("관문   {} / {}      정중앙   {}", a.gate, a.count(), a.perfect)
                : format("등대 복원    {} / 4", a.lights()),
         18, pale);
    if (!course)
        for (int k = 0; k < 4; ++k) {
            float x = 245 + 34.f * k;
            diamond(x, 111, 11, colors[k], a.log.best[k] ? 255 : 126);
            if (!a.log.best[k])
                diamond(x, 111, a.ready(k) ? 4 : 8, ink);
        }
    unsigned marker = course ? honey : colors[a.target];
    float distance = dist(a.goal(), a.boat.pos());
    float turn = a.bearing();
    bool here = !course && a.target == dock;
    string headingName =
        course ? (a.gate == a.count() ? "별등대 결승선" : format("다음 관문   {:02}", a.gate + 1))
               : string(places[a.target]);
    rect(cx - 209, 36, 418, 83, ink, 193, 9);
    text(cx, 46, here ? headingName + "   ·   도착" : format("{}      {:.0f} m", headingName, distance), 22,
         marker, .5f, bold);
    line(cx - 166, 94, cx + 166, 94, ice, 1, 130);
    for (int j = -6; j <= 6; ++j)
        line(cx + j * 27.f, 90, cx + j * 27.f, 98, ice, 1, 159);
    diamond(cx + clamp(here ? 0.f : turn, -1.f, 1.f) * 162, 94, 9, marker);
    if (!here && abs(turn) > .69f)
        text(cx, 82, turn > 0 ? "D  오른쪽" : "A  왼쪽", 17, honey, .5f, bold);
    if (!here && abs(turn) < .66f && distance > 7) {
        auto q = view.scene.project(a.goal() + V{0, course ? 6.14f : 3.6f, 0}, w, h);
        if (q.x > 38 && q.x < w - 38 && q.y > 155 && q.y < h - 260) {
            diamond(q.x, q.y, 14, ink, 190);
            diamond(q.x, q.y, 10, marker);
            diamond(q.x, q.y, 5, ink);
        }
    }
    rect(w - 366, 36, 324, 110, ink, 208, 8);
    if (course) {
        text(w - 341, 49, H::timeText(a.elapsed()), 30, pale, 0, bold);
        text(w - 67, 58, format("가산   +{}초", a.fouls * 2), 17, coral, 1, bold);
        text(w - 341, 99, "금메달   " + H::timeText(H::goalTime(a.run)), 19, honey);
    } else if (a.target != 4 && !a.log.best[a.target]) {
        int k = a.target;
        text(w - 341, 52, format("{}   ·   {}", relics[k], a.ready(k) ? "운반 가능" : "획득 조건"), 18,
             colors[k], 0, bold);
        text(w - 341, 88, a.ready(k) ? "부두에서 E로 운반" : tasks[k], 22, honey, 0, bold);
    } else {
        text(w - 341, 55, "순회 경주    ·    개인 최고", 18, ice);
        text(w - 341, 88, best(4), 25, honey, 0, bold);
        text(w - 67, 95, "관문 14개", 17, pale, 1);
    }
    ocean(162, h - 181, 111, false);
    rect(42, h - 65, 240, 42, hot(42, h - 65, 240, 42) ? blue : ink, 222, 5);
    text(162, h - 57, "M    항해도   /   정지", 18, honey, .5f, bold);
    rect(w - 363, h - 173, 321, 150, ink, 214, 8);
    text(w - 339, h - 157, "Shift    가속", 19, ice, 0, bold);
    text(w - 67, h - 157, format("{:.0f} %", a.fuel), 19, mint, 1, bold);
    bar(w - 338, h - 121, 270, 8, a.fuel / 100, mint, 0x338483);
    text(w - 339, h - 98, "Space    방어막", 18, pale, 0, bold);
    text(w - 67, h - 98,
         a.ward       ? "방어 중"
         : a.cooldown ? format("{:.1f}초", a.cooldown / 120.f)
                      : "준비",
         18, a.ward ? honey : mint, 1, bold);
    bar(w - 338, h - 61, 270, 7, a.ward ? a.ward / 146.f : 1.f - a.cooldown / float(H::shieldWait),
        a.ward ? honey : ice, 0x37619e);
    if (course && a.approachingHazard()) {
        rect(cx - 188, 152, 376, 45, ink, 224, 5);
        text(cx, 160, a.cooldown ? "소용돌이   ·   옆으로 피하세요" : "소용돌이   ·   Space 방어막", 20,
             coral, .5f, bold);
    } else if (a.announce) {
        static constexpr const char *messages[] = {"",
                                                   "관문 통과    ·    가속 +16",
                                                   "정중앙    ·    가속 +31",
                                                   "소용돌이    ·    기록 +2초",
                                                   "방어 성공",
                                                   "암초 주의    ·    방향을 바꾸세요",
                                                   "먼저 섬의 임무를 완료하세요"};
        rect(cx - 188, 152, 376, 45, ink, 214, 5);
        text(cx, 160, messages[int(a.event)], 20, a.event == H::Vortex ? coral : mint, .5f, bold);
    }
    if (!course && dock >= 0) {
        if (dock == 4)
            button(cx - 201, h - 155, 402, "R    군도 순회 경주 출전", honey);
        else {
            button(cx - 309, h - 155, 295, format("F    {}", places[dock]), colors[dock]);
            button(cx + 14, h - 155, 295,
                   a.ready(dock) ? format("E    {} 운반", relics[dock]) : string(tasks[dock]), honey,
                   a.ready(dock));
        }
    } else if (course && !a.ticks) {
        rect(cx - 300, h - 155, 600, 52, ink, 215, 6);
        text(cx, h - 143, "W로 출발   ·   금빛 관문을 순서대로 지나 항구로", 21, honey, .5f, bold);
    }
    float hint = g.stormRecord.blocked || g.stormRecord.failed ? h - 92 : h - 76;
    rect(cx - 358, hint, 716, 46, ink, 210, 6);
    text(cx, hint + 10,
         course ? "W   전진      A D   회전      S   감속      R   재시작      M   항해도"
                : "W   전진      A D   회전      S   후진      1 ~ 5   목적지      F1   토벌 메뉴",
         18, pale, .5f, bold);
    warning();
}
