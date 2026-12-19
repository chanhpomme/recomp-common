// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
// Startup caches for --list-features and ROM checks (launcher/src/start_cache.h).
#include "start_cache.h"

#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>

static int failures = 0;
#define CHECK(x)                                                                                                       \
    do {                                                                                                               \
        if (!(x)) {                                                                                                    \
            std::fprintf(stderr, "start_cache_test: %s:%d: %s\n", __FILE__, __LINE__, #x);                             \
            failures++;                                                                                                \
        }                                                                                                              \
    } while (0)

static void write_text(const std::filesystem::path& p, const std::string& data) {
    std::filesystem::create_directories(p.parent_path());
    std::ofstream out(p, std::ios::binary | std::ios::trunc);
    out << data;
}

int main() {
    namespace fs = std::filesystem;
    const fs::path root = fs::temp_directory_path() / "recomp_start_cache_test";
    std::error_code ec;
    fs::remove_all(root, ec);
    fs::create_directories(root, ec);

    // FeatureCache: round-trip, multiline values, empty output ignored, invalidation on binary change.
    {
        const fs::path exe = root / "bin" / "sfa2";
        const fs::path cache_file = root / "features-cache.txt";
        write_text(exe, "binary-v1");

        launcher::FeatureCache fc;
        fc.put(exe, "feat_a\tOn|Off\nfeat_b\t1:2:3\n");
        fc.put(root / "bin" / "empty", "");
        CHECK(fc.save(cache_file));

        launcher::FeatureCache loaded;
        loaded.load(cache_file);
        std::string out;
        CHECK(loaded.find(exe, out));
        CHECK(out == "feat_a\tOn|Off\nfeat_b\t1:2:3\n");
        CHECK(!loaded.find(root / "bin" / "empty", out));

        // Changing binary size invalidates cache.
        write_text(exe, "binary-v2-longer");
        CHECK(!loaded.find(exe, out));
    }

    // RomCache: file and directory stamps, versions, version mismatch invalidation, sibling invalidation, erase.
    {
        const fs::path rom_zip = root / "roms" / "mvsc.zip";
        const fs::path rom_dir = root / "roms_unpacked" / "sfa2";
        const fs::path cache_file = root / "rom-cache.txt";
        write_text(rom_zip, "zip-bytes");
        write_text(rom_dir / "rom1.bin", "123456");
        write_text(rom_dir / "rom2.bin", "abcdef");

        launcher::FileCheck zip_check;
        zip_check.result = launcher::FileCheck::Result::Good;
        zip_check.message = "Marvel Vs. Capcom (Euro 980123)";
        zip_check.versions = {
            {"mvsc", "Euro 980123", "Marvel Vs. Capcom (Euro 980123)"},
            {"mvscu", "USA 980123", "Marvel Vs. Capcom (USA 980123)"},
        };
        zip_check.version = 1;

        launcher::FileCheck dir_check;
        dir_check.result = launcher::FileCheck::Result::Usable;
        dir_check.message = "Street Fighter Alpha 2";

        launcher::FileCheck bad_check;
        bad_check.result = launcher::FileCheck::Result::NotUsable;
        bad_check.message = "Missing files";

        launcher::RomCache rc;
        rc.load(cache_file, "1.0.0");
        CHECK(rc.put("mvsc", rom_zip.u8string(), zip_check));
        CHECK(rc.put("sfa2", rom_dir.u8string(), dir_check));
        CHECK(!rc.put("bad", rom_zip.u8string(), bad_check));
        CHECK(rc.save(cache_file));

        // Reload with matching version -> hits for both.
        launcher::RomCache loaded;
        loaded.load(cache_file, "1.0.0");
        launcher::FileCheck got;
        CHECK(loaded.find("mvsc", rom_zip.u8string(), got));
        CHECK(got.result == launcher::FileCheck::Result::Good);
        CHECK(got.message == zip_check.message);
        CHECK(got.version == 1);
        CHECK(got.versions.size() == 2);
        CHECK(got.versions[1].id == "mvscu");

        launcher::FileCheck got_dir;
        CHECK(loaded.find("sfa2", rom_dir.u8string(), got_dir));
        CHECK(got_dir.result == launcher::FileCheck::Result::Usable);
        CHECK(got_dir.message == dir_check.message);

        // Reload with different launcher version -> misses.
        launcher::RomCache wrong_ver;
        wrong_ver.load(cache_file, "1.0.1");
        CHECK(!wrong_ver.find("mvsc", rom_zip.u8string(), got));

        // Modifying a file inside the unpacked ROM dir invalidates the dir cache entry.
        write_text(rom_dir / "rom2.bin", "abcdef-changed");
        CHECK(!loaded.find("sfa2", rom_dir.u8string(), got_dir));

        // Modifying the ROM zip invalidates the file cache entry.
        write_text(rom_zip, "zip-bytes-updated");
        CHECK(!loaded.find("mvsc", rom_zip.u8string(), got));

        // Erase works.
        CHECK(loaded.erase("mvsc"));
        CHECK(!loaded.erase("mvsc"));
    }

    fs::remove_all(root, ec);
    if (failures) {
        return 1;
    }
    std::puts("start_cache_test: all as it should be");
    return 0;
}
