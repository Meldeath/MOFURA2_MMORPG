void siegeHud() {
    using namespace upland;
    auto &r = g.trek;
    auto &s = r.siege;
    float cx = w * .5f;
    int n = (s.active || s.finish > 0) ? s.site : fortFloor(g.hero.p);
    if (n < 0)
        return;
    auto &log = r.log;
    int best = log.vanguard[n];
    if (!s.active) {
        if (s.finish > 0) {
            rect(cx - 260, 38, 520, 157, ink, 235, 8);
            text(cx, 54, format("{}   ·   제압 완료", fortNames[n]), 26, gold, .5f, bold);
            text(cx, 100,
                 format("{:.2f}초    /    최단 {:.2f}초     ·     거점 {} / 3", s.elapsed, best * .001f,
                        log.heldForts()),
                 18, ice, .5f, bold);
            text(cx, 143,
                 log.heldForts() == 3 ? "다음 목적지   ·   적월의 심장    M → B"
                                      : "다음 거점에 표식을 놓았습니다    M → N",
                 17, pale, .5f, bold);
        } else if (!r.notice) {
            rect(cx - 299, h - 274, 598, 141, ink, 229, 8);
            text(cx, h - 260,
                 format("{}    ·    {}", fortNames[n],
                        best ? format("최단 {:.2f}초", best * .001f) : "미점령"),
                 23, gold, .5f, bold);
            text(cx, h - 219, format("{}    /    제한 {:.0f}초", fortOrders[n], deadlines[n]), 18, white, .5f,
                 bold);
            text(cx, h - 179,
                 g.riding  ? "R    탈것에서 내리기"
                 : g.glide ? "Ctrl   내려서 도전"
                           : format("F   {}     ·     {}", best ? "재도전" : "작전 시작", aids[n]),
                 17, ice, .5f, bold);
        }
        return;
    }
    rect(cx - 320, 21, 640, 117, ink, 229, 7);
    text(cx - 299, 41,
         n == 2 ? format("공세   {} / 3", s.wave + 1)
                : format("{}   {} / {}", n ? "반사" : "파괴", s.progress, s.goal()),
         18, ice, 0, bold);
    text(cx, 34, fortNames[n], 26, gold, .5f, bold);
    text(cx + 299, 41, format("남은 시간   {:.1f}초", deadlines[n] - s.elapsed), 17, white, 1, bold);
    string tip;
    unsigned tint = 0xffc673;
    float ratio = s.fraction();
    if (n == 0) {
        tip = format("착탄 {:.1f}초     ·     원 밖으로 이동하며 포탑 공격", s.wind);
        if (dist(g.hero.p, s.strike) < 6.4f)
            tint = 0xff7755;
    } else if (n == 1) {
        bool inside = dist(g.hero.p, s.pad()) <= 4.2f;
        if (s.lock > 0) {
            tip = format("반사 대기   {:.1f}초", s.lock);
            tint = 0xff7554;
        } else if (!inside)
            tip = format("빛나는 원으로 이동    ·    {:.1f} m    /    {:.1f}초", dist(g.hero.p, s.pad()),
                         s.wind);
        else if (s.blue()) {
            tip = "지금   F   반사";
            tint = ice;
        } else
            tip = format("푸른 신호를 기다리세요    ·    {:.1f}초 후 F", max(0.f, s.wind - .68f));
        if (inside && s.blue() && r.notice <= 0) {
            rect(cx - 143, h - 210, 286, 57, ink, 234, 7);
            text(cx, h - 197, "F     반사", 23, ice, .5f, bold);
        }
    } else {
        ratio = s.hull / 3.f;
        tip = format("용광로 내구도   {} / 3      ·      폭뢰 {}기 요격", s.hull, s.progress);
        if (s.hull == 1)
            tint = 0xff7456;
    }
    bar(cx - 298, 76, 596, 9, ratio, tint, n == 2 ? 0xb77e41 : 0xd36a56);
    text(cx, 96, tip, 19, tint, .5f, bold);
    auto pointer = [&](V p, float height, int hp, bool current) {
        auto pos = view.scene.project(p + V{0, height, 0}, w, h);
        if (pos.x > 96 && pos.x < w - 130 && pos.y > 159 && pos.y < h - 139) {
            if (hp > 0) {
                rect(pos.x - 45, pos.y - 12, 90, 31, ink, 227, 5);
                text(pos.x, pos.y - 10, format("{}", hp), 16, current ? gold : pale, .5f, bold);
                bar(pos.x - 42, pos.y + 12, 84, 4, float(hp) / (n == 0 ? 875 : 190 + 36 * s.wave), 0xff8c67,
                    0x94203c);
            }
            if (current) {
                diamond(pos.x, pos.y - 25, 11, ink);
                diamond(pos.x, pos.y - 25, 8, n == 1 ? ice : gold);
            }
        } else if (current) {
            float angle = remainderf(heading(p - g.hero.p) - g.yaw, tau);
            float x = cx + sin(angle) * 206, y = h * .56f - 126 * cos(angle);
            circle(x, y, 21, ink, 211, 0);
            rangeArrow(x, y, angle, 13);
        }
    };
    if (n == 1)
        pointer(s.pad(), 3.4f, 0, true);
    else
        for (int j = 0; j < 3; j++)
            if (s.units[j].hp > 0)
                pointer(s.units[j].p, n == 0 ? 6.9f : 4.f, s.units[j].hp, j == s.target);
    if (dist(g.hero.p, forts[n]) > 23)
        text(cx, 158, "거점 경계   ·   안쪽으로 복귀하세요", 19, gold, .5f, bold);
    if (s.flash > 0 && s.damage) {
        auto pos = view.scene.project(r.aim, w, h);
        if (pos.x > 80 && pos.x < w - 110 && pos.y > 226 && pos.y < h - 138)
            text(pos.x + 59, pos.y - 32 * (1 - s.flash / .28f), format("{}", s.damage), 23, gold, .5f, bold);
    }
}