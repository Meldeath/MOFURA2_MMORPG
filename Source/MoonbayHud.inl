void drawBay() {
    using B = bay::Voyage;
    const auto &a = scenery.salvage;
    auto &ledger = g.stormRecord;
    auto &best = ledger.salvage[a.hard];
    constexpr unsigned cyan = 0x7ff5e4, sun = 0xffd68a, red = 0xff846b;
    float cx = w * .5f;
    auto timeText = [](int ms) {
        return format("{:02}:{:02}.{:02}", ms / 60000, ms / 1000 % 60, ms / 10 % 100);
    };
    auto level = a.hard ? "심해" : "연안";
    auto shade = [&](ImVec2 left, ImVec2 right, int start, int end) {
        d->AddRectFilledMultiColor(left, right, color(ink, start), color(ink, start), color(ink, end),
                                   color(ink, end));
    };
    if (a.state != B::Sailing) {
        bool paused = a.state == B::Paused, won = a.state == B::Won;
        d->AddRectFilledMultiColor(pt(0, 0), pt(w * .49f, h), color(ink, 243), 0, 0, color(ink, 243));
        shade(pt(0, h - 356), pt(w, h), 0, 253);
        if (!won && a.state != B::Briefing)
            rect(0, 0, w, h, ink, 94);
        text(64, 62, "S T A R F A L L     /     M O O N B A Y", 18, sun, 0, serif);
        text(61, 96,
             paused               ? "일시 정지"
             : won                ? "보물 인양 성공"
             : a.state == B::Lost ? (a.hull ? "시간 초과" : "선체 파괴")
                                  : "달빛만의 보물",
             48, pale, 0, bold);
        text(65, 176, format("{}    /    {}초    ·    보물 상자 3개", level, a.limit() / B::hz), 20, cyan, 0,
             bold);
        line(65, 222, 371, 222, brass, 1.4f);
        diamond(65, 222, 4, sun);
        if (a.state == B::Briefing) {
            text(65, 249, "난파선에 잠든 장비를 찾으세요", 23, pale, 0, bold);
            const char *instructions[] = {"물음표 근처에서 E로 음파 탐색", "떠오른 상자 옆에서 F로 연결",
                                          "중앙의 청록색 항구까지 견인", "소용돌이는 Space로 방어"};
            for (int k = 0; k < 4; ++k) {
                float y = 305 + 45.f * k;
                diamond(73, y + 12, 4, k == 3 ? red : cyan);
                text(95, y, instructions[k], 19, pale, 0, bold);
            }
        } else {
            text(65, 249, format("인양한 상자     {} / 3", a.count()), 25, pale, 0, bold);
            text(65, 303, format("항해 시간     {}", timeText(a.elapsed())), 21, pale, 0, bold);
            text(65, 351, format("소용돌이 피해    {}회", a.impacts), 20, pale, 0, bold);
            text(65, 409,
                 won ? (a.impacts == 0 ? "무사 귀항"
                        : a.record     ? "최단 기록 경신"
                                       : "인양 완료")
                     : "항구로 옮긴 장비는 유지됩니다",
                 22, sun, 0, bold);
        }
        if (!paused) {
            rect(57, 490, 341, 108, ink, 213, 7);
            float mx = 115, my = 544;
            circle(mx, my, 44, brass, 189, 1);
            circle(mx, my, 5, cyan, 211, 1.4f);
            for (int j = 0; j < 3; ++j) {
                auto q = dir(a.headingTo(j)) * 33.f;
                diamond(mx + q.x, my - q.z, 4, B::hue[j]);
            }
            for (int j = 0; j < a.hazards(); ++j) {
                auto q = a.vortex(j);
                circle(mx + q.x, my - q.z, 3.3f, red, 188);
            }
            text(192, 510, format("항로   {:02} / 15", a.layout + 1), 19, pale, 0, bold);
            text(192, 548, "A   이전      D   다음", 17, sun, 0, bold);
        }
        float x = w - 393;
        rect(x, 58, 335, 115, ink, 214, 7);
        text(x + 24, 76, best.flawless ? "무사 귀항     ·     최고 기록" : "최고 기록", 18, sun, 0, bold);
        text(x + 24, 114, best.wins ? timeText(best.best) : "--:--.--", 29, pale, 0, serif);
        text(w - 84, 116, format("{}회 완료", best.wins), 18, cyan, 1, bold);
        rect(x, 190, 335, 263, ink, 224, 7);
        text(x + 23, 210, "폭풍의 심장   /   선박 장비", 20, sun, 0, bold);
        text(x + 23, 242, paused ? "토벌 대기 화면에서 장착 가능" : "숫자 키 또는 클릭으로 장착", 15, pale, 0,
             bold);
        for (int j = 1; j <= 3; ++j) {
            float y = 213 + 56.f * j;
            bool equipped = ledger.gear == j;
            if (equipped || (!paused && hot(x, y, 335, 56)))
                rect(x + 9, y, 317, 54, 0x23455a, 231, 5);
            diamond(x + 29, y + 25, 6, B::hue[j - 1]);
            text(x + 47, y + 3, format("{}    {}", j, storm::gearNames[j]), 17, B::hue[j - 1], 0, bold);
            text(w - 81, y + 3,
                 equipped         ? "장착 중"
                 : ledger.owns(j) ? "보유"
                                  : "미발견",
                 16, equipped ? cyan : pale, 1, bold);
            text(x + 47, y + 28, storm::gearEffects[j], 15, pale, 0, bold);
        }
        rect(cx - 421, h - 258, 842, 104, ink, 206, 9);
        text(cx, h - 242,
             ledger.failed || ledger.blocked
                 ? "기록 저장 불가    ·    이번 실행 중에만 장비를 사용할 수 있습니다"
             : won ? "회수한 장비를 장착하고 폭풍의 심장에 도전하세요"
                   : "상자를 항구에 옮길 때마다 선박 장비를 획득합니다",
             20, sun, .5f, bold);
        text(cx, h - 196,
             "WASD   이동      Shift   가속      E   탐색      F   견인      Space   보호막      1 ~ 3   "
             "목표 변경",
             19, pale, .5f, bold);
        auto choice = [&](float x0, float size, string label, bool prime, bool locked = false) {
            bool over = hot(x0, h - 119, size, 56) && !locked;
            rect(x0, h - 119, size, 56, prime ? (over ? 0xffe8b7 : sun) : over ? 0x234459 : 0x102537, 251, 6);
            if (!prime)
                box(x0, h - 119, size, 56, locked ? 0x53637a : brass, 1.3f, 188);
            text(x0 + size / 2, h - 105, label, 20, prime ? ink : locked ? 0x9bacbc : pale, .5f, bold);
        };
        choice(cx - 401, 236,
               paused                    ? "R   재시작"
               : !ledger.salvage[0].wins ? "완료 후 심해 개방"
               : a.hard                  ? "Tab   연안"
                                         : "Tab   심해",
               false, !paused && !ledger.salvage[0].wins);
        choice(cx - 142, 284,
               paused     ? "Enter   계속하기"
               : won      ? "Enter   다음 항로"
               : a.done() ? "Enter   다시 도전"
                          : "Enter   출항",
               true);
        choice(cx + 165, 236, "F1   폭풍의 심장", false);
        return;
    }
    shade(pt(0, 0), pt(w, 179), 243, 0);
    shade(pt(0, h - 175), pt(w, h), 0, 248);
    if (a.flash)
        box(3, 3, w - 6, h - 6, red, 14, clamp(a.flash * 6, 0, 200));
    text(43, 33, format("달빛만    /    {}", level), 23, sun, 0, bold);
    text(44, 73, format("회수     {} / 3", a.count()), 19, pale, 0, bold);
    int secs = (a.limit() - a.ticks + B::hz - 1) / B::hz;
    text(w - 42, 28, format("{:02}:{:02}", secs / 60, secs % 60), 33, secs < 16 ? red : pale, 1, serif);
    text(w - 42, 78, "P   일시 정지", 17, pale, 1, bold);
    V ship = a.boat.pos();
    int id = a.target;
    V goal = a.tow >= 0 ? V{} : a.boxes[id].p;
    float range = dist(ship, goal);
    bool close = a.tow < 0 && a.boxes[id].seen && range <= B::link;
    unsigned tint = a.tow >= 0 ? cyan : B::hue[id];
    string objective = a.tow >= 0          ? "항구로 견인"
                       : a.boxes[id].seen  ? close ? "F    상자 연결" : "발견한 상자로 이동"
                       : a.ping            ? "탐색 중"
                       : range <= B::range ? (a.cooldown ? "음파 충전 중" : "E    음파 탐색")
                                           : "수색 지점으로 이동";
    text(cx, 27, format("{}     ·     {:.0f} m", objective, range), 24, pale, .5f, bold);
    text(cx, 68, format("{}    {}", id + 1, storm::gearNames[id + 1]), 18, tint, .5f, bold);
    if (a.notice) {
        string hint;
        switch (a.message) {
        case B::Echo:
            hint = "음파가 닿으면 상자가 떠오릅니다";
            break;
        case B::Empty:
            hint = "신호 없음   ·   물음표 19 m 안에서 탐색하세요";
            break;
        case B::Found:
            hint = "보물 발견   ·   상자에 가까이 다가가세요";
            break;
        case B::Nearer:
            hint = "상자 5.8 m 안에서 F를 누르세요";
            break;
        case B::Attached:
            hint = "연결 완료   ·   중앙의 청록색 원으로 귀항";
            break;
        case B::Torn:
            hint = "밧줄이 끊어졌습니다   ·   F로 다시 연결";
            break;
        case B::Hit:
            hint = "소용돌이 충돌   ·   내구도 -1";
            break;
        case B::Saved:
            hint = format("{} 회수 완료", storm::gearNames[a.last + 1]);
            break;
        case B::Search:
            hint = "먼저 E로 상자를 탐색하세요";
            break;
        case B::Shield:
            hint = "선박과 상자 보호   ·   2.2초";
            break;
        case B::Protected:
            hint = "소용돌이 방어 성공";
            break;
        default:
            break;
        }
        rect(cx - 234, 111, 468, 44, ink, 212, 7);
        text(cx, 119, hint, 19, a.message == B::Torn || a.message == B::Hit ? red : sun, .5f, bold);
    }
    // North is always up, both on the water and on the chart.
    float x = 169, y = h - 176, r = 119, scale = r / B::radius;
    circle(x, y, r + 9, ink, 207);
    circle(x, y, r, brass, 230, 1.45f);
    circle(x, y, B::port * scale, cyan, 221, 2);
    circle(x, y, r * .65f, pale, 57, 1);
    text(x, y - r - 26, "N", 16, sun, .5f, serif);
    float sx = x + ship.x * scale, sy = y - ship.z * scale;
    line(sx, sy, x + goal.x * scale, y - goal.z * scale, tint, 1.56f, 185);
    if (a.ping)
        circle(x + a.sonar.x * scale, y - a.sonar.z * scale, a.sweep() * scale, cyan, 175, 1.45f);
    for (int j = 0; j < a.hazards(); ++j) {
        auto q = a.vortex(j);
        circle(x + q.x * scale, y - q.z * scale, a.danger() * scale, red, 172);
        circle(x + q.x * scale, y - q.z * scale, a.danger() * scale + 3, red, 170, 1);
    }
    for (int j = 0; j < 3; ++j)
        if (!a.banked(j)) {
            V q = a.boxes[j].p;
            float px = x + q.x * scale, py = y - q.z * scale;
            if (a.boxes[j].seen)
                diamond(px, py, 7, B::hue[j]);
            else
                text(px, py - 13, "?", 21, B::hue[j], .5f, bold);
            if (j == id && a.tow < 0)
                circle(px, py, 14, B::hue[j], 218, 1.5f);
        }
    auto marker = [&](float offset, float n) {
        return pt(sx + n * sin(a.boat.yaw + offset), sy - n * cos(a.boat.yaw + offset));
    };
    d->AddTriangleFilled(marker(0, 10), marker(2.47f, 8), marker(-2.47f, 8), color(white));
    if (range > 2.4f) {
        auto q = view.scene.project(goal + V{0, 1.74f, 0}, w, h);
        auto from = view.scene.project(ship, w, h);
        float dx = q.x - from.x, dy = q.y - from.y;
        float amount =
            min(1.f, min((w * .5f - 100) / max(.1f, abs(dx)), (h * .5f - 189) / max(.1f, abs(dy))));
        float xx = from.x + dx * amount, yy = from.y + dy * amount;
        float angle = atan2(dy, dx);
        circle(xx, yy, 20, ink, 219);
        circle(xx, yy, 19, tint, 196, 1.5f);
        if (amount < 1) {
            auto t = [&](float off) { return pt(xx + cos(angle + off) * 11, yy + sin(angle + off) * 11); };
            d->AddTriangleFilled(t(0), t(2.38f), t(-2.38f), color(tint));
        } else if (a.tow >= 0 || a.boxes[id].seen)
            diamond(xx, yy, 8, tint);
        else
            text(xx, yy - 15, "?", 22, tint, .5f, bold);
    }
    text(w - 49, h - 110, a.reinforced ? "호위 보상   ·   내구도 +1" : "선체 내구도", 17, pale, 1, bold);
    for (int i = 0; i < a.lives(); ++i)
        rect(w - 84 - i * 40.f, h - 67, 33, 13, i < a.hull ? (a.hull == 1 ? red : cyan) : 0x31465b, 247, 3);
    array<string, 4> labels{"Shift   가속",
                            a.cooldown ? format("E   {:.1f}초", a.cooldown / 120.f) : "E   음파 탐색",
                            a.tow >= 0 ? "F   견인 중" : "F   연결",
                            a.ward   ? "Space   보호 중"
                            : a.wait ? format("Space   {:.1f}초", a.wait / 120.f)
                                     : "Space   보호막"};
    float fill[] = {a.fuel / float(B::fuelMax), 1 - a.cooldown / float(B::scanWait),
                    a.tow >= 0 || close ? 1.f : 0.f,
                    a.ward ? a.ward / 264.f : 1 - a.wait / float(B::wardWait)};
    for (int k = 0; k < 4; ++k) {
        float left = cx - 391 + k * 199.f;
        rect(left, h - 106, 184, 63, ink, 231, 6);
        text(left + 92, h - 94, labels[k], 18, fill[k] >= .999f ? cyan : pale, .5f, bold);
        bar(left + 15, h - 60, 154, 4, fill[k], k == 2 ? sun : cyan, cyan);
    }
}
