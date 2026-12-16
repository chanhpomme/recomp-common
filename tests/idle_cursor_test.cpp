// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
// The pointer hidden while the mouse is still (idle_cursor.h): the rule, with the time given.
#include "../src/idle_cursor.h"

#include <cstdio>
#include <cstdlib>

using recomp::IdleCursor;

#define CHECK(x)                                                                                                       \
    do {                                                                                                               \
        if (!(x)) {                                                                                                    \
            fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #x);                                                    \
            exit(1);                                                                                                   \
        }                                                                                                              \
    } while (0)

int main() {
    IdleCursor cursor;
    // Time runs from the first question
    CHECK(cursor.Shown(50000, false));
    CHECK(cursor.Shown(51999, false));
    CHECK(!cursor.Shown(52000, false));
    // Moving brings it back, for two seconds more
    cursor.Woke(60000);
    CHECK(cursor.Shown(60000, false));
    CHECK(cursor.Shown(61500, false));
    CHECK(!cursor.Shown(62000, false));
    // The menu keeps it, and gives the full time again once it closes
    CHECK(cursor.Shown(70000, true));
    CHECK(cursor.Shown(70000 + 1, false));
    CHECK(cursor.Shown(71999, false));
    CHECK(!cursor.Shown(72000, false));
    // Another delay
    IdleCursor quick(500);
    quick.Woke(10);
    CHECK(quick.Shown(509, false));
    CHECK(!quick.Shown(510, false));
#ifdef RECOMP_IDLE_MOUSE
    // On SDL 3: only the mouse's own events bring the pointer back, never a touch screen's
    recomp::sdl::IdleMouse mouse;
    SDL_Event event{};
    event.type = SDL_EVENT_KEY_DOWN;
    CHECK(!mouse.Event(event));
    event.type = SDL_EVENT_MOUSE_MOTION;
    event.motion.which = SDL_TOUCH_MOUSEID;
    CHECK(!mouse.Event(event));
    event.motion.which = 1;
    CHECK(mouse.Event(event));
    CHECK(mouse.Shown());
#endif
    printf("idle_cursor_test: all as it should be\n");
    return 0;
}
