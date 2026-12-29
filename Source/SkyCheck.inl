inline void skyClockTest(Adventure &g, ostream &report) {
    auto &r = g.trek;
    auto &sky = r.sky;
    for (int key = 0; key < 4; key++) {
        sky.cycle();
        sky.tick(.825f);
        auto w = sky.weights();
        check(abs(w.x + w.y + w.z + w.w - 1) < .0001f &&
                  abs(w.x * w.x + w.y * w.y + w.z * w.z + w.w * w.w - .5f) < .0001f,
              "Crossfade weights");
        sky.tick(.84f);
        check(sky.phase == ((key + 1) % 4) && !sky.changing, "Lighting key");
    }
    sky.toggle();
    for (bool *lock : {&r.map, &r.pause, &r.help}) {
        *lock = true;
        g.rangeTick(1, {});
        *lock = false;
        check(sky.phase == 0, "Sky pauses in menus");
    }
    for (int i = 0; i < 960; i++)
        sky.tick(1);
    check(min(abs(sky.phase), abs(4 - sky.phase)) < .0001, "16 minute sky loop");
    sky.set(0);
    report << "PASS · Four smooth lighting keys, sky cycle and paused expedition time" << endl;
}

inline void skyFrame(Interface &ui, int i, ostream &report) {
    auto &g = ui.g;
    auto &r = g.trek;
    if (i == 178) {
        g.leaveRange();
        g.openRange({});
        r.notice = r.regionTime = 0;
    }
    if (i < 186) {
        update(ui, 1.f / 60);
        if (i == 179)
            check(r.sky.changing && r.sky.label() == 1, "Sunset shortcut");
        if (i == 181)
            check(r.sky.changing && r.sky.label() == 2, "Moon shortcut");
        if (i == 183)
            check(r.sky.automatic, "Real time enabled");
        if (i == 185) {
            check(!r.sky.automatic, "Real time held");
            report << "PASS · F10 and Shift + F10 in expedition" << endl;
        }
        return;
    }
    r.hidden = true;
    g.grounded = true;
    g.glide = false;
    g.pitch = .018f;
    g.zoom = 4.76f;
    g.yaw = 0;
    g.face = pi + .33f;
    g.clock = 7.4f;
    r.sky.set((i - 186) % 4);
    if (i < 194) {
        V q = g.continent.sites[0].p;
        g.hero.p = g.continent.ground(q.x + (i < 190 ? 0.f : 19.f), q.z + 23);
        if (i >= 190) {
            g.yaw = -.49f;
            g.face = pi - .19f;
            g.zoom = 3.86f;
            g.pitch = -.079f;
        }
    } else if (i < 198) {
        g.hero.p = g.continent.ground(600, -700);
        g.yaw = -.59f;
        g.face = g.yaw;
        g.pitch = .075f;
    } else if (i < 202) {
        redmoonFrame(ui, 78);
        r.sky.set((i - 198) % 4);
        g.face = g.yaw;
    } else if (i == 202) {
        g.goHeart();
        heartFrame(ui, 91);
        r.sky.set(2);
    } else if (i == 203) {
        g.leaveRange();
        g.openRange({});
        g.goFleet();
        r.hidden = true;
        r.sky.set(2);
    } else if (i < 208) {
        if (i == 204) {
            g.leaveRange();
            g.openRange({});
        }
        r.hidden = true;
        g.hero.p = {1070, 594, -1300};
        g.yaw = -.74f;
        g.pitch = .14f;
        g.face = g.yaw;
        g.glide = true;
        g.grounded = false;
        r.sky.set(i - 204);
    }
}
