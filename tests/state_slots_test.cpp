// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
// What a save-state slot holds (state_slots.h), the menu's words for it (Menu::SlotLine), and the right face button
// confirming (menu_buttons.h)
#include "menu.h"
#include "menu_buttons.h"
#include "state_slots.h"

#include <cstdio>
#include <filesystem>
#include <fstream>

static int failures = 0;
#define CHECK(x)                                                                                                       \
    do {                                                                                                               \
        if (!(x)) {                                                                                                    \
            std::fprintf(stderr, "state_slots_test: %s:%d: %s\n", __FILE__, __LINE__, #x);                            \
            failures++;                                                                                                \
        }                                                                                                              \
    } while (0)

int main() {
    namespace fs = std::filesystem;
    const fs::path folder = fs::temp_directory_path() / "recomp_state_slots_test";
    fs::remove_all(folder);
    fs::create_directories(folder);
    const std::string state = (folder / "state3.bin").string();

    // (nothing there: empty)
    CHECK(!recomp::slots::Read(state).used);

    // (a state, then its info and picture: a 320x240 screen, left half red, right half blue, 0xAARRGGBB)
    std::ofstream(state, std::ios::binary) << "state";
    std::vector<uint32_t> screen(320 * 240);
    for (int y = 0; y < 240; y++) {
        for (int x = 0; x < 320; x++) {
            screen[static_cast<size_t>(y) * 320 + x] = x < 160 ? 0xFFFF0000u : 0xFF0000FFu;
        }
    }
    CHECK(recomp::slots::Write(state, "Stage 3\nsecond loop", screen.data(), 320, 240, 320, recomp::slots::Pixels::Argb));
    recomp::MenuSlotInfo info = recomp::slots::Read(state);
    CHECK(info.used);
    CHECK(info.where == "Stage 3 second loop");
    CHECK(!info.when.empty());
    CHECK(info.picture.width == 192 && info.picture.height == 144);
    CHECK(info.picture.pixels.size() == 192u * 144u);
    CHECK(info.picture.pixels.front() == 0xFF0000FFu); // (red, in the menu's 0xAABBGGRR)
    CHECK(info.picture.pixels.back() == 0xFFFF0000u);  // (blue)

    // (a screen on its side, shown 3:4: the picture keeps that shape; non-square pixels too)
    CHECK(recomp::slots::Write(state, "", screen.data(), 320, 240, 320, recomp::slots::Pixels::Abgr, 0.75f));
    info = recomp::slots::Read(state);
    CHECK(info.picture.height == 192 && info.picture.width == 144);
    CHECK(info.picture.pixels.front() == 0xFFFF0000u); // (0xFFFF0000 as 0xAABBGGRR: blue)

    // (no picture given: the old one goes)
    CHECK(recomp::slots::Write(state, "Boss", nullptr, 0, 0, 0, recomp::slots::Pixels::Abgr));
    info = recomp::slots::Read(state);
    CHECK(info.where == "Boss" && info.picture.width == 0);

    // (the state written again later by something that keeps no info: its own time, nothing else)
    fs::last_write_time(state, fs::last_write_time(state) + std::chrono::hours(1));
    info = recomp::slots::Read(state);
    CHECK(info.used && info.where.empty() && !info.when.empty() && info.picture.width == 0);

    // (the menu's line for a slot)
    recomp::Menu menu;
    recomp::MenuConfig config;
    config.slots = 9;
    int asked = 0;
    config.slotInfo = [&](int slot) {
        asked++;
        recomp::MenuSlotInfo one;
        one.used = slot == 2;
        one.where = "Stage 1";
        one.when = "Dec 15 20:41";
        return one;
    };
    menu.Configure(config);
    CHECK(menu.SlotLine(2) == "Slot 2: Stage 1, Dec 15 20:41");
    CHECK(menu.SlotLine(3) == "Slot 3: empty");
    CHECK(menu.SlotLine(2) == "Slot 2: Stage 1, Dec 15 20:41");
    CHECK(asked == 2); // (kept until ForgetSlots or the menu opens)
    menu.ForgetSlots();
    menu.SlotLine(2);
    CHECK(asked == 3);
    recomp::Menu plain;
    plain.Configure(recomp::MenuConfig{});
    CHECK(plain.SlotLine(4) == "Slot 4");

    // (which face button confirms)
    CHECK(!recomp::ParseMenuConfirmEast(nullptr));
    CHECK(!recomp::ParseMenuConfirmEast("south"));
    CHECK(recomp::ParseMenuConfirmEast("east"));

    fs::remove_all(folder);
    if (failures) {
        return 1;
    }
    std::printf("state_slots_test: all as it should be\n");
    return 0;
}
