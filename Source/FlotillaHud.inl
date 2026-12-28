void fleetHud() {
    using namespace upland;
    auto &r = g.trek;
    auto &s = r.fleet;
    auto &log = r.log;
    float cx = w * .5f, cy = h * .5f;
    V p = g.hero.p;
    unsigned red = 0xff8669, mint = 0x78ffd7;
    int enemy = s.enemies(), lock = s.target(p), port = fortNear(p, 185);
    float gap = dist(p, s.tender), left = channelLength() - s.sailed;
    if (r.help) {
        rect(0, 0, w, h, 0x030b19, 145);
        panel(cx - 380, cy - 314, 760, 628);
        text(cx, cy - 284, "적월 내해    /    항해 수첩", 29, gold, .5f, bold);
        ornament(cx, cy - 222, 249);
        int n = 0;
        auto row = [&](string keys, string desc) {
            float y = cy - 197 + 36 * n++;
            text(cx - 329, y, keys, 18, ice, 0, bold);
            text(cx - 94, y, desc, 18, pale);
        };
        row("F", "잔화 포대 앞에서 보급선 호위 시작");
        row("W S    /    A D", "전진 · 후진   /   좌우 조타   ·   자동 추종 해제");
        row("Shift    /    Space", "전속 항해   /   감속");
        row("V", "보급선 자동 추종   ·   110 m 이탈 시 선단 대기");
        row("우클릭 드래그    /    R", "시점 회전   /   정면 보기    ·    휠로 거리 조절");
        row("1 또는 좌클릭    /    2", "가까운 적부터 연사   /   104 m 내 모든 함선 포격");
        row("Q", "2.2초간 보급선 보호   ·   적 포격 직전에 사용");
        row("3   /   7 m 이내 접근", "35 m 이내 상자 인양   /   근접 자동 인양");
        row("4", "보급선 내구도 26 회복   ·   대기시간 26초");
        row("E    /    L", "하선   /   깊은 바다에서 승선   ·   호위 중 하선 불가");
        row("Esc → B", "작전 중단 후 마지막 거점 귀환");
        row("첫 수송 성공", "거점 전투 회복 대기시간 9초 → 7초");
        if (button(cx - 172, cy + 222, 344, 54, "H   항해 계속", false, true))
            r.help = false;
        return;
    }
    // Bow-up radar. Shore and channel marks use the same scale as moving contacts.
    float x = w - 145, y = 145;
    circle(x, y, 111, ink, 225);
    V front = dir(g.yaw), right = dir(g.yaw + pi * .5f);
    float ratio = s.active ? .76f : .35f;
    for (int i = -15; i <= 15; i++)
        for (int j = -15; j <= 15; j++) {
            if (i * i + j * j > 225)
                continue;
            V q = p + right * (i * 6.52f / ratio) + front * (j * 6.52f / ratio);
            if (g.continent.height(q.x, q.z) > -1)
                rect(x + 6.52f * i - 3.3f, y - 6.52f * j - 3.3f, 6.61f, 6.61f, 0x809468, 183);
        }
    for (int n = 1; n <= 2; n++)
        circle(x, y, 49 * n, ice, 72, 1);
    circle(x, y, 107, brass, 231, 1.5f);
    auto contact = [&](V point, unsigned shade, float rad, bool edge = false) {
        V v = flat(point - p) * ratio;
        if (v.length() > 96) {
            if (!edge)
                return;
            v = v.unit() * 96;
        }
        float a = x + dot(v, right), b = y - dot(v, front);
        diamond(a, b, rad + 1.8f, ink);
        diamond(a, b, rad, shade);
    };
    if (gap < 500 || s.active) {
        for (int i = 1; i <= lastBuoy; i++)
            for (float k = 0; k < 1; k += .05f)
                contact(mix(channel[i - 1], channel[i], k), ice, 1.64f);
        contact(s.tender, gold, 7, true);
    }
    if (log.marked && !s.active)
        contact(log.pin, mint, 6, true);
    for (auto &e : s.foes)
        if (e.hp > 0)
            contact(e.p, red, e.flagship ? 8.f : 5.f, true);
    rangeArrow(x, y, s.course - g.yaw, 10);
    text(x - 95 * sin(g.yaw), y - 95 * cos(g.yaw) - 10, "N", 15, white, .5f, bold);
    rect(x - 100, y + 121, 200, 35, ink, 206, 8);
    text(x, y + 126, format("{}   ·   {:.0f} m/s", s.follow ? "자동 추종" : "직접 조타", abs(s.throttle)), 17,
         ice, .5f, bold);
    if (log.failed || log.blocked)
        text(40, 207, "저장 불가   ·   기존 파일 보존", 17, red, 0, bold);
    if (!s.active && !s.finished()) {
        panel(32, 31, 316, 149);
        text(57, 49, "적월 내해   /   자유 항해", 23, gold, 0, bold);
        text(57, 93, port >= 0 ? format("E    {} 상륙", fortNames[port]) : "E    수면에 내리기", 18, white, 0,
             bold);
        text(57, 130,
             log.marked ? format("표식 거리    {:.0f} m", dist(p, log.pin))
                        : "M   세계 지도     H   항해 수첩",
             17, ice);
        if (gap < 92) {
            rect(cx - 285, 38, 570, 129, ink, 230, 9);
            text(cx, 53, "내해 호위전", 27, gold, .5f, bold);
            text(cx, 95,
                 format("잔화 포대    →    해류 수문    →    황혼 용광로     {:.2f} km", left * .001f), 18,
                 white, .5f);
            text(cx, 130,
                 log.fleetMs
                     ? format("최단 {:.2f}초     최고 내구도 {}%", log.fleetMs * .001f, log.fleetCargo)
                     : "첫 완주 보상    ·    거점전 회복 대기시간 2초 단축",
                 17, ice, .5f, bold);
        }
        rect(cx - 387, h - 116, 774, 83, ink, 224, 8);
        text(cx, h - 105, "F    보급선 호위 시작     ·     출항지로 이동", 22, gold, .5f, bold);
        text(cx, h - 67,
             "W S    전후진       A D    조타       Shift    전속       Space    감속       우클릭    시점",
             17, pale, .5f);
    } else {
        panel(32, 31, 316, 162);
        text(56, 48, s.plating ? format("보급선   +{}", s.plating) : "보급선", 22, gold, 0, bold);
        text(322, 50, format("{:.0f} %", s.cargo), 21, s.cargo < 36 ? red : mint, 1, bold);
        bar(56, 88, 266, 11, s.cargo * .01f, s.cargo < 36 ? red : mint, 0x188f9a);
        text(56, 113, format("선간 거리   {:.0f} m      격침   {} 척", gap, s.sunk), 17, white, 0, bold);
        text(56, 148, format("경과   {:.1f}초       남은 거리   {:.0f} m", s.elapsed, left), 16, pale);
    }
    if (s.active) {
        rect(34, 201, 312, 38, ink, 219, 6);
        text(56, 208, format("인양   {} / 10       추가 방어   {}", s.recovered, s.plating), 17, mint, 0,
             bold);
        int n = s.supplyTarget(p);
        if (n >= 0 && !enemy) {
            V q = supplyCrate(n);
            float distance = dist(q, p);
            unsigned hue = distance <= 35 ? mint : pale;
            contact(q, mint, 6, true);
            float angle = heading(q - p) - g.yaw;
            rect(cx - 207, h - 187, 414, 48, ink, 222, 7);
            rangeArrow(cx - 175, h - 164, angle, 12);
            text(cx + 15, h - 177,
                 distance <= 35 ? "3    지금 인양    ·    보급선 추가 방어 +4"
                                : format("장갑판   {:.0f} m     ·     35 m 이내에서 3", distance),
                 18, hue, .5f, bold);
        }
    }
    if (s.finished()) {
        panel(cx - 304, 47, 608, 233);
        text(cx, 69, s.won ? format("수송 성공     /     {} 등급", s.grade()) : "보급선 침몰", 29,
             s.won ? gold : red, .5f, bold);
        ornament(cx, 123, 184);
        text(cx, 140,
             format("격침   {} 척       포격 차단   {} 회       {:.2f}초", s.sunk, s.blocks, s.elapsed), 19,
             white, .5f);
        text(cx, 181,
             s.won ? "보급로 확보    ·    거점전 회복 대기시간 2초 단축"
                   : "적의 일제 사격 2초 전에 Q를 눌러 차단하세요",
             18, ice, .5f, bold);
        text(cx, 225, s.won ? "E   황혼 용광로 상륙        F   다시 호위" : "F   다시 호위        E   하선",
             20, gold, .5f, bold);
        return;
    }
    if (s.active) {
        if (!enemy) {
            rect(cx - 265, 33, 530, 106, ink, 227, 8);
            text(cx, 45,
                 s.stage == 4 ? "황혼 용광로로 입항" : format("다음 해역    /    {}", straits[s.stage]), 23,
                 gold, .5f, bold);
            float d = channelLength();
            line(cx - 229, 97, cx + 229, 97, 0x486474, 3);
            line(cx - 229, 97, cx - 229 + 458 * s.sailed / d, 97, ice, 3);
            for (int i = 0; i < 4; i++) {
                float a = cx - 229 + 458 * channelLength(blockades[i]) / d;
                diamond(a, 97, 7, i < s.stage ? ice : i == s.stage ? gold : brass);
            }
            circle(cx - 229 + 458 * s.sailed / d, 97, 4, white, 255);
            text(cx, 108, "잔화 포대                       해류 수문                       황혼 용광로", 15,
                 pale, .5f);
        } else {
            bool safe = s.shield >= s.alarm;
            unsigned shade = safe ? mint : s.alarm < 2 ? red : gold;
            rect(cx - 227, 28, 454, 89, ink, 226, 7);
            text(cx, 36, format("{}    /    {} 척 남음", straits[s.stage], enemy), 21, gold, .5f, bold);
            text(cx, 70,
                 format("일제 사격  {:.1f}초      {} ", s.alarm,
                        safe ? "방벽 전개" : format("예상 피해  {}%    Q  방벽", s.incoming())),
                 19, shade, .5f, bold);
            bar(cx - 207, 106, 414, 4, sat(s.alarm / 3.95f), shade, shade);
            for (int j = 0; j < int(s.foes.size()); j++) {
                auto &e = s.foes[j];
                if (!e.hp)
                    continue;
                auto pos = view.scene.project(e.p + V{0, e.flagship ? 23.f : 11.8f, 0}, w, h);
                if (pos.y < 45 || pos.x < 75 || pos.x > w - 75 || pos.y > h - 193 ||
                    (pos.x < 399 && pos.y < 268) || (pos.x > w - 303 && pos.y < 320))
                    continue;
                if (abs(pos.x - cx) < 280)
                    pos.y = max(pos.y, 147.f);
                unsigned col = j == lock ? gold : red;
                rect(pos.x - 48, pos.y - 14, 96, 34, ink, 209, 4);
                text(pos.x, pos.y - 13, e.flagship ? "적 기함" : format("{:.0f} m", dist(p, e.p)), 15, col,
                     .5f, bold);
                bar(pos.x - 43, pos.y + 10, 86, 5, e.hp / e.life, col, 0xa33c3f);
                if (j == lock)
                    diamond(pos.x, pos.y - 23, 6, gold);
            }
        }
        if (s.waiting || gap > 72 || (enemy && lock < 0)) {
            float angle = heading(s.tender - p) - g.yaw;
            rect(cx - 213, 212, 426, 49, ink, 231, 7);
            rangeArrow(cx - 181, 236, angle, 12);
            text(cx + 15, 223,
                 s.waiting ? "보급선 대기 중    ·    V 추종으로 복귀"
                           : "보급선에 접근하세요    ·    V 자동 추종",
                 18, red, .5f, bold);
        }
        for (int i = 0; i < 4; i++) {
            float val = i == 0 ? s.gun : i == 1 ? s.salvo : i == 2 ? s.ward : s.repair;
            unsigned col = i == 2 ? ice : i == 3 ? mint : gold;
            const char *label[] = {"1    연사", "2    일제 포격", "Q    방벽", "4    긴급 수리"};
            float ax = cx - 321 + i * 162;
            rect(ax, h - 123, 156, 61, ink, 227, 6);
            text(ax + 78, h - 117, label[i], 18, col, .5f, bold);
            text(ax + 78, h - 91,
                 val > 0 && i != 0 ? format("{:.1f}초", val)
                 : i == 0          ? "길게 누르기"
                 : i == 1          ? "범위 104 m"
                 : i == 2          ? (s.shield > 0 ? "방어 중" : "2.2초 보호")
                                   : "내구도 +26",
                 15, pale, .5f);
        }
        rect(cx - 321, h - 56, 642, 33, ink, 202, 7);
        text(cx, h - 52, "W A S D    직접 조타       V    추종 전환       R    정면 보기       H    수첩", 16,
             white, .5f);
    }
    if (r.notice > 0 && !(s.active && s.supplyTarget(p) >= 0 && !enemy)) {
        rect(cx - 253, h - 185, 506, 44, ink, 222, 5);
        text(cx, h - 177, r.info, 18, ice, .5f, bold);
    }
}
