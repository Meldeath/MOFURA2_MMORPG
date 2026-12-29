#include "EmberHud.inl"
#include "VanguardHud.inl"
#include "FlotillaHud.inl"
void openRange() {
    if (mode == Mode::Game && (g.rest > 0 || !g.grounded || g.glide || g.riding)) {
        g.say("전투 종료 후 지상에서 탈것을 내려 이동하세요");
        return;
    }
    blockClick = true;
    g.openRange(g.testing ? fs::path{} : fs::path("Saved/Highlands.json"));
}
void closeRange() {
    g.leaveRange();
    blockClick = true;
    view.boom = -1;
}
void rangeArrow(float x, float y, float dir, float size) {
    auto radial = [&](float angle, float length) {
        return pt(x + size * length * sin(angle), y - size * length * cos(angle));
    };
    for (float s : {-1.f, 1.f})
        d->AddTriangleFilled(radial(dir, 1.18f), radial(dir + 2.37f * s, .98f), radial(dir + pi, .27f),
                             color(s > 0 ? 0xffe3a1 : 0xffffff));
}
void drawRangeMap() {
    auto &r = g.trek;
    auto &l = r.log;
    auto &landscape = g.continent;
    float x = w * .5f - 597, y = h * .5f - 381, side = 762, cx = x + side * .5f, cy = y + side * .5f,
          b = x + 791;
    auto &io = ImGui::GetIO();
    float scale = side * r.mapZoom / 8192;
    auto worldPoint = [&](float xx, float yy) {
        return landscape.ground(r.mapCenter.x + (xx - cx) / scale, r.mapCenter.z - (yy - cy) / scale);
    };
    bool inside = hot(x, y, side, side) && (r.mapZoom >= 1 || abs(my - cy) < side * .25f);
    if (inside) {
        V before = worldPoint(mx, my);
        if (io.MouseWheel != 0) {
            if (r.mapZoom <= 1 && io.MouseWheel < 0)
                r.showWorld();
            else
                r.mapZoom = clamp(r.mapZoom * powf(1.32f, io.MouseWheel), 1.f, 10.f);
            scale = side * r.mapZoom / 8192;
            r.mapCenter += flat(before - worldPoint(mx, my));
        }
        if (ImGui::IsMouseDragging(1))
            r.mapCenter += V{-io.MouseDelta.x / (scale * u), 0, io.MouseDelta.y / (scale * u)};
    }
    float limit = 4096 - 4096 / r.mapZoom;
    bool world = r.mapZoom < 1;
    if (world)
        r.mapCenter = {4096, 0, 0};
    else {
        r.mapCenter.x = clamp(r.mapCenter.x, -limit, 8192 + limit);
        r.mapCenter.z = clamp(r.mapCenter.z, -limit, limit);
    }
    int sheet = upland::plate(world ? g.hero.p : r.mapCenter);
    int here = upland::plate(g.hero.p);
    int seen = l.total(-1, world ? -1 : sheet);
    int goal = world ? upland::count : upland::plateSites;
    auto px = [&](V a) { return cx + (a.x - r.mapCenter.x) * scale; };
    auto py = [&](V a) { return cy - (a.z - r.mapCenter.z) * scale; };
    rect(0, 0, w, h, 0x020916, 176);
    panel(x - 8, y - 8, side + 16, side + 16);
    panel(b, y - 8, 404, side + 16);
    d->PushClipRect(pt(x, y), pt(x + side, y + side), true);
    constexpr int n = 190;
    float step = side / n;
    auto shade = [&](V a) {
        int i = int((a.x + 4096) / 4), j = int((a.z + 4096) / 4);
        float alt = landscape.h(i, j);
        auto &cell = landscape.at(i, j);
        V c = rgb(upland::tint[cell.zone]);
        if (alt > 0) {
            auto normal = landscape.normal(i, j);
            c = mix(c, rgb(0xabcdef), .076f);
            c = mix(c, rgb(cell.zone >= 9 ? 0x513b59 : 0xefffff), smooth((alt - 412) / 502));
            float ridge = dot(normal, V{-.54f, .61f, .57f});
            c = c * (.56f + .47f * ridge);
            if (fmodf(alt, 69.f) < 5)
                c = c * .87f;
            if (cell.path > 15)
                c = mix(c, rgb(0xf7cd80), .67f);
            if (alt < 8)
                c = rgb(0xeace95);
        } else
            c = mix(rgb(0x308d9a), rgb(0x102d4a), smooth(-alt / 56));
        return IM_COL32(int(sat(c.x) * 255), int(sat(c.y) * 255), int(sat(c.z) * 255), 255);
    };
    array<ImU32, n + 1> last{}, row{};
    for (int j = 0; j <= n; ++j) {
        for (int i = 0; i <= n; ++i)
            row[i] = shade(worldPoint(x + i * step, y + j * step));
        if (j)
            for (int i = 0; i < n; ++i)
                d->AddRectFilledMultiColor(pt(x + i * step, y + (j - 1) * step),
                                           pt(x + (i + 1) * step, y + j * step), last[i], last[i + 1],
                                           row[i + 1], row[i]);
        last = row;
    }
    for (int k = -4; k <= 12; k++) {
        float a = px({k * 1000.f, 0, 0}), q = py({0, 0, k * 1000.f});
        line(a, y, a, y + side, white, .8f, 47);
        if (k <= 4)
            line(x, q, x + side, q, white, .8f, 47);
    }
    if (world) {
        for (float y0 : {y, y + side * .75f})
            rect(x, y0, side, side * .25f, ink, 205);
        for (int i = 0; i < 2; ++i) {
            float ax = x + side * (.25f + i * .5f);
            text(ax, y + 91, upland::continents[i], 30, i ? 0xffb182 : ice, .5f, bold);
            text(ax, y + 139, format("탐험 지점   {} / 90", l.total(-1, i)), 17, pale, .5f, bold);
        }
        text(cx, y + 610, "노을 해협", 24, gold, .5f, bold);
        text(cx, y + 657, "G   해협 비행     ·     8개의 고리를 통과해 반대편 해안까지 비행하세요", 17, pale,
             .5f, bold);
        text(cx, y + 698, "지도를 확대하면 모든 탐험 지점을 볼 수 있습니다", 16, ice, .5f, bold);
    }
    for (int i = 0; i < upland::gates; ++i) {
        V a = upland::arch(i);
        if (i)
            line(px(upland::arch(i - 1)), py(a), px(a), py(a), gold, 1.8f, 210);
        circle(px(a), py(a), world ? 2.4f : 4.f, gold, 240, 1.4f);
    }
    if (!world && sheet)
        for (int k = 1; k <= upland::lastBuoy; k++) {
            V a = upland::channel[k - 1], q = upland::channel[k];
            line(px(a), py(a), px(q), py(q), ice, 2.2f, 219);
            circle(px(q), py(q), 2.6f, ice, 234, 0);
        }
    int hoverSite = -1;
    float radius = 14;
    for (int j = 0; j < upland::count; j++) {
        auto &s = landscape.sites[j];
        float a = px(s.p), q = py(s.p);
        int type = s.type;
        if (world && type != 0)
            continue;
        float range = hypotf(mx - a, my - q);
        if (inside && range < radius) {
            radius = range;
            hoverSite = j;
        }
        bool found = l.found[j];
        unsigned col = found && type > 1 ? 0x9aaca1 : upland::marks[type];
        if (type < 2) {
            float v = world ? 7.f : type ? 9.f : 12.f;
            diamond(a, q, v + 2, ink);
            diamond(a, q, v, col);
            if (!found)
                diamond(a, q, v - 3, ink);
            else
                diamond(a, q, 3, white);
        } else {
            circle(a, q, 7, ink, 231, 0);
            circle(a, q, 4.6f, col, 252, found ? 1.4f : 0.f);
        }
        if (r.selected == j)
            circle(a, q, 17, gold, 255, 2.5f);
    }
    for (int j = 0; !world && j < 18; ++j) {
        auto &s = landscape.sites[10 * j];
        float a = px(s.p), q = py(s.p) - 36;
        rect(a - 53, q, 106, 25, ink, 199, 3);
        text(a, q + 1, upland::regions[j], 16, white, .5f, bold);
    }
    for (int n = 0; n < 3; n++) {
        auto base = upland::forts[n];
        float qx = px(base), qy = py(base);
        bool over = inside && hypotf(mx - qx, my - qy) < (world ? 10.f : 17.f);
        if (over)
            hoverSite = upland::fortCode(n);
        unsigned c = l.vanguard[n] ? ice : upland::banners[n];
        diamond(qx, qy, world ? 9 : 15, ink);
        diamond(qx, qy, world ? 7 : 12, c);
        diamond(qx, qy, world ? 3 : 7, ink);
        if (l.vanguard[n])
            diamond(qx, qy, 4, white);
        if (over || r.selected == upland::fortCode(n))
            circle(qx, qy, 21, gold, 230, 2);
        if (r.mapZoom > 1.3f) {
            rect(qx - 65, qy - 47, 130, 24, ink, 222, 4);
            text(qx, qy - 46, upland::fortNames[n], 16, c, .5f, bold);
        }
    }
    float ax = px(upland::altar), ay = py(upland::altar);
    bool overHeart = inside && hypotf(mx - ax, my - ay) < 20;
    if (overHeart)
        hoverSite = upland::focusBoss;
    circle(ax, ay, 17, ink, 245, 0);
    circle(ax, ay, 15, l.bestMs[0] ? ice : 0xff8157, 255, 2);
    diamond(ax, ay, 10, gold);
    diamond(ax, ay, 5, 0xe34246);
    if (!world) {
        rect(ax - 68, ay - 48, 136, 26, ink, 227, 4);
        text(ax, ay - 46, "적월의 심장", 16, gold, .5f, bold);
    }
    if (r.selected == upland::focusBoss || overHeart)
        circle(ax, ay, 22, gold, 255, 2);
    if (l.marked) {
        circle(px(l.pin), py(l.pin), 17, gold, 255, 2);
        diamond(px(l.pin), py(l.pin), 6, gold);
    }
    circle(px(g.hero.p), py(g.hero.p), 12, 0x153756, 230, 0);
    rangeArrow(px(g.hero.p), py(g.hero.p), g.yaw, 11);
    rect(x + 12, y + 12, 140, 32, ink, 198, 4);
    text(x + 82, y + 16, format("N    북   ·   {:.1f} 배", r.mapZoom), 16, white, .5f, bold);
    float metres = r.mapZoom < 2 ? 1000 : r.mapZoom < 5 ? 500 : 100;
    float span = metres * scale;
    rect(x + 10, y + side - 58, span + 36, 48, ink, 209, 5);
    text(x + 28 + span / 2, y + side - 56, format("{:.0f} m", metres), 15, white, .5f, bold);
    line(x + 28, y + side - 26, x + 28 + span, y + side - 26, gold, 2);
    if (hoverSite >= 0) {
        const auto &s = landscape.sites[hoverSite];
        float ax = clamp(mx + 15, x + 6, x + side - 229.f), ay = clamp(my + 15, y + 6, y + side - 49);
        rect(ax, ay, 221, 38, ink, 246, 4);
        text(ax + 110, ay + 6, format("{}   ·   {:.0f} m", upland::kind[s.type], dist(s.p, g.hero.p)), 17,
             gold, .5f, bold);
    }
    d->PopClipRect();
    if (inside && clicked) {
        r.selected = hoverSite;
        if (upland::fortIndex(hoverSite) >= 0)
            r.focusFort(upland::fortIndex(hoverSite));
        else if (hoverSite == upland::focusBoss)
            r.focusHeart();
        else if (hoverSite < 0) {
            V marker = worldPoint(mx, my);
            if (abs(marker.z) <= 4096 && marker.x >= -4096 && marker.x <= 12288)
                g.markRange(marker);
        }
    }
    text(b + 32, y + 23,
         world   ? "W O R L D    /    A T L A S"
         : sheet ? "R E D    /    M O O N"
                 : "W I N D    /    A T L A S",
         17, gold, 0, serif);
    text(b + 29, y + 54, world ? "세계 지도" : upland::continents[sheet], 35, white, 0, bold);
    text(b + 372, y + 66, format("{} / {}", seen, goal), 20, ice, 1, bold);
    bar(b + 32, y + 111, 338, 7, float(seen) / goal, ice, 0x31b6cf);
    for (int i = 0; i < 5; i++) {
        float q = y + 141 + i * 38;
        diamond(b + 40, q + 13, 7, upland::marks[i]);
        text(b + 60, q, upland::kind[i], 18, pale, 0, bold);
        text(b + 369, q,
             format("{} / {}", l.total(i, world ? -1 : sheet),
                    (world ? 2 : 1) * (i == 0   ? 9
                                       : i == 2 ? 27
                                                : 18)),
             18, pale, 1, bold);
    }
    line(b + 30, y + 347, b + 374, y + 347, brass);
    int k = r.selected;
    bool ready = k >= 0 && landscape.sites[k].type < 2 && l.found[k];
    bool boss = k == upland::focusBoss;
    int fort = upland::fortIndex(k);
    bool raid = fort >= 0;
    V anchor = k >= 0 ? landscape.sites[k].p : l.marked ? l.pin : g.hero.p;
    text(b + 31, y + 365,
         raid    ? format("{}   ·   {}", upland::fortNames[fort],
                       l.vanguard[fort] ? format("최단 {:.2f}초", l.vanguard[fort] * .001f) : "미점령")
         : boss  ? "적월의 심장    ·    필드 보스"
         : k < 0 ? (l.marked ? "내 표식" : "현재 위치")
                 : format("{}  ·  {}", upland::regions[landscape.sites[k].region],
                          upland::kind[landscape.sites[k].type]),
         21, gold, 0, bold);
    text(b + 31, y + 403,
         raid   ? format("보스전 지원   ·   {}", upland::aids[fort])
         : boss ? (l.bestMs[1]   ? "두 난이도 완료    ·    비행 가속과 회피 강화"
                   : l.bestMs[0] ? "영웅 첫 격파    ·    회피 대기시간 단축"
                                 : "첫 격파    ·    비행 가속 대기시간 1초 단축")
                : format("거리 {:.0f} m     해발 {:.0f} m", dist(g.hero.p, anchor), anchor.y),
         17, pale);
    if (button(b + 31, y + 446, 342, 50,
               raid     ? "Enter     거점으로 이동"
               : boss   ? "Enter     적월 제단으로 이동"
               : ready  ? "Enter     빠른 이동"
               : k >= 0 ? "Enter     목적지로 지정"
                        : "지도 위를 눌러 표식 설치",
               false, k >= 0 || boss || raid) &&
        (k >= 0 || boss || raid)) {
        if (raid)
            g.goFort(fort);
        else if (boss)
            g.goHeart();
        else if (ready)
            g.rangeWarp(k);
        else {
            g.markRange(anchor);
            r.map = false;
        }
    }
    if (button(b + 31, y + 508, 166, 42, sheet ? "Tab   운해 지도" : "Tab   적월 지도"))
        r.showPlate(1 - sheet);
    if (button(b + 206, y + 508, 167, 42, world ? "R   내 대륙" : "R   세계 지도")) {
        if (world)
            r.showPlate(here);
        else
            r.showWorld();
    }
    if (button(b + 31, y + 559, 166, 43, here ? "J   운해로 이동" : "J   적월로 이동", false, true))
        g.changePlate(false);
    if (button(b + 206, y + 559, 167, 43, "G   해협 비행"))
        g.changePlate(true);
    if (boss || raid) {
        if (button(b + 31, y + 612, 166, 39, "T   표식 설치")) {
            g.markRange(raid ? upland::forts[fort] : upland::altar);
            r.map = false;
        }
    } else if (button(b + 31, y + 612, 166, 39, "B   필드 보스"))
        r.focusHeart();
    if (button(b + 206, y + 612, 167, 39,
               raid ? "N   다음 거점" : format("N   해상 거점 {}/3", l.heldForts())))
        r.cycleFort();
    if (raid)
        text(b + 32, y + 658,
             format("F   {}   ·   {:.0f} m", upland::fortOrders[fort], dist(g.hero.p, upland::forts[fort])),
             15, gold);
    else if (boss)
        text(b + 32, y + 658, format("거점 지원   {} / 3     ·     현장에서 F로 도전", l.heldForts()), 15,
             gold);
    else
        text(b + 32, y + 658, "휠  확대   ·   우클릭  이동   ·   C  내 위치   ·   Del  삭제", 14, pale);
    if (button(b + 31, y + 692, 166, 48, "L   내해 호위전", false, true))
        g.goFleet();
    if (button(b + 206, y + 692, 167, 48, "M   탐험 계속"))
        r.map = false;
}
void rangeHud() {
    auto &r = g.trek;
    auto &l = r.log;
    auto &landscape = g.continent;
    float cx = w * .5f, cy = h * .5f;
    V p = g.hero.p;
    if (r.map) {
        drawRangeMap();
        return;
    }
    if (r.fleet.aboard && !r.pause) {
        if (!r.hidden || r.help)
            fleetHud();
        return;
    }
    if (r.pause || r.help) {
        rect(0, 0, w, h, 0x030c1c, 138);
        if (r.pause) {
            panel(cx - 254, cy - 213, 508, 426);
            text(cx, cy - 178, upland::continents[upland::plate(p)], 31, gold, .5f, bold);
            ornament(cx, cy - 117, 164);
            text(cx, cy - 92,
                 format("{}   ·   탐험 지점 {} / 90", upland::regions[r.region],
                        l.total(-1, upland::plate(p))),
                 20, white, .5f, bold);
            if (button(cx - 204, cy - 30, 408, 53, "Esc    탐험 계속", false, true))
                r.pause = false;
            if (button(cx - 204, cy + 37, 408, 53, "B    마지막 거점으로 귀환"))
                g.rangeWarp(l.home);
            if (button(cx - 204, cy + 104, 408, 53, "X    저장 후 대륙 떠나기"))
                closeRange();
            if (l.failed || l.blocked)
                text(cx, cy + 166, "기록 저장 불가   ·   기존 파일은 보존됩니다", 16, 0xff9777, .5f, bold);
        } else {
            panel(cx - 387, cy - 356, 774, 712);
            text(cx, cy - 326, "두 대륙    /    탐험 안내", 27, gold, .5f, bold);
            ornament(cx, cy - 271, 257);
            int j = 0;
            auto row = [&](string key, string info) {
                float y = cy - 245 + 36 * j++;
                text(cx - 329, y, key, 18, ice, 0, bold);
                text(cx - 79, y, info, 18, pale);
            };
            row("W A S D    /    Shift", "이동   /   빠르게 이동");
            row("우클릭 드래그   /   휠", "시점 회전   /   거리 조절");
            row("R    /    V", "탈것 타기 또는 내리기   /   자동 전진");
            row("E    /    Space", "날개 펼치기 또는 접기   /   점프");
            row("비행 중 Space   /   Ctrl", "상승   /   하강");
            row("Q", "비행 가속   /   지상 회피");
            row("F", "거점 개방, 상자 열기, 상승 기류 이용");
            row("T    /    M", "가까운 미발견 지점 추적   /   지도");
            row("지도에서 Tab   /   J   /   G", "지도 전환   /   대륙 이동   /   해협 비행");
            row("지도에서 B    /    L", "필드 보스 선택   /   내해 호위전 출항지로 이동");
            row("1 또는 좌클릭   /   2", "기본 공격   /   강공격   ·   탈것에서 내려 사용");
            row("4", "수호자 전투 중 생명력 회복");
            row("F8    /    F10", "안내 표시   /   시간대 변경   ·   Shift + F10   시간 흐름");
            row("Esc", "일시 정지   ·   거점 귀환 또는 저장 후 종료");
            if (button(cx - 190, cy + 258, 380, 52, "H    탐험 계속", false, true))
                r.help = false;
        }
        return;
    }
    if (r.hidden)
        return;
    float rx = w - 145, ry = 144;
    circle(rx, ry, 112, ink, 218, 0);
    circle(rx, ry, 108, brass, 240, 1.5f);
    circle(rx, ry, 95, ice, 61);
    circle(rx, ry, 49, ice, 83);
    for (int j = 0; j < 36; ++j) {
        float a = j * tau / 36;
        line(rx + 96 * sin(a), ry - 96 * cos(a), rx + 102 * sin(a), ry - 102 * cos(a), gold, j % 9 ? 1 : 2,
             j % 9 ? 136 : 247);
    }
    text(rx, ry - 101, "N", 16, gold, .5f, bold);
    for (int i = 0; i < upland::count; ++i) {
        auto &s = landscape.sites[i];
        V delta = flat(s.p - p);
        float d = delta.length();
        if (d > 810 || (l.found[i] && s.type > 1))
            continue;
        V q = delta * .102f;
        diamond(rx + q.x, ry - q.z, s.type < 2 ? 6 : 4, upland::marks[s.type]);
    }
    if (l.marked) {
        V delta = flat(l.pin - p);
        V q = delta.unit() * min(89.f, delta.length() * .102f);
        circle(rx + q.x, ry - q.z, 9, gold, 255, 2);
    }
    if (r.siege.active) {
        auto &s = r.siege;
        V v = flat(upland::forts[s.site] - p) * 1.87f;
        circle(rx + v.x, ry - v.z, 47, gold, 208, 1.7f);
        for (int j = 0; j < 3; ++j)
            if (s.units[j].hp > 0) {
                V d = flat(s.units[j].p - p) * 1.87f;
                diamond(rx + d.x, ry - d.z, 7, j == s.target ? gold : 0xff7762);
            }
        if (s.site == 1) {
            V d = flat(s.pad() - p) * 1.87f;
            circle(rx + d.x, ry - d.z, 8, ice, 255, 2);
        }
    } else if (!r.heart.active)
        for (int j = 0; j < 3; ++j) {
            V d = flat(upland::forts[j] - p) * .102f;
            if (d.length() < 90)
                diamond(rx + d.x, ry - d.z, 6, l.vanguard[j] ? ice : upland::banners[j]);
        }
    if (!r.siege.active && dist(p, upland::altar) < 810) {
        V q = flat(upland::altar - p) * .102f;
        if (r.heart.active) {
            circle(rx + q.x * 19, ry - q.z * 19, 49, gold, 222, 1.6f);
            if (r.heart.cast == upland::Heart::Seal) {
                V v = flat(r.heart.rune - p) * 1.938f;
                diamond(rx + v.x, ry - v.z, 9, ice);
            }
        }
        float s = r.heart.active ? 19.f : 1.f;
        diamond(rx + q.x * s, ry - q.z * s, 9, 0xff7353);
    }
    rangeArrow(rx, ry, g.yaw, 12);
    text(rx, ry + 118,
         r.siege.active   ? "해상 거점   ·   작전 중"
         : r.heart.active ? "붉은 핵    ·    푸른 봉인"
                          : "M  지도   ·   M → J  대륙 이동",
         18, white, .5f, bold);
    if (!r.inCombat())
        text(rx, ry + 145, "M → N 거점   ·   B 보스   ·   L 호위전", 16, gold, .5f, bold);
    rect(37, 38, 296, 97, ink, 206, 6);
    text(56, 51, upland::regions[r.region], 24, pale, 0, bold);
    text(312, 57, format("{}/90", l.total(-1, upland::plate(p))), 17, ice, 1, bold);
    text(56, 96,
         format("해발 {:.0f} m   ·   {}", p.y,
                g.glide      ? "비행 중"
                : g.riding   ? "탑승 중"
                : p.y < .10f ? "수면 이동   ·   L 승선"
                             : "도보"),
         17, ice, 0, bold);
    if (!r.inCombat() && !r.lane && !r.autorun && r.enemy < 0) {
        rect(37, 141, 205, 36, ink, 178, 5);
        auto tone = r.sky.label() == 2 ? ice : gold;
        text(56, 148, format("F10    {}    ·    {}", upland::SkyClock::names[r.sky.label()],
                             r.sky.automatic ? "자동" : "고정"), 16, tone, 0, bold);
    }
    if (r.heart.active) {
        text(54, 150, g.hero.job ? "원거리 공격   ·   24 m" : "기본 7.6 m   ·   강공격 13 m", 17, gold, 0,
             bold);
    } else if (r.lane)
        text(56, 146, format("해협 비행   ·   고리 {} / 8", abs(r.lane) - 1), 18, gold, 0, bold);
    else if (r.autorun)
        text(56, 146, "V   자동 전진 중", 18, gold, 0, bold);
    if (l.failed || l.blocked)
        text(56, 176, "저장 불가   ·   원본 보호 중", 17, 0xff9172, 0, bold);
    if (r.siege.active || r.siege.finish > 0 || upland::fortFloor(p) >= 0)
        siegeHud();
    else if (r.heart.active || r.heart.finish > 0 || upland::atAltar(p))
        heartHud();
    else if (r.enemy >= 0) {
        const auto &e = g.enemies[r.enemy];
        rect(cx - 233, 35, 466, 95, ink, 223, 6);
        text(cx, 47, format("유적 수호자    ·    {:.0f} m", dist(p, e.p)), 20, gold, .5f, bold);
        bar(cx - 210, 82, 420, 12, e.hp / e.maxhp, 0xff9673, 0xbb2532);
        text(cx, 97,
             e.wind > 0 ? format("위험 범위 이탈   ·   {:.1f}초", e.wind)
             : g.glide  ? "E  착지 후 공격"
             : g.riding ? "R  내려서 공격"
                        : "1  공격    2  강공격    4  회복",
             17, e.wind > 0 ? 0xff9b7b : ice, .5f, bold);
    } else if (l.marked) {
        V delta = flat(l.pin - p);
        float angle = remainderf(heading(delta) - g.yaw, tau);
        rect(cx - 108, 26, 216, 39, ink, 182, 6);
        text(cx, 33, format("목적지    {:.0f} m", delta.length()), 19, gold, .5f, bold);
        if (delta.length() > 11 && delta.length() < 900) {
            auto pos = view.scene.project(l.pin + V{0, 5.3f, 0}, w, h);
            if (pos.x > 204 && pos.x < w - 296 && pos.y > 218 && pos.y < h - 188) {
                diamond(pos.x, pos.y, 12, ink, 213);
                diamond(pos.x, pos.y, 9, gold);
                diamond(pos.x, pos.y, 4, ink);
            }
        }
        float xx = cx + clamp(angle * 286.f, -288.f, 288.f);
        line(cx - 295, 72, cx + 295, 72, white, 1, 152);
        diamond(xx, 72, 11, ink, 211);
        diamond(xx, 72, 7, gold);
        if (abs(angle) > .88f)
            text(xx, 90, abs(angle) > 2.6f ? "뒤쪽" : angle > 0 ? "오른쪽" : "왼쪽", 16, pale, .5f, bold);
    }
    if (r.regionTime > 0 && upland::fortFloor(p) < 0 && !r.siege.active && !upland::atAltar(p) &&
        r.enemy < 0 && !r.heart.active && !r.heart.finish) {
        text(cx, 137, upland::regions[r.region], 33, white, .5f, bold, int(255 * sat(r.regionTime * 1.5f)));
        ornament(cx, 193, 145);
    }
    if (r.nearSite >= 0 && landscape.sites[r.nearSite].type != 3 &&
        !(l.found[r.nearSite] && landscape.sites[r.nearSite].type == 2)) {
        auto t = landscape.sites[r.nearSite].type;
        rect(cx - 178, h - 224, 356, 51, ink, 226, 6);
        text(cx, h - 213,
             t == 4                ? "F    상승 기류 타기"
             : t == 2              ? "F    유물 상자 열기"
             : l.found[r.nearSite] ? "F    거점 설정 및 회복"
                                   : "F    빠른 이동 거점 개방",
             20, gold, .5f, bold);
    } else if (r.notice > 0) {
        rect(cx - 260, h - 212, 520, 44, ink, 209, 6);
        text(cx, h - 204, r.info, 18, gold, .5f, bold);
    }
    rect(38, h - 118, 316, 82, ink, 211, 5);
    text(56, h - 106, format("{}   ·   {}", g.hero.name, jobs[g.hero.job]), 18, pale, 0, bold);
    text(334, h - 104, format("{:.0f} / 300", g.health), 16, white, 1, bold);
    bar(56, h - 67, 279, 11, g.health / 300, 0x94f5ae, 0x38b888);
    rect(cx - 311, h - 93, 622, 55, ink, 206, 6);
    text(cx, h - 79,
         r.siege.active && r.siege.site == 1 ? format("Shift  질주     F  반사     4  회복 {:.1f}초", g.cd[3])
         : r.inCombat() ? format("1  공격     2  강공격 {:.1f}초     Q  회피 {:.1f}초     4  회복 {:.1f}초",
                                 g.cd[1], g.dodge, g.cd[3])
         : g.glide      ? format("Space  상승     Ctrl  하강     Q  {}     E  날개 접기",
                            r.boostCd > 0 ? format("{:.1f}초", r.boostCd) : "가속")
         : r.enemy >= 0
             ? format("Q  회피    ·    2  강공격 {:.1f}초    ·    4  회복 {:.1f}초", g.cd[1], g.cd[3])
             : "R  탈것     E  비행     Shift  가속     T  다음 탐험지     V  자동 전진",
         18, white, .5f, bold);
    text(w - 42, h - 79, "H   조작 안내      Esc   메뉴", 17, pale, 1, bold);
}
