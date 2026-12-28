void belfryPanel() {
    using R = eclipse::Run;
    using C = frost::Chimes;
    auto &r = g.raid;
    auto &f = r.frost;
    auto &boss = g.enemies.back();
    float cx = w * .5f, x = w - 323;
    constexpr unsigned amber = 0xffd285, cyan = 0x6beaff, warn = 0xff9079, mint = 0x84ffdb;
    auto member = [&](int j) { return j ? allies[j - 1] : "나"; };
    rect(cx - 271, 26, 542, 81, ink, 223, 7);
    text(cx, 34,
         r.binds()    ? "서리 동력핵   ·   결빙"
         : r.stun > 0 ? "서리 동력핵   ·   무력화"
                      : "서리 동력핵",
         22, amber, .5f, bold);
    bar(cx - 251, 71, 502, 17, boss.hp / boss.maxhp, r.binds() ? 0x8aebff : 0xff8a62,
        r.binds() ? 0x2878c1 : 0xb32536);
    text(cx, 68, format("{} / {}", int(ceil(boss.hp)), int(boss.maxhp)), 16, white, .5f, bold);
    for (float n : {.33f, .66f})
        diamond(cx - 251 + 502 * n, 80, 5, amber);
    rect(x, 27, 295, 308, ink, 228, 8);
    text(x + 20, 42, r.hard ? "서리 종루   ·   영웅" : "서리 종루   ·   일반", 21, amber, 0, bold);
    text(x + 273, 45, format("{:.0f}초", ceil(max(0.f, r.limit() - g.trial.time))), 18, pale, 1, bold);
    line(x + 18, 84, x + 276, 84, brass, 1, 198);
    text(x + 20, 96, "위협도", 17, ice, 0, bold);
    int mark = r.lance() ? f.locked : f.leader();
    text(x + 272, 96, format("{}   ·   {}", r.lance() ? "빙창 표적" : "우선 표적", member(mark)), 17,
         r.lance() ? warn : pale, 1, bold);
    for (int j = 0; j < 4; ++j) {
        float y = 134 + 32.f * j;
        unsigned c = mark == j ? (r.lance() ? warn : amber) : cyan;
        if (mark == j)
            diamond(x + 13, y + 11, 4, c);
        text(x + 24, y, member(j), 16, c, 0, bold);
        bar(x + 88, y + 7, 133, 10, sat(f.threat[j] / f.peak()), c, 0x2e507d);
        text(x + 276, y, format("{:.0f}", f.threat[j]), 16, pale, 1);
    }
    line(x + 18, 266, x + 276, 266, brass);
    text(x + 21, 281, format("반사 {}회    ·    이솔 구출 {}/2", f.parries, f.rescues), 17, mint, 0, bold);
    auto orient = [&](V p) {
        float a = remainderf(heading(p - g.hero.p) - g.yaw, tau);
        return abs(a) < .4f ? "정면" : abs(a) > 2.64f ? "뒤쪽" : a > 0 ? "오른쪽" : "왼쪽";
    };
    auto guide = [&](string message, unsigned hue) {
        rect(cx - 230, 181, 460, 40, ink, 227, 6);
        text(cx, 188, message, 18, hue, .5f, bold);
    };
    unsigned tone = amber;
    string hint;
    float ratio = 0;
    if (r.binds()) {
        auto &cell = g.enemies[C::cage];
        hint = format("얼음 감옥 파괴   ·   남은 시간 {:.1f}초", max(0.f, r.ttl));
        ratio = cell.hp / cell.maxhp;
        tone = cyan;
        guide(format("감옥 {} / {}   ·   {} {:.1f} m   ·   T 길게 눌러 추적", int(ceil(cell.hp)),
                     int(cell.maxhp), orient(cell.p), dist(cell.p, g.hero.p)),
              white);
    } else if (r.stun > 0) {
        hint = format("무력화   ·   피해 +40%    {:.1f}초", r.stun);
        ratio = r.stun / 4;
        tone = mint;
    } else if (r.wind > 0) {
        ratio = 1 - r.wind / r.total;
        if (r.lance()) {
            if (f.locked != 0) {
                hint =
                    format("{} 조준   ·   {}", member(f.locked), f.provoke > 0 ? "도발 대기 중" : "E로 도발");
                tone = warn;
            } else if (f.brace >= r.wind) {
                hint = "반사 준비 완료";
                tone = mint;
            } else if (f.shieldCD >= r.wind) {
                hint = "빙창 적중 임박   ·   회복 준비";
                tone = warn;
            } else if (r.wind <= C::guardTime) {
                hint = "F   지금 빙창 반사";
                tone = cyan;
            } else
                hint = "내게 빙창   ·   1초 전 F 준비";
        } else if (r.pattern == R::Gale) {
            bool inside = !r.unsafe(g.hero.p);
            hint = inside ? "온기 안에서 대기" : "눈보라   ·   금빛 원으로 이동";
            tone = inside ? mint : amber;
            if (!inside) {
                float angle = remainderf(heading(r.aim - g.hero.p) - g.yaw, tau);
                float d = flat(r.aim - g.hero.p).length();
                float X = cx + clamp(angle / 1.2f, -1.f, 1.f) * max(0.f, cx - 425);
                rect(X - 86, 202, 172, 38, ink, 213, 5);
                text(X, 208, format("{}   {:.0f} m", orient(r.aim), d), 17, amber, .5f, bold);
                diamond(X, 249, 8, amber);
            }
        } else {
            bool risk = r.unsafe(g.hero.p);
            bool evade = risk && r.wind <= .22f && g.dodge <= 0 && g.grounded;
            hint = evade  ? "Q   지금 완벽 회피"
                   : risk ? "쌍날   ·   붉은 부채꼴 이탈"
                          : "쌍날   ·   안전 지대";
            tone = risk && !evade ? warn : mint;
        }
        hint += format("     {:.1f}초", r.wind);
    } else if (r.noticeTime > 0)
        hint = r.notice;
    else
        hint = "빙창을 두 번 반사하면 동력핵 무력화";
    rect(cx - 255, 121, 510, 52, ink, 224, 6);
    text(cx, 131, hint, 20, tone, .5f, bold);
    if (ratio > 0)
        bar(cx - 247, 165, 494, 5, sat(ratio), tone, tone);
    float range = dist(boss.p, g.hero.p);
    if (!r.binds() && r.wind <= 0 && g.hero.job == 0 && range > 3.85f) {
        bool charge = range <= 8.5f && g.cd[1] <= 0 && g.mana >= 17 && g.grounded;
        guide(format("동력핵   ·   {} {:.1f} m   ·   {}", orient(boss.p), range,
                     charge ? "2 돌진" : "T 추적 후 W 접근"),
              pale);
    }
    if (f.rescue > 0) {
        rect(cx - 231, h - 281, 462, 52, 0x47162a, 231, 6);
        string state = g.cd[3] > 0   ? format("대기 {:.1f}초", g.cd[3])
                       : g.mana < 26 ? "마력 26 필요"
                                     : "지금 사용";
        text(cx, h - 270,
             format("4   이솔 부활   ·   {}   ·   남은 시간 {:.1f}초", state, max(0.f, 7 - f.rescue)), 19,
             warn, .5f, bold);
    }
    for (int j = 0; j < 2; ++j) {
        float left = cx + 265 + j * 108.f;
        float cd = j ? f.shieldCD : f.provoke;
        float active = j ? f.brace : f.forced;
        bool prompt = r.lance() && (j ? (f.locked == 0 && r.wind <= C::guardTime) : (f.locked > 0));
        bool locked = r.binds() || r.stun > 0;
        unsigned c = locked ? 0x91a1ae : active > 0 ? mint : prompt && cd <= 0 ? amber : ice;
        rect(left, h - 103, 100, 73, hot(left, h - 103, 100, 73) ? 0x1f4662 : ink, 237, 5);
        box(left, h - 103, 100, 73, c, prompt ? 2 : 1);
        text(left + 50, h - 96, j ? "F   반사" : "E   도발", 17, c, .5f, bold);
        text(left + 50, h - 65,
             locked       ? "잠김"
             : active > 0 ? format("{} {:.1f}초", j ? "방어" : "유도", active)
             : cd > 0     ? format("{:.1f}초", cd)
             : prompt     ? "지금"
                          : "준비",
             16, c, .5f, bold);
    }
}
