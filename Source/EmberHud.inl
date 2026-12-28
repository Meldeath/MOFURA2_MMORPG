void heartHud() {
    auto &r = g.trek;
    auto &a = r.heart;
    using H = upland::Heart;
    float cx = w * .5f;
    float gap = dist(g.hero.p, upland::altar);
    string tier = a.heroic ? "영웅" : "일반";
    if (r.log.heldForts()) {
        rect(37, 204, 289, 128, ink, 217, 6);
        text(53, 214, format("해상 거점 지원     {} / 3", r.log.heldForts()), 17, gold, 0, bold);
        for (int i = 0; i < 3; ++i) {
            bool spent = i == 2 && a.active && a.revived;
            text(54, 244 + 25 * i, spent ? "자동 부활 사용 완료" : upland::aids[i], 16,
                 r.log.vanguard[i] && !spent ? ice : 0x8994ac);
        }
    }
    if (!a.active) {
        if (a.finish > 0) {
            rect(cx - 275, 48, 550, 129, ink, 234, 6);
            text(cx, 64, "적월의 심장   ·   토벌 성공", 26, gold, .5f, bold);
            ornament(cx, 108, 152);
            text(
                cx, 127,
                format("{}    {:.2f}초      최단 {:.2f}초", tier, a.elapsed, r.log.bestMs[a.heroic] / 1000.f),
                19, ice, .5f, bold);
        } else if (upland::atAltar(g.hero.p) && r.notice <= 0) {
            rect(cx - 280, h - 250, 560, 108, ink, 225, 7);
            text(cx, h - 235,
                 format("적월의 심장     ·     {}      {}", tier,
                        r.log.bestMs[a.heroic] ? format("최단 {:.2f}초", r.log.bestMs[a.heroic] / 1000.f)
                                               : "첫 도전"),
                 21, gold, .5f, bold);
            text(cx, h - 197,
                 g.glide           ? "Ctrl   착지 후 도전"
                 : g.riding        ? "R   탈것에서 내리기"
                 : r.log.bestMs[0] ? "F   토벌 시작      3   난이도 변경"
                                   : "F   토벌 시작      ·      첫 격파 시 비행 가속 대기시간 1초 단축",
                 17, ice, .5f, bold);
        }
        return;
    }
    rect(cx - 322, 19, 644, 129, ink, 230, 8);
    text(cx - 297, 34, format("{}   /   {}단계", tier, a.phase + 1), 17, ice, 0, bold);
    text(cx, 27, "적월의 심장", 26, gold, .5f, bold);
    text(cx + 295, 34, format("남은 시간  {:.1f}초", max(0.f, a.limit() - a.elapsed)), 17, white, 1, bold);
    bool shield = a.cast == H::Seal, ready = shield && dist(g.hero.p, a.rune) <= 3.6f;
    bar(cx - 296, 69, 592, 16, a.hp / a.life(), shield ? 0x83fff4 : 0xff8a55, shield ? 0x0fb6c2 : 0xca2545);
    for (int j = 1; j < 3; j++)
        line(cx - 296 + 592 * j / 3.f, 67, cx - 296 + 592 * j / 3.f, 87, ink, 3, 255);
    text(cx - 296, 99, format("체력  {:.0f} / {:.0f}", a.hp, a.life()), 16, white, 0, bold);
    text(cx + 296, 99, format("중심까지  {:.1f} m", gap), 16, gap > 21 ? 0xff7a54 : pale, 1, bold);
    text(cx, 95, format("{}    {:.1f}초", a.label(), max(0.f, a.remain)), 19, shield ? ice : gold, .5f, bold);
    bar(cx - 296, 131, 592, 4, a.fraction(), ice, 0x46b9d7);
    bool danger = a.exposed(g.hero.p);
    string tip = shield               ? (ready ? "F     봉인 해제"
                                               : format("푸른 결정까지 {:.1f} m   ·   근처에서 F    /    남은 봉인 {}",
                                                        dist(g.hero.p, a.rune), a.seals))
                 : a.cast == H::Rest  ? "공격 기회   ·   1 기본 공격   /   2 강공격"
                 : a.cast == H::Halo  ? "중심에서 9 m 이내로 이동"
                 : a.cast == H::Surge ? "중심에서 12 m 밖으로 이동"
                 : a.cast == H::Beams ? "십자 광선 사이로 이동"
                                      : "붉은 원에서 벗어나세요";
    if (gap >= 22 && !shield)
        tip = "제단 가장자리   ·   중앙으로 복귀하세요";
    rect(cx - 252, 150, 504, 39, ink, 210, 6);
    text(cx, 157, tip, 18, danger ? 0xff9274 : shield ? ice : gold, .5f, bold);
    if (shield) {
        float angle = remainderf(heading(a.rune - g.hero.p) - g.yaw, tau);
        float x = cx + 166 * sin(angle), y = h * .635f - 104 * cos(angle);
        if (!ready) {
            circle(x, y, 21, ink, 217, 0);
            rangeArrow(x, y, angle, 13);
            auto pos = view.scene.project(a.rune + V{0, 5.f, 0}, w, h);
            if (pos.x > 120 && pos.x < w - 120 && pos.y > 230 && pos.y < h - 140) {
                diamond(pos.x, pos.y, 13, ink);
                diamond(pos.x, pos.y, 9, ice);
            }
        }
    }
    if (a.flash > 0 && a.damage > 0) {
        auto pos = view.scene.project(upland::altar + V{0, 5.f, 0}, w, h);
        if (pos.x > 130 && pos.x < w - 130 && pos.y > 208 && pos.y < h - 110)
            text(pos.x + 63, pos.y - 41 * (1 - a.flash / .32f), format("{}", a.damage), 29, gold, .5f, bold);
    }
    if (r.notice <= 0 && danger) {
        rect(cx - 155, h - 190, 310, 46, ink, 227, 6);
        text(cx, h - 180, g.dodge > 0 ? "위험 범위에서 이탈" : "위험   ·   Q  회피", 19, 0xff9873, .5f, bold);
    }
}