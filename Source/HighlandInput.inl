void rangeInput(Interface &ui, float dt) {
    auto &g = ui.g;
    auto &r = g.trek;
    auto &io = ImGui::GetIO();
    if (key(ImGuiKey_Escape)) {
        if (r.map || r.help)
            r.map = r.help = false;
        else
            r.pause = !r.pause;
        return;
    }
    if (r.pause) {
        if (key(ImGuiKey_X) || key(ImGuiKey_O))
            ui.closeRange();
        else if (key(ImGuiKey_B)) {
            g.rangeWarp(r.log.home);
        }
        return;
    }
    if (key(ImGuiKey_H) && !r.map) {
        r.help = !r.help;
        return;
    }
    if (r.help)
        return;
    if (key(ImGuiKey_M) && !r.inCombat()) {
        r.map = !r.map;
        if (r.map) {
            r.showPlate(upland::plate(g.hero.p));
        }
        return;
    }
    if (r.map) {
        if (key(ImGuiKey_L)) {
            g.goFleet();
            return;
        }
        if (key(ImGuiKey_J) || key(ImGuiKey_G)) {
            g.changePlate(key(ImGuiKey_G));
            return;
        }
        if (key(ImGuiKey_N)) {
            r.cycleFort();
            return;
        }
        if (int i = upland::fortIndex(r.selected); i >= 0) {
            if (key(ImGuiKey_Enter)) {
                g.goFort(i);
                return;
            }
            if (key(ImGuiKey_T)) {
                g.markRange(upland::forts[i]);
                r.map = false;
                return;
            }
        }
        if (key(ImGuiKey_B)) {
            r.focusHeart();
            return;
        }
        if (r.selected == upland::focusBoss) {
            if (key(ImGuiKey_Enter)) {
                g.goHeart();
                return;
            }
            if (key(ImGuiKey_T)) {
                g.markRange(upland::altar);
                r.map = false;
                return;
            }
        }
        if (key(ImGuiKey_Tab))
            r.showPlate(1 - upland::plate(r.mapZoom < 1 ? g.hero.p : r.mapCenter));
        if (key(ImGuiKey_C)) {
            r.selected = -1;
            r.mapZoom = 4;
            r.mapCenter = g.hero.p;
        }
        if (key(ImGuiKey_R)) {
            if (r.mapZoom < 1)
                r.showPlate(upland::plate(g.hero.p));
            else
                r.showWorld();
        }
        if (key(ImGuiKey_Delete)) {
            r.log.marked = false;
            r.selected = -1;
        }
        if (key(ImGuiKey_Enter) && r.selected >= 0) {
            if (!g.rangeWarp(r.selected)) {
                g.markRange(g.continent.sites[r.selected].p);
                r.map = false;
            }
        }
        return;
    }
    if (key(ImGuiKey_F8))
        r.hidden = !r.hidden;
    if (key(ImGuiKey_F10)) {
        if (io.KeyShift)
            r.sky.toggle();
        else
            r.sky.cycle();
        if (!r.inCombat() && !r.fleet.aboard)
            r.say(string(r.sky.automatic ? "시간 흐름 켜짐" : "시간대 고정") + "   ·   " +
                      upland::SkyClock::names[r.sky.label()], 1.75f);
    }
    if (r.fleet.aboard) {
        if (key(ImGuiKey_R))
            r.fleet.swing = 0;
        if (key(ImGuiKey_V) && r.fleet.active) {
            r.fleet.follow = !r.fleet.follow;
            r.fleet.swing = 0;
        }
    } else if (key(ImGuiKey_L) && !r.inCombat() && r.enemy < 0 && !g.glide && g.hero.p.y < .1f) {
        g.goFleet(true);
        return;
    }
    if (!r.fleet.aboard && key(ImGuiKey_3) && !r.heart.active && upland::atAltar(g.hero.p) &&
        r.heart.finish <= 0) {
        if (r.log.bestMs[0])
            r.heart.heroic = !r.heart.heroic;
        else
            r.say("일반 난이도를 완료하면 영웅 난이도가 열립니다");
    }
    if (key(ImGuiKey_T) && !r.inCombat() && !r.fleet.aboard) {
        int n = g.closestSite(true);
        if (n >= 0)
            g.markRange(g.continent.sites[n].p);
        else
            r.say("모든 탐험 지점을 발견했습니다");
    }
    if (!r.fleet.aboard && key(ImGuiKey_V))
        r.autorun = !r.autorun;
    upland::Input c;
    c.turn = (held(ImGuiKey_RightArrow) - held(ImGuiKey_LeftArrow)) * dt * 1.94f;
    c.tilt = (held(ImGuiKey_DownArrow) - held(ImGuiKey_UpArrow)) * dt * 1.24f;
    if (ImGui::IsMouseDragging(1)) {
        c.turn += io.MouseDelta.x * .0056f;
        c.tilt += io.MouseDelta.y * .0051f;
    }
    c.zoom = -io.MouseWheel * 1.25f;
    c.up = float(held(ImGuiKey_W) - held(ImGuiKey_S));
    if (c.up < 0)
        r.autorun = false;
    c.side = float(held(ImGuiKey_D) - held(ImGuiKey_A));
    c.run = io.KeyShift;
    c.ride = key(ImGuiKey_R);
    c.jump = key(ImGuiKey_Space) && !g.glide;
    c.wing = key(ImGuiKey_E);
    c.rise = held(ImGuiKey_Space);
    c.dive = io.KeyCtrl;
    c.interact = key(ImGuiKey_F);
    c.dash = key(ImGuiKey_Q);
    c.hit = held(ImGuiKey_1) || (!ui.blockClick && ImGui::IsMouseDown(0));
    c.skill = held(ImGuiKey_2);
    c.heal = key(ImGuiKey_4);
    c.salvage = key(ImGuiKey_3);
    if (!ImGui::IsMouseDown(0))
        ui.blockClick = false;
    g.rangeTick(dt, c);
}