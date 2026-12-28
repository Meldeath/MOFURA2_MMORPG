void openSanctum(bool tower = false) {
    if (mode == Mode::Game && (g.rest > 0 || !g.grounded || g.riding || g.glide)) {
        g.say("전투가 끝난 뒤 지상에서 입장하세요");
        return;
    }
    g.enterSanctum(mode == Mode::Game, false, true, tower);
    hidden = false;
    blockClick = true;
    mode = Mode::Game;
    view.boom = -1;
    g.sound.play("belfry", .47f, .72f);
}
void closeSanctum() {
    mode = g.raid.field ? Mode::Game : Mode::Create;
    g.leaveSanctum();
    blockClick = true;
    hidden = false;
    view.photo = false;
    view.boom = -1;
    g.sound.play("menu", .34f);
}
void launchSanctum(bool lobby = false, bool flip = false) {
    bool hard = flip ? !g.raid.hard : g.raid.hard;
    if (hard && !g.raidBook().earned(0)) {
        g.sound.play("menu", .4f, .67f);
        return;
    }
    g.enterSanctum(g.raid.field, hard, lobby, g.raid.frost.on);
    mode = Mode::Game;
    view.boom = -1;
    blockClick = true;
    hidden = false;
}
void switchDungeon() {
    g.enterSanctum(g.raid.field, false, true, !g.raid.frost.on);
    g.sound.play("belfry", .45f, g.raid.frost.on ? 1.29f : .72f);
    view.boom = -1;
    blockClick = true;
}
void sanctumLobby() {
    using R = eclipse::Run;
    float cx = w * .5f, y = h * .5f - 342, x = 57;
    auto &r = g.raid;
    auto &book = g.raidBook();
    bool tower = r.frost.on;
    auto row = book.scores[r.hard];
    panel(x, y, 454, 676);
    text(x + 32, y + 28,
         tower ? "S T A R F A L L    /    F R O S T" : "S T A R F A L L    /    E C L I P S E", 17, gold, 0,
         serif);
    text(x + 30, y + 64, r.name(), 40, pale, 0, bold);
    text(x + 32, y + 127, "4인 던전     ·     AI 동료 3명     ·     레벨 8", 18, ice);
    line(x + 32, y + 174, x + 422, y + 174, brass);
    text(x + 32, y + 195, tower ? "01    E로 빙창을 나에게 유도" : "01    가시 짐승 무리 처치", 21, gold, 0,
         bold);
    text(x + 32, y + 232, tower ? "02    명중 직전 F로 빙창 반사" : "02    수호자의 절멸 시전은 E로 차단", 19,
         pale, 0, bold);
    text(x + 32, y + 267, tower ? "03    눈보라는 금빛 원에서 피하기" : "03    결계가 나타나면 수정을 파괴",
         19, pale, 0, bold);
    text(x + 32, y + 315, "전투 직업", 18, ice);
    for (int j = 0; j < 3; ++j)
        if (button(x + 27 + j * 135, y + 352, 127, 47, format("{}  {}", j + 1, jobs[j]), g.hero.job == j)) {
            g.hero.job = j;
            g.health = float(g.maxHP());
        }
    text(x + 32, y + 428,
         format("{}     ·     {:.0f}초     ·     물약 {}개", r.hard ? "영웅" : "일반", r.limit(),
                g.hero.potions),
         21, gold, 0, bold);
    text(x + 32, y + 471, format("{}회 승리     /     최고 기록  {}", row.wins, R::timeString(row.best)), 18,
         pale);
    if (button(x + 28, y + 520, 398, 50,
               book.earned(0) ? (r.hard ? "Tab    일반으로 변경" : "Tab    영웅으로 변경")
                              : "일반 승리 시 영웅 난이도 개방"))
        launchSanctum(true, true);
    if (button(x + 28, y + 591, 126, 53, "Esc   복귀")) {
        closeSanctum();
        return;
    }
    if (button(x + 166, y + 591, 260, 53, "Enter    전투 시작", false, true))
        launchSanctum();
    float bx = w - 418;
    rect(bx, y + 32, 367, 192, ink, 220, 7);
    text(bx + 25, y + 52, "여정에 적용되는 보상", 22, gold, 0, bold);
    text(bx + 25, y + 99, tower ? "일반    4번 기술의 생명력 회복 +24" : "일반    3연타 적중 시 생명력 +8",
         17, book.earned(0) ? ice : pale, 0, bold);
    text(bx + 25, y + 135, tower ? "영웅    동료 공격 피해 +20%" : "영웅    완벽 회피 시 2 ~ 4번 기술", 17,
         book.earned(1) ? ice : pale, 0, bold);
    if (!tower)
        text(bx + 81, y + 166, "재사용 대기시간 1.5초 감소", 17, book.earned(1) ? ice : pale);
    if (button(bx, y + 245, 367, 55, tower ? "V    일식의 성소로 변경" : "V    서리 종루로 변경", false,
               true)) {
        switchDungeon();
        return;
    }
    if (tower) {
        rect(bx, y + 324, 367, 109, ink, 220, 7);
        text(bx + 24, y + 341, "이솔을 지키세요", 19, gold, 0, bold);
        text(bx + 24, y + 379, "감옥은 공격으로 파괴  ·  부활은 4번", 17, ice);
    }
    rect(cx - 223, h - 89, 446, 48, ink, 215, 7);
    text(cx, h - 78, "본편 진행도와 소지품은 유지됩니다", 19, ice, .5f, bold);
    if (book.blocked || book.failed)
        text(cx, h - 36, "저장 불가  ·  이번 플레이에만 적용됩니다", 17, 0xff9981, .5f, bold);
}
void sanctumMenu() {
    auto &r = g.raid;
    auto &t = g.trial;
    bool tower = r.frost.on;
    auto &book = g.raidBook();
    float cx = w * .5f, cy = h * .5f;
    panel(cx - 330, cy - 313, 660, 626);
    text(cx, cy - 282, format("{}     /     {}", r.name(), r.hard ? "영웅" : "일반"), 21, ice, .5f, bold);
    text(cx, cy - 234, t.result ? r.reason : "전투 일시 정지", 31, t.result < 0 ? 0xff987b : gold, .5f, bold);
    ornament(cx, cy - 170, 268);
    text(cx, cy - 143,
         format("{}    ·    {:.1f}초    ·    직접 준 피해  {}", jobs[g.hero.job], t.time, t.damage), 20, pale,
         .5f, bold);
    for (int k = 0; k < 4; ++k) {
        float x = cx + (k - 1.5f) * 141;
        rect(x - 66, cy - 86, 132, 80, 0x1b364a, 205, 6);
        text(x, cy - 80,
             tower ? array<string, 4>{"도발 전환", "빙창 반사", "감옥 파괴", "온기 획득"}[k]
                   : array<string, 4>{"시전 차단", "피해 분담", "수정 파괴", "완벽 회피"}[k],
             16, ice, .5f, bold);
        text(x, cy - 52,
             to_string(
                 tower ? array<int, 4>{r.frost.redirected, r.frost.parries, r.frost.rescues, r.frost.fires}[k]
                       : array<int, 4>{r.interrupts, r.links, r.shattered, t.perfect}[k]),
             27, gold, .5f, bold);
    }
    if (t.result > 0) {
        text(cx, cy + 20,
             r.first && tower ? (r.hard ? "영웅 보상 획득   ·   동료 공격 피해 +20%"
                                        : "일반 보상 획득   ·   치유량 +24와 영웅 개방")
             : r.first        ? (r.hard ? "영웅 보상 획득   ·   완벽 회피로 기술 대기시간 감소"
                                        : "일반 보상 획득   ·   3연타 생명력 회복과 영웅 개방")
             : r.record       ? "개인 최고 기록 경신"
                              : format("{} 공략 완료", r.name()),
             19, gold, .5f, bold);
        text(cx, cy + 59,
             book.blocked || book.failed
                 ? "저장 불가   ·   이번 플레이에만 적용됩니다"
                 : format("누적 {}회     ·     최고 기록  {}", book.scores[r.hard].wins,
                          eclipse::Run::timeString(book.scores[r.hard].best)),
             18, ice, .5f);
    } else if (!t.result) {
        if (button(cx - 244, cy + 23, 488, 52, "Esc    전투 계속", false, true))
            mode = Mode::Game;
    } else
        text(cx, cy + 32,
             tower ? "빙창은 E로 도발한 뒤 1초 이내에 맞을 때 F를 누르세요."
                   : "4번 기술로 동료를 부활시키고 금빛 원에서 뭉치세요.",
             18, pale, .5f);
    if (button(cx - 245, cy + 116, 238, 52, "R    다시 도전", false, t.result != 0)) {
        launchSanctum();
        return;
    }
    if (button(cx + 7, cy + 116, 238, 52, "M    입장 준비")) {
        launchSanctum(true);
        return;
    }
    if (button(cx - 245, cy + 191, 490, 52, r.field ? "X    여정으로 복귀" : "X    시작 화면으로 복귀"))
        closeSanctum();
}
void sanctumPanel() {
    using R = eclipse::Run;
    auto &r = g.raid;
    auto &b = g.enemies.back();
    float cx = w * .5f, x = w - 322;
    constexpr unsigned mint = 0x89ffdf, red = 0xff9273, pink = 0xffa1ef;
    rect(cx - 278, 25, 556, 82, ink, 226, 6);
    text(cx, 32,
         r.phase == R::Pack     ? "일식의 수호자    ·    봉인 중"
         : r.phase == R::Shards ? "일식의 수호자    ·    무적"
                                : "일식의 수호자",
         23, gold, .5f, bold);
    bar(cx - 254, 73, 508, 16, b.hp / b.maxhp, r.binds() ? 0xbe83ff : 0xff6857,
        r.binds() ? 0x643490 : 0x8d1c2b);
    text(cx, 70, format("{} / {}", int(ceil(b.hp)), int(b.maxhp)), 15, white, .5f, bold);
    for (float step : {.33f, .66f})
        diamond(cx - 254 + 508 * step, 81, 6, gold);
    rect(x, 27, 289, 194, ink, 218, 6);
    text(x + 21, 45, "일식의 성소", 22, gold, 0, bold);
    text(x + 267, 48, r.hard ? "영웅" : "일반", 18, ice, 1, bold);
    text(x + 21, 89, format("광폭화까지   {:.1f}초", max(0.f, r.limit() - g.trial.time)), 18, pale);
    line(x + 21, 126, x + 267, 126, brass);
    text(x + 21, 140, format("수정 파괴   {} / {}", r.shattered, r.hard ? 6 : 4), 18, pale);
    text(x + 21, 176, format("시전 차단   {}     결속   {}", r.interrupts, r.links), 17, ice);
    unsigned c = gold;
    string hint;
    float ratio = 0;
    if (r.phase == R::Pack)
        hint = format("가시 짐승 {}마리 남음   ·   3 광역 공격", g.sanctumAdds());
    else if (r.phase == R::Shards) {
        hint = format("결계 폭발  {:.1f}초   ·   수정 {}개 파괴", max(0.f, r.ttl), g.sanctumAdds());
        c = pink;
        ratio = r.ttl / r.deadline();
    } else if (r.stun > 0) {
        hint = format("무력화  {:.1f}초   ·   피해 +40%", r.stun);
        c = mint;
        ratio = r.stun / 4;
    } else if (r.wind > 0) {
        c = red;
        ratio = 1 - r.wind / r.total;
        if (r.pattern == R::Crush)
            hint = "대지 분쇄   ·   원 밖으로 이동";
        if (r.pattern == R::Starfall)
            hint = "낙성   ·   붉은 원 이탈";
        if (r.pattern == R::Halo) {
            hint = "일식 파동   ·   안쪽 청록색 원으로";
            c = mint;
        }
        if (r.pattern == R::Cross)
            hint = "십자 절단   ·   붉은 선 사이로";
        if (r.pattern == R::Chant) {
            hint = "절멸 시전   ·   E로 즉시 차단";
            c = pink;
        }
        if (r.pattern == R::Share) {
            hint = format("피해 분담   ·   금빛 원에 집결   {} / 4",
                          g.linkedParty() + int(dist(g.hero.p, r.aim) < r.radius()));
            c = gold;
        }
        if (r.wind <= .22f && r.unsafe(g.hero.p) && g.dodge <= 0) {
            hint = "Q   지금 회피";
            c = mint;
        }
        hint += format("     {:.1f}초", r.wind);
    } else if (r.noticeTime > 0)
        hint = r.notice;
    if (!hint.empty()) {
        rect(cx - 240, 122, 480, 52, ink, 222, 6);
        text(cx, 132, hint, 20, c, .5f, bold);
        if (ratio > 0)
            bar(cx - 234, 166, 468, 5, ratio, c, c);
    }
    if (g.target >= 0) {
        auto &e = g.enemies[g.target];
        float range = dist(g.hero.p, e.p);
        float a = remainderf(heading(e.p - g.hero.p) - g.yaw, tau);
        string which = e.type == 3 ? "결계 수정" : e.type == 2 ? "수호자" : "가시 짐승";
        text(x + 17, 243, format("{}   {:.1f} m", which, range), 19, pale, 0, bold);
        text(x + 270, 243, abs(a) < .65f ? "정면" : a > 0 ? "오른쪽" : "왼쪽", 18, gold, 1, bold);
        if (e.type == 3 || e.type == 1)
            bar(x + 17, 274, 253, 8, e.hp / e.maxhp, pink, 0x773455);
    }
    rect(cx + 265, h - 103, 127, 73, ink, 227, 6);
    box(cx + 265, h - 103, 127, 73, r.pattern == R::Chant ? pink : brass, 1);
    text(cx + 328, h - 96, "E   차단", 18, r.pattern == R::Chant ? pink : ice, .5f, bold);
    text(cx + 328, h - 65,
         r.rupture > 0           ? format("{:.1f}초", r.rupture)
         : r.pattern == R::Chant ? "지금 사용"
                                 : "준비",
         16, gold, .5f, bold);
}
