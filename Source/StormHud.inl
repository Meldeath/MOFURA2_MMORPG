// Member functions of Interface. The sea, damage warnings and projectiles live in the world.
bool stormAvailable() const {
    if (scenery.active)
        return !scenery.studio.active && !scenery.director.open && !scenery.director.preview &&
               (scenery.route.active
                    ? !scenery.route.busy() && (scenery.route.browsing || scenery.skiff.sea.active)
                    : scenery.skiff.active && scenery.skiff.sea.active);
    return !view.dressing && !view.photo && !replace && !g.dialog && !g.trial.active &&
           (mode == Mode::Create || ((mode == Mode::Game || mode == Mode::Bag) && !g.room.inside()));
}
void openStorm() {
    if (!scenery.active && mode != Mode::Create && g.rest > 0) {
        g.say("전투가 끝난 뒤 출항할 수 있습니다");
        return;
    }
    auto &boat = scenery.skiff;
    bool atSea =
        scenery.active && boat.active && boat.sea.active && !(scenery.route.active && scenery.route.browsing);
    scenery.raid.open(scenery.active, false, atSea ? boat.sea.count() : 0, g.stormRecord.gear,
                      g.stormRecord.charged(), g.stormRecord.fishing.master());
    scenery.active = true;
    blockClick = true;
    g.sound.play("rumble", .42f, .88f);
}
void drawStorm() {
    using Raid = storm::Raid;
    auto &a = scenery.raid;
    auto &ledger = g.stormRecord;
    auto &best = ledger.scores[a.hard];
    float cx = w / 2;
    auto clockText = [](int ms) {
        return format("{:02}:{:02}.{:02}", ms / 60000, (ms / 1000) % 60, (ms / 10) % 100);
    };
    constexpr unsigned sun = 0xffd584, aqua = 0x7affe7, flame = 0xff8969;
    const char *level = a.hard ? "심연" : "일반";
    auto shade = [&](float x, float y, float width, float height, int left, int right) {
        d->AddRectFilledMultiColor(pt(x, y), pt(x + width, y + height), color(ink, left), color(ink, right),
                                   color(ink, right), color(ink, left));
    };
    if (a.state != Raid::Battle) {
        bool paused = a.state == Raid::Paused;
        bool won = a.state == Raid::Won;
        shade(0, 0, w * .47f, h, 226, 0);
        d->AddRectFilledMultiColor(pt(0, h - 345), pt(w, h), 0, 0, color(ink, 250), color(ink, 250));
        if (paused || a.finished())
            rect(0, 0, w, h, ink, 73);
        text(68, 61, "S T A R F A L L     /     T E M P E S T", 18, sun, 0, serif);
        text(63, 96,
             paused                  ? "일시 정지"
             : won                   ? "폭풍을 잠재웠습니다"
             : a.state == Raid::Lost ? (a.timeout ? "시간 초과" : "선체 파괴")
                                     : "폭풍의 심장",
             49, pale, 0, bold);
        text(68, 171,
             format("새벽의 열도    /    해상 토벌전    ·    {}    ·    {}초", level, a.limit() / Raid::hz),
             19, a.hard ? flame : aqua, 0, bold);
        line(68, 218, 373, 218, brass, 1.5f);
        diamond(68, 218, 4, sun);
        if (paused || a.finished()) {
            text(68, 245, format("전투 시간      {}", clockText(a.elapsed())), 23, pale, 0, bold);
            text(68, 290, format("피격   {}회     ·     완벽 회피   {}회", a.hits, a.evades), 20, pale, 0,
                 bold);
            text(68, 331, format("폭풍포   {}회     ·     {}단계", a.bursts, a.phase + 1), 20, pale, 0, bold);
            if (won)
                text(68, 395,
                     a.hits == 0 ? "무결점 승리"
                     : a.record  ? "최단 기록 경신"
                                 : "토벌 완료",
                     28, sun, 0, bold);
        } else {
            text(68, 248, "세 겹의 핵을 파괴하세요", 25, pale, 0, bold);
            array<string, 3> hints{"붉은 낙뢰와 불꽃을 피하세요.", "파도는 푸른 틈으로 통과하세요.",
                                   "보호막이 생기면 청록색 봉인을 밟으세요."};
            for (int i = 0; i < 3; ++i) {
                diamond(75, 311 + 42.f * i, 4, i == 0 ? flame : aqua);
                text(94, 297 + 42.f * i, hints[i], 19, pale, 0, bold);
            }
        }
        rect(w - 347, 57, 286, 110, ink, 200, 8);
        text(w - 324, 73, best.flawless ? "무결점 달성     /     최고 기록" : "최고 기록", 17, sun, 0, bold);
        text(w - 323, 111, best.wins ? clockText(best.best) : "--:--.--", 27, pale, 0, serif);
        text(w - 83, 114, format("{}승", best.wins), 19, aqua, 1, bold);
        rect(w - 347, 182, 286, !scenery.port.active && a.canSail() ? 232 : 175, ink, 210, 8);
        text(w - 324, 200, format("등대의 축복    ·    {} / 3", a.beacons), 19, sun, 0, bold);
        const char *gifts[] = {"폭풍포 초기 충전 +5", "회피 대기시간 0.4초 단축", "첫 피해 1회 방어"};
        for (int j = 0; j < 3; ++j) {
            bool lit = j < a.beacons;
            float y = 243 + 34.f * j;
            diamond(w - 317, y + 12, 5, lit ? aqua : 0x778d9c);
            text(w - 298, y, gifts[j], 17, lit ? pale : 0xa6b7c7, 0, bold);
        }
        if (!scenery.port.active && a.canSail()) {
            rect(w - 329, 354, 250, 44, hot(w - 329, 354, 250, 44) ? 0x245478 : 0x163952, 247, 5);
            text(w - 204, 363, "L    등대 밝히러 가기", 18, aqua, .5f, bold);
        }
        if (!paused) {
            rect(cx - 155, 49, 310, 56, hot(cx - 155, 49, 310, 56) ? 0x206174 : 0x102e44, 235, 7);
            box(cx - 155, 49, 310, 56, sun, 1, 180);
            text(cx, 62, scenery.port.inRaid ? "H    군도 부두로 복귀" : "H    별등대 군도", 21, sun, .5f, bold);
            bool over = hot(w - 347, 430, 286, 58);
            rect(w - 347, 430, 286, 58, over ? 0x1a555e : 0x113746, 241, 7);
            box(w - 347, 430, 286, 58, aqua, 1, 169);
            text(w - 204, 444, "T    달빛만의 보물", 21, aqua, .5f, bold);
            over = hot(w - 347, 502, 286, 58);
            rect(w - 347, 502, 286, 58, over ? 0x77402f : 0x492838, 241, 7);
            box(w - 347, 502, 286, 58, sun, 1, 169);
            text(w - 204, 516, "C    노을 해협 호위전", 21, sun, .5f, bold);
            over = hot(w - 347, 574, 286, 52);
            rect(w - 347, 574, 286, 52, over ? 0x304f78 : 0x1a304b, 241, 7);
            box(w - 347, 574, 286, 52, ice, 1, 169);
            text(w - 204, 586, format("N    별비늘 낚시    {} / 9", ledger.fishing.known()), 20, ice, .5f, bold);
            rect(56, 456, 400, 151, ink, 211, 7);
            text(75, 471, "선박 장비    /    0   해제", 17, sun, 0, bold);
            for (int k = 1; k <= 3; ++k) {
                float y = 472 + k * 30.f;
                if (a.gear == k)
                    diamond(77, y + 11, 4, aqua);
                text(89, y, format("{}   {}", k, storm::gearNames[k]), 16, ledger.owns(k) ? aqua : 0x94a6b5,
                     0, bold);
                text(216, y, ledger.owns(k) ? storm::gearEffects[k] : "달빛만에서 인양", 16,
                     ledger.owns(k) ? pale : 0x94a6b5, 0, bold);
            }
        }
        bool enhanced = a.hard || ledger.scores[1].wins;
        string reward = format("{}폭풍의 문장{}    /    본편 생명력 +{}   ·   반격 시 연쇄 낙뢰 +{}",
                               !best.wins ? "첫 승리 보상   ·   " : "", enhanced ? " 강화" : "",
                               enhanced ? 25 : 15, enhanced ? 20 : 12);
        shade(cx - 501, h - 266, 152, 111, 0, 202);
        rect(cx - 349, h - 266, 698, 111, ink, 202);
        shade(cx + 349, h - 266, 152, 111, 202, 0);
        if (ledger.blocked || ledger.failed)
            reward = "기록 저장 불가     ·     현재 실행 중에만 보상이 유지됩니다";
        text(cx, h - 248, reward, 21, sun, .5f, bold);
        text(cx, h - 196,
             "WASD   이동       F 또는 좌클릭 유지   연사       Space   회피       E 또는 우클릭   폭풍포",
             20, pale, .5f, bold);
        auto choice = [&](float x, float width, string label, bool prime, bool locked = false) {
            bool over = hot(x, h - 119, width, 56) && !locked;
            rect(x, h - 119, width, 56, prime ? (over ? 0xffefbe : sun) : (over ? 0x29465c : 0x112739), 242,
                 6);
            if (!prime)
                box(x, h - 119, width, 56, locked ? 0x465365 : brass, 1.25f, 194);
            text(x + width / 2, h - 105, label, 20, prime ? ink : locked ? 0x91a4b5 : pale, .5f, bold);
        };
        choice(cx - 401, 236,
               paused            ? "R   다시 도전"
               : !ledger.bonus() ? "승리 후 심연 개방"
               : a.hard          ? "Tab   일반으로"
                                 : "Tab   심연으로",
               false, !paused && !ledger.bonus());
        choice(cx - 142, 284,
               paused         ? "Enter   계속하기"
               : a.finished() ? "Enter   다시 도전"
                              : "Enter   전투 시작",
               true);
        choice(cx + 165, 236, "Esc   돌아가기", false);
        return;
    }
    d->AddRectFilledMultiColor(pt(0, 0), pt(w, 152), color(ink, 236), color(ink, 236), 0, 0);
    d->AddRectFilledMultiColor(pt(0, h - 145), pt(w, h), 0, 0, color(ink, 251), color(ink, 251));
    if (a.kick > 0) {
        int alpha = int(157 * a.kick / 36);
        d->AddRectFilledMultiColor(pt(0, 0), pt(89, h), color(0xff2719, alpha), 0, 0, color(0xff2719, alpha));
        d->AddRectFilledMultiColor(pt(w - 89, 0), pt(w, h), 0, color(0xff2719, alpha), color(0xff2719, alpha),
                                   0);
    }
    text(44, 34, format("새벽의 열도     /     {}", level), 18, sun, 0, bold);
    if (a.beacons)
        text(44, 68, format("등대의 축복    {} / 3", a.beacons), 17, aqua, 0, bold);
    if (a.gear)
        text(44, 102,
             a.repairText ? "비상 격벽    ·    내구도 +2"
             : a.repaired ? "비상 격벽 사용 완료"
                          : storm::gearNames[a.gear],
             17, a.repairText ? aqua : sun, 0, bold);
    if (a.charged)
        text(44, 136, "호위 보상   ·   시작 충전량 +3", 17, aqua, 0, bold);
    if (a.angler)
        text(44, 170, "낚시 도감   ·   시작 충전량 +2", 17, aqua, 0, bold);
    int secs = (a.limit() - a.ticks + 119) / 120;
    text(w - 47, 27, format("{:02}:{:02}", secs / 60, secs % 60), 31, secs <= 15 ? flame : pale, 1, serif);
    text(w - 47, 70, "P   일시 정지", 17, pale, 1, bold);
    text(cx, 20, format("폭풍의 심장      ·      {}단계", a.phase + 1), 25, pale, .5f, bold);
    for (int k = 0; k < 3; ++k) {
        float x = cx - 320 + k * 216.f;
        float f = k < 2 - a.phase ? 1.f : k == 2 - a.phase ? float(a.hp) / a.capacity() : 0.f;
        bar(x, 63, 208, 12, f, a.seals ? aqua : 0xff8e72, a.seals ? 0x2687c8 : 0xb62342);
    }
    string tip = a.seals                                        ? "보호막   ·   청록색 봉인 위로 이동"
                 : a.repair                                     ? "봉인 해제   ·   선체 수리"
                 : a.warning == Raid::Lightning                 ? "낙뢰   ·   붉은 원에서 벗어나세요"
                 : a.warning == Raid::Surge || !a.waves.empty() ? "해일   ·   푸른 틈으로 이동하세요"
                 : a.warning == Raid::Volley                    ? "탄막   ·   불꽃 사이로 피하세요"
                                                                : "";
    if (!tip.empty()) {
        rect(cx - 200, 90, 400, 42, ink, 195, 6);
        text(cx, 98, tip, 19, a.seals || a.repair ? aqua : sun, .5f, bold);
    }
    if (a.guardText && !a.evadeText) {
        auto p = view.scene.project(a.boat.pos() + V{0, 2.3f, 0}, w, h);
        text(p.x, p.y - 27, "등대의 가호    ·    피해 방어", 21, sun, .5f, bold,
             int(255 * sat(a.guardText / 31.f)));
    }
    if (a.evadeText) {
        auto p = view.scene.project(a.boat.pos() + V{0, 2.3f, 0}, w, h);
        text(p.x, p.y - 27, "완벽 회피    +5", 21, aqua, .5f, bold, int(255 * sat(a.evadeText / 31.f)));
    }
    if (a.seals)
        for (int k = 0; k < a.sealCount(); ++k)
            if (a.seals & (1 << k)) {
                auto p = view.scene.project(a.seal(k) + V{0, 2.4f, 0}, w, h);
                diamond(p.x, p.y - 9, 9, ink);
                diamond(p.x, p.y - 9, 6, aqua);
            }
    if (a.guard)
        text(192, h - 108, "방어 1회", 18, sun, 0, bold);
    text(46, h - 108, "선체 내구도", 18, pale, 0, bold);
    for (int j = 0; j < a.lives(); ++j) {
        float x = 48 + j * 42.f;
        rect(x, h - 68, 35, 14, j < a.hull ? (a.hull <= 2 ? flame : aqua) : 0x293451, 252, 3);
    }
    text(w - 46, h - 106, "WASD   이동", 19, pale, 1, bold);
    text(w - 46, h - 71, format("완벽 회피    {}회", a.evades), 17, aqua, 1, bold);
    array<string, 3> labels{a.seals ? "F   보호막" : "F   연사",
                            a.cooldown ? format("Space   {:.1f}초", a.cooldown / 120.f) : "Space   회피",
                            a.charge == 10 ? "E   폭풍포 발사" : format("E   폭풍포   {} / 10", a.charge)};
    float fill[] = {a.seals ? 0.f : 1.f - a.reload / 46.f, 1.f - a.cooldown / float(a.dashDelay()),
                    a.charge / 10.f};
    for (int j = 0; j < 3; ++j) {
        float x = cx - 343 + j * 234.f;
        unsigned c = j == 2 ? sun : aqua;
        rect(x, h - 107, 218, 66, ink, 222, 6);
        box(x, h - 107, 218, 66, fill[j] >= 1 ? c : 0x657488, 1, 171);
        text(x + 109, h - 93, labels[j], 19, fill[j] >= 1 ? c : pale, .5f, bold);
        bar(x + 13, h - 57, 192, 4, fill[j], c, c);
    }
}
