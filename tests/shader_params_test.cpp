// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
// A shader preset's parameters (src/shader_params.h): a row's values and labels, and the player's kept for each preset.
#include "shader_params.h"

#include <cstdio>
#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;
using namespace recomp::shaders;

static int failures = 0;
#define CHECK(x)                                                                 \
    do {                                                                         \
        if (!(x)) {                                                              \
            std::fprintf(stderr, "%s:%d: FAILED: %s\n", __FILE__, __LINE__, #x); \
            failures++;                                                          \
        }                                                                        \
    } while (0)

int main() {
    recomp::i18n::SetLanguage("en");

    // A plain one: 0 to 1 by 0.05, its own 0.5
    {
        const Row row = RowOf({"BLUR", "  Blur amount ", 0.5f, 0.0f, 1.0f, 0.05f});
        CHECK(row.title == "Blur amount");
        CHECK(row.steps.values.size() == 21);
        CHECK(row.steps.labels.front() == "0.00");
        CHECK(row.steps.labels.back() == "1.00");
        CHECK(row.steps.labels[static_cast<size_t>(row.steps.initial)] == "0.50");
        CHECK(row.steps.IndexOf(0.74f) == 15);
        CHECK(row.description == "BLUR in the shader. Its own value is 0.50; Default puts it back.");
    }
    // Its own value off the steps: put among them, and the labels as exact as it needs
    {
        const Steps steps = StepsOf({"X", "", 0.333f, 0.0f, 1.0f, 0.1f});
        CHECK(steps.values.size() == 12);
        CHECK(steps.labels[static_cast<size_t>(steps.initial)] == "0.333");
        CHECK(steps.labels[3] == "0.300" && steps.labels[5] == "0.400");
        CHECK(StepsOf({"X", "", 0.0f, 0.0f, 1.0f, 0.1f}).labels.size() == 11); // (on a step: none put in)
    }
    // Whole numbers, negatives, no "-0"
    {
        const Steps steps = StepsOf({"N", "", 0.0f, -2.0f, 2.0f, 1.0f});
        CHECK(steps.labels.size() == 5 && steps.labels[0] == "-2" && steps.labels[2] == "0" && steps.labels[4] == "2");
        CHECK(Format(-0.0001f, 2) == "0.00");
    }
    // Fine steps over a wide range: stepped coarser, at most kMostSteps, its ends and its own value kept
    {
        const Steps steps = StepsOf({"W", "", 7.0f, 0.0f, 4000.0f, 1.0f});
        CHECK(static_cast<int>(steps.values.size()) <= kMostSteps + 2);
        CHECK(steps.values.front() == 0.0f && steps.values.back() == 4000.0f);
        CHECK(steps.ValueAt(steps.initial) == 7.0f);
    }
    // A heading (least and most the same) or no step: one value, or a hundred steps
    {
        CHECK(StepsOf({"H", "--- CRT ---", 0.0f, 0.0f, 0.0f, 0.0f}).values.size() == 1);
        CHECK(StepsOf({"S", "", 0.0f, 0.0f, 1.0f, 0.0f}).values.size() == 101);
        CHECK(RowOf({"NAMEONLY", "", 1.0f, 0.0f, 2.0f, 1.0f}).title == "NAMEONLY");
    }
    // Kept for each preset in settings.ini; the preset's own value not kept
    {
        const fs::path file = fs::temp_directory_path() / "recomp-shader-params-test.ini";
        fs::remove(file);
        const Parameter blur{"BLUR", "Blur", 0.5f, 0.0f, 1.0f, 0.05f}, mask{"MASK", "Mask", 1.0f, 0.0f, 3.0f, 1.0f};
        {
            recomp::Ini ini(file);
            ini.load();
            Keep(ini, "crt-newpixie", blur, 0.75f);
            Keep(ini, "crt-newpixie", mask, 1.0f); // (its own: nothing)
            Keep(ini, "own:pack/x[1].slangp", blur, 0.1f);
            CHECK(ini.save());
        }
        recomp::Ini ini(file);
        ini.load();
        float value = -1.0f;
        CHECK(Saved(ini, "crt-newpixie", "BLUR", value) && value == 0.75f);
        CHECK(!Saved(ini, "crt-newpixie", "MASK", value));
        CHECK(!ini.has(Section("crt-newpixie"), "MASK"));
        CHECK(Saved(ini, "own:pack/x[1].slangp", "BLUR", value) && std::fabs(value - 0.1f) < 1e-6f);
        CHECK(Section("own:pack/x[1].slangp") == "shader settings: own:pack/x(1).slangp");
        const std::vector<float> values = Values(ini, "crt-newpixie", {blur, mask});
        CHECK(values.size() == 2 && values[0] == 0.75f && values[1] == 1.0f);
        // (put back to its own: emptied, and read as none)
        Keep(ini, "crt-newpixie", blur, 0.5f);
        CHECK(!Saved(ini, "crt-newpixie", "BLUR", value));
        fs::remove(file);
    }
    // At most kMostParameters rows
    {
        std::vector<Parameter> many(kMostParameters + 10, Parameter{"P", "", 0.0f, 0.0f, 1.0f, 0.5f});
        CHECK(RowsOf(many).size() == kMostParameters);
    }

    if (failures) {
        std::fprintf(stderr, "shader_params_test: %d failed\n", failures);
        return 1;
    }
    std::printf("shader_params_test: ok\n");
    return 0;
}
