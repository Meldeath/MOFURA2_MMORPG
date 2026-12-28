// J serves the opposite port. G places the player on the strait route and still uses flight physics.
void changePlate(bool flight) {
    using namespace upland;
    auto &r = trek;
    bool eastbound = plate(hero.p) == 0;
    int gate = eastbound ? plateSites : 0;
    r.map = r.help = r.pause = false;
    r.selected = r.nearSite = -1;
    r.enemy = -1;
    r.heart = {};
    r.fleet = {};
    r.siege = {};
    r.lane = r.approach = 0;
    r.regionTime = 2.6f;
    r.boost = r.boostCd = 0;
    evade = vertical = dodge = attack = 0;
    yaw = face = eastbound ? pi * .5f : -pi * .5f;
    riding = false;
    glide = flight;
    grounded = !flight;
    r.autorun = flight;
    pitch = flight ? .13f : .145f;
    zoom = 8.6f;
    if (flight) {
        hero.p = {eastbound ? 3550.f : 5420.f, laneHeight, laneZ};
        r.lane = eastbound ? 1 : -1;
        r.log.pin = arch(eastbound ? gates - 1 : 0);
        r.log.marked = true;
        r.say("해협 비행   ·   고리를 지나 가속   ·   S로 자동 전진 해제", 4);
    } else {
        bool first = !r.log.found[gate];
        r.log.found[gate] = true;
        r.log.home = gate;
        hero.p = continent.sites[gate].p + (eastbound ? V{19, 0, 0} : V{0, 0, 23});
        yaw = face = eastbound ? 1.342f : 0;
        if (eastbound)
            pitch = .071f;
        r.log.marked = false;
        if (first) {
            r.log.pin = continent.sites[gate + 3].p;
            r.log.marked = true;
        }
        health = 300;
        r.say(eastbound ? "노을 관문에 도착했습니다   ·   적월 탐험 시작" : "남풍 언덕에 도착했습니다", 4);
    }
    r.region = continent.nearby(hero.p).zone;
    sound.play(flight ? "glide" : "resonance", .47f);
    rangeSave();
}
void passage(V last) {
    using namespace upland;
    auto &r = trek;
    // After the last ring, brake over land unless the pilot has taken over.
    if (r.approach) {
        if (!glide || !r.autorun || abs(hero.p.z - laneZ) > 40 || abs(sin(yaw) - r.approach) > .15f)
            r.approach = 0;
        else if (r.approach > 0 ? hero.p.x > 5537 : hero.p.x < 3545) {
            r.approach = 0;
            r.autorun = false;
            r.say(plate(hero.p) ? "노을 관문   ·   Ctrl로 하강 후 탑 앞에서 F"
                                : "파도 들판   ·   Ctrl로 하강하거나 W로 비행",
                  4.2f);
        }
    }
    int sign = r.lane < 0 ? -1 : 1;
    if (r.lane && (!glide || abs(hero.p.z - laneZ) > 73 || abs(hero.p.y - laneHeight) > 72 ||
                   hero.p.x < 3300 || hero.p.x > 5600)) {
        r.lane = 0;
        r.log.marked = false;
        r.say("항로 이탈   ·   자유 탐험으로 전환");
    }
    if (!glide || hero.p.x < 3690 || hero.p.x > 5310)
        return;
    for (int k = 0; k < gates; ++k) {
        V center = arch(k);
        if ((last.x < center.x) == (hero.p.x < center.x) || (hero.p - center).length() > 36.f)
            continue;
        r.boost = 3.55f;
        sound.play("ratchet", .32f, 1 + .056f * k);
        if (!r.lane)
            continue;
        int step = abs(r.lane) - 1;
        if (k != (sign > 0 ? step : gates - 1 - step))
            continue;
        if (step + 1 == gates) {
            r.lane = 0;
            r.approach = r.autorun ? sign : 0;
            r.log.pin = continent.sites[sign > 0 ? plateSites : 40].p;
            r.log.marked = true;
            r.say(sign > 0 ? "해협 횡단 완료   ·   앞쪽 초승달 탑에서 F"
                           : "해협 횡단 완료   ·   운해 대륙 도착",
                  4.6f);
        } else
            r.lane += sign;
    }
}