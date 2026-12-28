void updateHarbor(Interface &ui, float dt) {
    using H = harbor::Voyage;
    auto &tour = ui.scenery;
    auto &a = tour.port;
    auto &book = ui.g.stormRecord;
    auto &sound = ui.g.sound;
    auto &io = ImGui::GetIO();
    float u = min(io.DisplaySize.x / 1540.f, io.DisplaySize.y / 900.f);
    if (u <= 0)
        return;
    float h = io.DisplaySize.y / u;
    float x = (io.MousePos.x - io.DisplaySize.x * .5f) / u, y = io.MousePos.y / u;
    float top = h * .5f - 363;
    auto click = [&](float left, float t, float width, float height = 52.f) {
        return ImGui::IsMouseClicked(0) && x >= left && x <= left + width && y >= t && y <= t + height;
    };
    auto menu = [&]() {
        ui.blockClick = true;
        sound.play("menu", .35f);
    };
    if (key(ImGuiKey_F1) || (a.chart && click(358, top + 635, 215))) {
        a.save(book);
        a.active = false;
        menu();
        return;
    }
    bool result = a.mode == H::Result;
    if (!result &&
        (key(ImGuiKey_M) || key(ImGuiKey_Escape) ||
         (a.chart ? click(-573, top + 635, 224) : click(42 - io.DisplaySize.x / (2 * u), h - 65, 240, 42)))) {
        a.map(!a.chart);
        menu();
        return;
    }
    if (a.chart && (key(ImGuiKey_X) || click(-320, top + 635, 268))) {
        a.cancel();
        a.save(book);
        menu();
        return;
    }
    if (a.mode == H::Explore) {
        for (int j = 0; j <= 4; ++j) {
            if (key(ImGuiKey(ImGuiKey_1 + j)) || (a.chart && click(-4, top + 118 + j * 89, 579, 80))) {
                a.selectIsland(j);
                menu();
                return;
            }
        }
    }
    if ((key(ImGuiKey_R) && (!a.chart || a.mode == H::Course)) ||
        (a.chart && a.mode == H::Course && click(-26, top + 635, 255)) ||
        (result && click(-261, h - 114, 238)) ||
        (!a.chart && a.mode == H::Explore && a.port() == 4 && click(-201, h - 155, 402))) {
        if (a.mode != H::Explore)
            a.again();
        else if (a.port() == 4)
            a.depart(4);
        else
            return;
        a.save(book);
        sound.play("harborGate", .49f, .85f);
        return;
    }
    if (a.chart)
        return;
    if (result && (key(ImGuiKey_Enter) || key(ImGuiKey_Escape) || click(0, h - 114, 261))) {
        a.headHome();
        menu();
        return;
    }
    int k = a.port();
    if (a.mode == H::Explore && k >= 0 && k < 4) {
        if (key(ImGuiKey_F) || click(-309, h - 155, 295)) {
            if (k == 0)
                tour.fishing.open(book.fishing);
            if (k == 1)
                tour.salvage.open(false, 0, book.reinforced());
            if (k == 2)
                tour.escort.open(false, book.gear, book.fishing.allWaters());
            if (k == 3) {
                a.inRaid = true;
                tour.raid.open(tour.raid.returning, false, tour.raid.beacons, book.gear, book.charged(),
                               book.fishing.master());
            }
            ui.blockClick = true;
            sound.play("accept", .44f);
            return;
        }
        if (key(ImGuiKey_E) || click(14, h - 155, 295)) {
            if (a.depart(k))
                sound.play("harborGate", .48f, 1.05f);
            else
                sound.play("menu", .38f, .77f);
            a.save(book);
            return;
        }
    }
    harbor::Input in;
    in.throttle = float(held(ImGuiKey_W)) - float(held(ImGuiKey_S));
    in.helm = float(held(ImGuiKey_D)) - float(held(ImGuiKey_A));
    in.boost = io.KeyShift;
    in.shield = key(ImGuiKey_Space);
    a.tick(dt, in, [&](const char *clip, float gain, float pitch) { sound.play(clip, gain, pitch); });
    a.save(book);
}
