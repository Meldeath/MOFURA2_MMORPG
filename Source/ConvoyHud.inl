void drawConvoy() {
    using R = convoy::Run;
    const auto &a = scenery.escort;
    auto &log = g.stormRecord;
    auto &top = log.convoys[a.hard];
    constexpr unsigned sea = 0x81ffec, sun = 0xffd98c, cinder = 0xff9078;
    float cx = w * .5f;
    auto level = a.hard ? "심연" : "일반";
    auto darken = [&](float y, float y2, int a1, int a2) {
        d->AddRectFilledMultiColor(pt(0, y), pt(w, y2), color(ink, a1), color(ink, a1), color(ink, a2),
                                   color(ink, a2));
    };
    auto choice = [&](float x, float width, string label, bool main, bool locked = false) {
        bool over = !locked && hot(x, h - 118, width, 57);
        rect(x, h - 118, width, 57, main ? (over ? 0xffffcb : sun) : over ? 0x25465b : 0x102738, 246, 6);
        if (!main)
            box(x, h - 118, width, 57, locked ? 0x53657a : brass, 1.21f, 182);
        text(x + width / 2, h - 104, label, 20, main ? ink : locked ? 0x94a6b9 : pale, .5f, bold);
    };
    if (a.sinking()) {
        darken(h - 215, h, 0, 241);
        text(cx, h - 148, "검은 왕관 격침", 36, sun, .5f, bold);
        if (a.aftermath > .68f)
            rect(0, 0, w, h, ink, int(239 * smooth((a.aftermath - .68f) / .40f)));
        return;
    }
    if (a.state == R::Refit) {
        rect(0, 0, w, h, ink, 153);
        text(cx, 160,
             format("{} 통과     ·     수송선  {} / {}     ·     내 배  {} / {}", R::areas[a.stage],
                    a.caravan, a.cargo(), a.hull, a.lives()),
             21, sea, .5f, bold);
        text(cx, 214, "다음 구간을 준비하세요", 41, pale, .5f, bold);
        const char *types[] = {"철갑탄", "보호막 강화", "긴급 수리"};
        const char *desc[] = {"일반탄 피해 +1", "반경 +0.9 m   ·   지속 +0.9초", "수송선 +4   ·   내 배 +3"};
        for (int k = 0; k < 3; ++k) {
            float x = cx - 533 + k * 364.f;
            bool over = hot(x, 330, 338, 224);
            rect(x, 330, 338, 224, over ? 0x24465a : 0x0e2036, 248, 8);
            box(x, 330, 338, 224, over ? sea : brass, 1.5f);
            diamond(x + 169, 371, 23, over ? sea : sun);
            text(x + 169, 358, to_string(k + 1), 19, ink, .5f, bold);
            text(x + 169, 417, types[k], 26, sun, .5f, bold);
            text(x + 169, 483, desc[k], 18, pale, .5f, bold);
        }
        text(cx, 611, format("1 ~ 3 또는 클릭으로 선택     /     다음 구간    {}", R::areas[a.stage + 1]), 21,
             pale, .5f, bold);
        text(cx, 661, "강화는 이번 출항이 끝날 때까지 유지됩니다", 17, sea, .5f, bold);
        choice(cx - 118, 236, "F1    돌아가기", false);
        return;
    }
    if (a.state != R::Sailing) {
        bool paused = a.state == R::Paused;
        bool won = a.state == R::Won;
        d->AddRectFilledMultiColor(pt(0, 0), pt(w * .5f, h), color(ink, 249), 0, 0, color(ink, 249));
        darken(h - 367, h, 0, 249);
        if (paused || a.state == R::Lost)
            rect(0, 0, w, h, ink, 96);
        text(62, 58, "S T A R F A L L     /     D U S K   S T R A I T", 17, sun, 0, serif);
        text(60, 94,
             paused               ? "일시 정지"
             : won                ? "수송선 귀항 성공"
             : a.state == R::Lost ? (a.timeout    ? "기함 격침 실패"
                                     : !a.caravan ? "수송선 침몰"
                                                  : "호위선 침몰")
                                  : "노을 해협 호위전",
             46, pale, 0, bold);
        text(64, 171, format("{}    /    제{}구간     ·     {}", level, a.stage + 1, R::areas[a.stage]), 20,
             sea, 0, bold);
        line(64, 218, 378, 218, brass, 1.42f);
        diamond(64, 218, 4, sun);
        if (a.state == R::Ready) {
            text(64, 246, "등불을 실은 수송선을 지키세요", 23, pale, 0, bold);
            const char *hints[] = {"적 가까이에서 F를 눌러 연사", "Space로 배 주변에 보호막 설치",
                                   "포탄이 닿기 직전에 설치하면 반사", "보급 상자로 두 배 수리",
                                   "마지막 구간에서 적 기함 격침"};
            for (int k = 0; k < 5; ++k) {
                diamond(73, 317 + k * 44.f, 4, k == 4 ? cinder : sea);
                text(94, 303 + k * 44.f, hints[k], 19, pale, 0, bold);
            }
        } else {
            text(64, 246, format("{} 점     ·     {:.1f}초", a.points(), a.elapsed() / 1000.f), 27, pale, 0,
                 bold);
            text(
                64, 303,
                format("수송선   {} / {}     ·     내 배   {} / {}", a.caravan, a.cargo(), a.hull, a.lives()),
                19, pale, 0, bold);
            text(64, 350,
                 format("격파  {}   ·   차단  {}   ·   반사  {}   ·   보급  {}", a.kills, a.guards,
                        a.reflections, a.crates),
                 19, pale, 0, bold);
            if (won)
                text(64, 422,
                     !a.wounds  ? "수송선 무피격"
                     : a.record ? "최고 점수 경신"
                                : "호위 완료",
                     27, sun, 0, bold);
        }
        rect(w - 394, 57, 331, 113, ink, 212, 8);
        text(w - 369, 76, top.flawless ? "수송선 무피격 달성   /   최고 점수" : "최고 점수", 17, sun, 0,
             bold);
        text(w - 369, 112, top.wins ? format("{} 점", top.best) : "—", 26, pale, 0, bold);
        text(w - 86, 119, format("{}승", top.wins), 18, sea, 1, bold);
        rect(w - 394, 190, 331, 245, ink, 223, 8);
        text(w - 370, 210, paused ? "장착한 선박 장비" : "달빛만 장비    /    0   해제", 18, sun, 0, bold);
        for (int k = 1; k <= 3; ++k) {
            float y = 255 + (k - 1) * 56.f;
            bool has = log.owns(k);
            if (a.gear == k || (!paused && has && hot(w - 394, y, 331, 56)))
                rect(w - 383, y - 2, 309, 54, 0x224659, 215, 5);
            diamond(w - 364, y + 23, 5, a.gear == k ? sea : has ? sun : 0x668395);
            text(w - 347, y, format("{}    {}", k, storm::gearNames[k]), 17, a.gear == k ? sea : pale, 0,
                 bold);
            text(w - 347, y + 24, has ? storm::gearEffects[k] : "달빛만에서 인양", 16, has ? pale : 0x98aec2,
                 0, bold);
        }
        rect(cx - 431, h - 254, 862, 104, ink, 221, 7);
        string reward = a.hard ? "폭풍의 심장   ·   시작 충전량 +3" : "달빛만의 보물   ·   최대 내구도 +1";
        text(cx, h - 239,
             log.blocked || log.failed
                 ? "기록 저장 불가   ·   이번 실행 중에만 보상 적용"
                 : string(top.wins ? "보상 획득    /    " : "첫 승리 보상    /    ") + reward,
             20, sun, .5f, bold);
        text(cx, h - 194,
             "WASD   이동       F 또는 좌클릭   연사       E 또는 우클릭   폭풍포       Space   보호막", 19,
             pale, .5f, bold);
        choice(cx - 401, 236,
               paused              ? "R   재시작"
               : !log.reinforced() ? "승리 후 심연 개방"
               : a.hard            ? "Tab   일반"
                                   : "Tab   심연",
               false, !paused && !log.reinforced());
        choice(cx - 142, 284,
               paused         ? "Enter   계속하기"
               : a.finished() ? "Enter   다시 도전"
                              : "Enter   출항",
               true);
        choice(cx + 165, 236, "F1    돌아가기", false);
        return;
    }
    darken(0, 169, 243, 0);
    darken(h - 149, h, 0, 235);
    if (a.hit || a.rattle)
        box(3, 3, w - 6, h - 6, cinder, 12, 6 * max(a.hit, a.rattle));
    auto meter = [&](float x, float y, string label, int hp, int capacity, int blink, unsigned tint) {
        text(x, y, label, 20, blink ? cinder : pale, 0, bold);
        text(x + 246, y, format("{} / {}", hp, capacity), 18, tint, 1, bold);
        for (int k = 0; k < capacity; ++k)
            rect(x + k * 248.f / capacity, y + 36, 248.f / capacity - 3, 12,
                 k < hp ? (hp <= 2 ? cinder : tint) : 0x45566c, 244, 3);
    };
    meter(43, 33, "수송선", a.caravan, a.cargo(), a.rattle, sun);
    meter(43, h - 102, "내 배", a.hull, a.lives(), a.hit, sea);
    text(cx, 22, format("{}    /    {}구간    ·    {}", level, a.stage + 1, R::areas[a.stage]), 22, pale, .5f,
         bold);
    int secs = (a.limit() - a.age + 119) / 120;
    text(w - 46, 24, format("{:02}:{:02}", secs / 60, secs % 60), 32,
         a.stage == 2 && secs <= 10 ? cinder : pale, 1, serif);
    text(w - 46, 73, "P   일시 정지", 17, pale, 1, bold);
    text(w - 45, h - 106, format("격파  {}    ·    차단  {}", a.kills, a.guards), 18, sun, 1, bold);
    text(w - 45, h - 67, storm::gearNames[a.gear], 17, pale, 1, bold);
    if (a.angler && a.ticks < 480)
        text(43, h - 213, "낚시터 세 곳   ·   시작 충전량 +2", 17, sea, 0, bold);
    if (a.stage != 2) {
        bar(cx - 221, 63, 442, 7, float(a.age) / a.limit(), sun, sea);
        text(cx, 82, format("수송선 보호    ·    {} m 남음", int(ceil((a.limit() - a.age) * 3.47f / R::hz))),
             17, sun, .5f, bold);
    } else
        for (auto &e : a.foes)
            if (e.kind == R::Crown) {
                bar(cx - 243, 62, 486, 11, float(e.hp) / e.maxhp, cinder, 0xc43242);
                text(cx, 80, format("검은 왕관    ·    {} / {}", e.hp, e.maxhp), 18, sun, .5f, bold);
            }
    int target = a.aim();
    for (int k = 0; k < int(a.foes.size()); ++k) {
        auto &e = a.foes[k];
        auto p = view.scene.project(e.p + V{0,
                                            e.kind == R::Crown  ? 3.23f
                                            : e.kind == R::Mine ? 1.48f
                                                                : 2.27f,
                                            0},
                                    w, h);
        float y = max(p.y - 25, 114.f);
        bool lock = k == target;
        if (e.kind != R::Crown) {
            rect(p.x - 43, y, 86, 7, ink, 210, 3);
            rect(p.x - 41, y + 1, 82 * float(e.hp) / e.maxhp, 5, lock ? sun : cinder, 254, 2);
        }
        if (lock) {
            diamond(p.x, y - 11, 9, ink);
            diamond(p.x, y - 11, 6, sun);
        }
    }
    if (a.offered) {
        auto p = view.scene.project(a.supply + V{0, 2.21f, 0}, w, h);
        rect(p.x - 40, p.y - 20, 80, 32, ink, 218, 5);
        text(p.x, p.y - 17, "보급", 17, sea, .5f, bold);
    }
    // Put the barge label on the side opposite the escort, away from incoming fire.
    auto q = view.scene.project(R::center + V{0, .2f, -3.68f}, w, h);
    if (a.boat.z < R::center.z - 1.3f && abs(a.boat.x) < 4.32f)
        q = view.scene.project(R::center + V{0, 3.86f, 0}, w, h);
    bool covers = dist(a.boat.pos(), R::center) <= a.radius();
    rect(q.x - 72, q.y - 26, 144, 34, ink, 220, 6);
    text(q.x, q.y - 22,
         a.rattle                ? "수송선 피격"
         : a.protects(R::center) ? "수송선 보호 중"
                                 : "수송선",
         17,
         a.rattle                ? cinder
         : a.protects(R::center) ? sea
                                 : sun,
         .5f, bold);
    auto p = view.scene.project(a.boat.pos() + V{0, 2.02f, 0}, w, h);
    diamond(p.x, p.y - 6, 9, ink);
    diamond(p.x, p.y - 6, 6, sea);
    if (a.counterText || a.notice) {
        rect(40, h - 165, 218, 39, ink, 215, 6);
        text(149, h - 159, a.counterText ? "포탄 반사   +150" : "선체 수리", 18, sea, .5f, bold);
    }
    array<string, 3> labels = {target < 0 ? "F   적에게 접근" : "F   연사",
                               a.charge == R::maxCharge ? "E   폭풍포 발사"
                                                        : format("E   폭풍포   {} / 8", a.charge),
                               a.ward       ? (a.protects(R::center) ? "수송선 보호 중" : "보호막 작동 중")
                               : a.cooldown ? format("Space   {:.1f}초", a.cooldown / 120.f)
                               : covers     ? "Space   함께 보호"
                                            : "Space   내 배 보호"};
    float fill[] = {1 - a.reload / 42.f, a.charge / 8.f,
                    a.ward ? float(a.ward) / a.duration() : 1 - float(a.cooldown) / R::shieldWait};
    for (int j = 0; j < 3; ++j) {
        float x = cx - 338 + j * 232.f;
        rect(x, h - 107, 212, 65, ink, 234, 6);
        text(x + 106, h - 94, labels[j], 18,
             j == 2 && !a.cooldown && !covers ? sun
             : fill[j] >= 1                   ? sea
                                              : pale,
             .5f, bold);
        bar(x + 12, h - 57, 188, 4, fill[j], j == 1 ? sun : sea, sea);
    }
}
