// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
#include "../launcher/src/covers.cpp"
#include "game_covers.h"
#include <cassert>
#include <iostream>

int main() {
    // (a cover's address: the file's name as a URL takes it, after the place with or without its last /)
    assert(launcher::url_encoded("Street Fighter Alpha 3: Max/x") == "Street%20Fighter%20Alpha%203%3A%20Max%2Fx");
    assert(launcher::cover_url("https://x/Named_Boxarts/", "Ghouls'n Ghosts (World)") == "https://x/Named_Boxarts/Ghouls%27n%20Ghosts%20%28World%29.png");
    assert(launcher::cover_url("https://x/Named_Boxarts", "1944_ The Loop Master") == "https://x/Named_Boxarts/1944_%20The%20Loop%20Master.png");
    // (a cover named by its whole address, in another repository: its own folder, the file's name encoded, .png or not)
    assert(launcher::cover_url("https://x/A/", "https://y/Atomiswave/master/Named_Boxarts/Dolphin Blue") == "https://y/Atomiswave/master/Named_Boxarts/Dolphin%20Blue.png");
    assert(launcher::cover_url("https://x/A/", "https://y/B/Fist Of The North Star.png") == "https://y/B/Fist%20Of%20The%20North%20Star.png");
    assert(launcher::cover_url("https://x/A/", "https://y/B/Akai Katana.jpg") == "https://y/B/Akai%20Katana.jpg");
    assert(launcher::cover_url("https://x/A/", "https://y/B/c.jpeg") == "https://y/B/c.jpeg");
    std::cout << "ok: a cover's address\n";
    // (the player's own first, else the one downloaded)
    const std::filesystem::path dir = std::filesystem::temp_directory_path() / "covers_test";
    std::filesystem::remove_all(dir);
    std::filesystem::create_directories(dir / "downloaded");
    assert(launcher::find_cover(dir, "sf2").empty());
    std::ofstream(launcher::downloaded_cover(dir, "sf2")) << "x";
    assert(launcher::find_cover(dir, "sf2") == launcher::downloaded_cover(dir, "sf2"));
    std::ofstream(dir / "sf2.png") << "x";
    assert(launcher::find_cover(dir, "sf2") == dir / "sf2.png");
    std::cout << "ok: the player's own cover before one downloaded\n";
    // (several to choose from: the one chosen where it is there, else the first; the player's own before any)
    std::filesystem::remove(dir / "sf2.png");
    assert(launcher::downloaded_cover(dir, "sf2", 2) == dir / "downloaded" / "sf2-3.png");
    assert(launcher::find_cover(dir, "sf2", 2) == launcher::downloaded_cover(dir, "sf2"));
    std::ofstream(launcher::downloaded_cover(dir, "sf2", 2)) << "x";
    assert(launcher::find_cover(dir, "sf2", 2) == dir / "downloaded" / "sf2-3.png");
    assert(!launcher::own_cover(dir, "sf2"));
    std::ofstream(dir / "sf2.png") << "x";
    assert(launcher::own_cover(dir, "sf2") && launcher::find_cover(dir, "sf2", 2) == dir / "sf2.png");
    const auto names = launcher::cover_names(" Final Fight (World) || Final Fight (Japan)||  ||Final Fight (USA) ");
    assert(names.size() == 3 && names[0] == "Final Fight (World)" && names[1] == "Final Fight (Japan)" && names[2] == "Final Fight (USA)");
    assert(launcher::cover_names("One").size() == 1 && launcher::cover_names("").empty());
    std::cout << "ok: several covers, the one chosen shown\n";
    // (what the game is told of: the player's own alone; else the one chosen, then the others that are there, round)
    assert(launcher::game_covers(dir, "sf2", 2, 4) == std::vector<std::filesystem::path>{dir / "sf2.png"});
    std::filesystem::remove(dir / "sf2.png");
    const std::filesystem::path first = launcher::downloaded_cover(dir, "sf2"), third = launcher::downloaded_cover(dir, "sf2", 2);
    assert((launcher::game_covers(dir, "sf2", 2, 4) == std::vector<std::filesystem::path>{third, first}));
    assert((launcher::game_covers(dir, "sf2", -1, 4) == std::vector<std::filesystem::path>{first, third}));
    assert((launcher::game_covers(dir, "sf2", 9, 3) == std::vector<std::filesystem::path>{first, third}));
    assert(launcher::game_covers(dir, "sf2", 0, 0).empty() && launcher::game_covers(dir, "none", 0, 2).empty());
    // (and as the game reads it: those still there, a name with spaces and letters of no ASCII whole)
    const std::filesystem::path other = dir / std::filesystem::u8path("Pok\xC3\xA9 (World).png");
    std::ofstream(other) << "x";
    setenv(recomp::covers::kEnvironment, recomp::covers::Listed({third, dir / "gone.png", other}).c_str(), 1);
    assert((recomp::covers::Given() == std::vector<std::filesystem::path>{third, other}));
    setenv(recomp::covers::kEnvironment, recomp::covers::Listed({}).c_str(), 1);
    assert(recomp::covers::Given().empty());
    unsetenv(recomp::covers::kEnvironment);
    assert(recomp::covers::Given().empty());
    std::cout << "ok: the covers a game is told of\n";
    // (half as large: each pixel the mean of four, an odd last column and row left out; one pixel wide, as it is)
    std::vector<uint32_t> pixels = {0xFF000000, 0xFF000004, 9, 0xFF000008, 0xFF00000C, 9, 9, 9, 9};
    int w = 3, h = 3;
    recomp::covers::Halve(pixels, w, h);
    assert(w == 1 && h == 1 && pixels.size() == 1 && pixels[0] == 0xFF000006);
    recomp::covers::Halve(pixels, w, h);
    assert(w == 1 && h == 1 && pixels.size() == 1);
    std::cout << "ok: a cover made half as large\n";
    // (a download: a PNG kept, anything else not, and a missing one said apart; file:// as curl takes it)
    const char png[] = "\x89PNG\r\n\x1a\nrest";
    std::ofstream(dir / "a.png", std::ios::binary).write(png, sizeof png - 1);
    std::ofstream(dir / "b.png") << "<html>not one</html>";
    std::string error;
    const std::string base = "file://" + dir.string() + "/";
    assert(launcher::download_cover(base + "a.png", dir / "got" / "a.png", error) == launcher::Downloaded::Got);
    assert(std::filesystem::file_size(dir / "got" / "a.png") == sizeof png - 1);
    assert(launcher::download_cover(base + "b.png", dir / "got" / "b.png", error) == launcher::Downloaded::NotFound);
    assert(!std::filesystem::exists(dir / "got" / "b.png") && !std::filesystem::exists(dir / "got" / "b.png.part"));
    // (a JPEG: not kept with nothing to make it a PNG; made one with something, which is given it and the PNG to make)
    const char jpeg[] = "\xFF\xD8\xFF\xE0rest";
    std::ofstream(dir / "c.png", std::ios::binary).write(jpeg, sizeof jpeg - 1);
    assert(launcher::download_cover(base + "c.png", dir / "got" / "c.png", error) == launcher::Downloaded::NotFound);
    assert(!std::filesystem::exists(dir / "got" / "c.png"));
    const auto made = [](const std::filesystem::path& from, const std::filesystem::path& to, std::string&) {
        std::ifstream in(from, std::ios::binary);
        char first = 0;
        in.get(first);
        std::ofstream(to, std::ios::binary).write("\x89PNG\r\n\x1a\nmade", 12);
        return first == '\xFF';
    };
    assert(launcher::download_cover(base + "c.png", dir / "got" / "c.png", error, made) == launcher::Downloaded::Got);
    assert(std::filesystem::file_size(dir / "got" / "c.png") == 12);
    assert(!std::filesystem::exists(dir / "got" / "c.png.part") && !std::filesystem::exists(dir / "got" / "c.png.made"));
    const auto fails = [](const std::filesystem::path&, const std::filesystem::path& to, std::string& why) {
        std::ofstream(to) << "half";
        why = "not a picture that could be read";
        return false;
    };
    assert(launcher::download_cover(base + "c.png", dir / "got" / "d.png", error, fails) == launcher::Downloaded::NotFound);
    assert(!std::filesystem::exists(dir / "got" / "d.png") && !std::filesystem::exists(dir / "got" / "d.png.made"));
    std::filesystem::remove_all(dir);
    std::cout << "ok: a downloaded cover kept only if it is a PNG, or a JPEG made one\n";
}
