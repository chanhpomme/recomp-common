// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
// The menu from a host written in C (menu_c.h).
#include "menu_c.h"

#include <stdio.h>
#include <stdlib.h>

#define CHECK(what) \
  do { \
    if(!(what)) { \
      fprintf(stderr, "%s:%d: not so: %s\n", __FILE__, __LINE__, #what); \
      exit(1); \
    } \
  } while(0)

static int values[2];

static int value(void* user, int feature) {
  return ((int*)user)[feature];
}

static void setValue(void* user, int feature, int v) {
  ((int*)user)[feature] = v;
}

int main(void) {
  static const char* const kinds[] = {"Off", "Some", "All", NULL};
  static const RMenuRow rows[] = {
    {RMENU_ROW_SAVE, 0, 0, NULL, NULL},
    {RMENU_ROW_LOAD, 0, 0, NULL, NULL},
    {RMENU_ROW_SLOT, 0, 0, NULL, NULL},
    {RMENU_ROW_PAGES, 1, 0, NULL, NULL},
    {RMENU_ROW_ACTION, 1, 5, "Reset", "Starts the game again."},
    {RMENU_ROW_QUIT, 2, 0, NULL, NULL},
    {RMENU_ROW_RESUME, 2, 0, NULL, NULL},
  };
  static const RMenuFeature features[] = {
    {"Cheats", "Endless lives", "Lives are not lost.", NULL, 0},
    {"Cheats", "Help", "How much help.", kinds, 0},
  };
  RMenuConfig config = {0};
  config.rows = rows;
  config.rowCount = sizeof(rows) / sizeof(rows[0]);
  config.features = features;
  config.featureCount = 2;
  config.value = value;
  config.setValue = setValue;
  config.user = values;
  config.confirmName = "B or A";
  config.closeName = "Esc or Select";

  RMenu* menu = rmenu_new();
  rmenu_configure(menu, &config);
  rmenu_open(menu);
  CHECK(rmenu_isOpen(menu));
  CHECK(rmenu_buttons(menu, RMENU_CONFIRM, NULL) == RMENU_SAVE);
  rmenu_buttons(menu, RMENU_DOWN, NULL);
  rmenu_buttons(menu, RMENU_DOWN, NULL);
  rmenu_buttons(menu, RMENU_RIGHT, NULL);
  CHECK(rmenu_slot(menu) == 2);
  // the Cheats page
  rmenu_buttons(menu, RMENU_DOWN, NULL);
  rmenu_buttons(menu, RMENU_CONFIRM, NULL);
  rmenu_buttons(menu, RMENU_CONFIRM, NULL);
  CHECK(values[0] == 1);
  rmenu_buttons(menu, RMENU_DOWN, NULL);
  rmenu_buttons(menu, RMENU_RIGHT, NULL);
  rmenu_buttons(menu, RMENU_RIGHT, NULL);
  CHECK(values[1] == 2);
  rmenu_buttons(menu, RMENU_LEFT, NULL);
  CHECK(values[1] == 1);
  rmenu_buttons(menu, RMENU_UP, NULL);
  rmenu_buttons(menu, RMENU_LEFT, NULL);  // (no values to go through: the first page)
  int id = 0;
  rmenu_buttons(menu, RMENU_DOWN, NULL);
  CHECK(rmenu_buttons(menu, RMENU_CONFIRM, &id) == RMENU_ACTION && id == 5);
  rmenu_buttons(menu, RMENU_DOWN, NULL);
  CHECK(rmenu_buttons(menu, RMENU_CONFIRM, NULL) == RMENU_QUIT);

  static uint32_t pixels[256 * 224];
  rmenu_note(menu, "Nothing is kept in slot 2.");
  rmenu_draw(menu, pixels, 256, 224);
  rmenu_setCompact(menu, 1);
  rmenu_draw(menu, pixels, 256, 224);
  CHECK(pixels[0] != 0);
  rmenu_buttons(menu, RMENU_BACK, NULL);
  CHECK(!rmenu_isOpen(menu));
  {
    /* pages from C: Cheats under Game, whose top has Speed; a Game row on the first page */
    static const RMenuRow pageRows[] = {
      {RMENU_ROW_PAGE, 0, 0, "Game", NULL},
      {RMENU_ROW_RESET_OPTIONS, 1, 0, NULL, NULL},
    };
    static const RMenuPage pages[] = {{"Game", "", NULL, 1}, {"Cheats", "Game", "Mine.", 0}};
    static const char* const speeds[] = {"1/2", "Full", "2x"};
    RMenuConfig paged = {0};
    paged.rows = pageRows;
    paged.rowCount = 2;
    paged.features = features;
    paged.featureCount = 1;
    paged.speeds = speeds;
    paged.speedCount = 3;
    paged.normalSpeed = 1;
    paged.pages = pages;
    paged.pageCount = 2;
    RMenu* other = rmenu_new();
    rmenu_configure(other, &paged);
    CHECK(rmenu_speed(other) == 1);
    rmenu_open(other);
    rmenu_buttons(other, RMENU_CONFIRM, NULL); /* into Game: Speed first */
    rmenu_buttons(other, RMENU_RIGHT, NULL);
    CHECK(rmenu_speed(other) == 2);
    rmenu_buttons(other, RMENU_BACK, NULL);
    CHECK(rmenu_buttons(other, RMENU_DOWN, NULL) == RMENU_NONE);
    CHECK(rmenu_buttons(other, RMENU_CONFIRM, NULL) == RMENU_NONE); /* "are you sure?": No first */
    CHECK(rmenu_speed(other) == 2);
    CHECK(rmenu_buttons(other, RMENU_DOWN, NULL) == RMENU_NONE);
    CHECK(rmenu_buttons(other, RMENU_CONFIRM, NULL) == RMENU_RESET_OPTIONS); /* Yes */
    CHECK(rmenu_speed(other) == 1);
    rmenu_draw(other, pixels, 256, 224);
    rmenu_free(other);
  }
  /* the mouse, from C: the right button closes the first page, as Back */
  rmenu_open(menu);
  rmenu_mouse(menu, RMENU_MOUSE_BACK, 0, 0, NULL);
  CHECK(!rmenu_isOpen(menu));
  rmenu_free(menu);
  {
    /* the arrows held repeat: a press, then none until 18 frames, then one */
    RMenuRepeat repeat = {0, 0};
    int presses = 0;
    CHECK(rmenu_repeat(&repeat, RMENU_DOWN) == RMENU_DOWN);
    for (int frame = 1; frame < 18; frame++) {
      presses += rmenu_repeat(&repeat, RMENU_DOWN) != 0;
    }
    CHECK(presses == 0);
    CHECK(rmenu_repeat(&repeat, RMENU_DOWN) == RMENU_DOWN);
  }
  {
    /* a slider (its first choice at the right end: Left on to the later ones, Right back, no further than the ends),
       and a command with what it has now at its row's right */
    static const char* const levels[] = {"100%", "50%", "0%", NULL};
    static const RMenuFeature sound[] = {{"Sound", "Volume", "How loud.", levels, 1}};
    static const RMenuCommand tests[] = {{"Sound", "Test", "Plays a sound.", "Enter\tA", 1}};
    static const RMenuRow soundRows[] = {{RMENU_ROW_PAGE, 0, 0, "Sound", NULL}};
    int volume[1] = {0};
    RMenuConfig loud = {0};
    loud.rows = soundRows;
    loud.rowCount = 1;
    loud.features = sound;
    loud.featureCount = 1;
    loud.commands = tests;
    loud.commandCount = 1;
    loud.value = value;
    loud.setValue = setValue;
    loud.user = volume;
    RMenu* other = rmenu_new();
    rmenu_configure(other, &loud);
    rmenu_open(other);
    rmenu_buttons(other, RMENU_CONFIRM, NULL); /* into Sound: its command first, then Volume */
    rmenu_buttons(other, RMENU_DOWN, NULL);
    rmenu_buttons(other, RMENU_LEFT, NULL);
    CHECK(volume[0] == 1);
    rmenu_buttons(other, RMENU_LEFT, NULL);
    rmenu_buttons(other, RMENU_LEFT, NULL);
    CHECK(volume[0] == 2);
    rmenu_buttons(other, RMENU_RIGHT, NULL);
    CHECK(volume[0] == 1);
    rmenu_buttons(other, RMENU_CONFIRM, NULL);
    CHECK(volume[0] == 1);
    rmenu_draw(other, pixels, 256, 224);
    int command = -1;
    rmenu_buttons(other, RMENU_UP, NULL);
    CHECK(rmenu_buttons(other, RMENU_CONFIRM, &command) == RMENU_COMMAND && command == 0);
    rmenu_free(other);
  }
  puts("c_test: all as it should be");
  return 0;
}
