#include "scenes.h"
#include <stdbool.h>

static const char *const _labels[] = {"runara", "Date", "leif", "Egg"};

static void _tiles(unsigned tick);
static void _activity(unsigned tick);

static void _tiles(unsigned tick) {
  unsigned scan = (tick / 24) % 10;

  for (unsigned row = 0; row < 4; row++) {
    scene_push((struct scene_node){.margin_bottom = 8});

    for (unsigned col = 0; col < 10; col++) {
      bool live =
          (row == 0 && col == 2) || (row == 2 && (col == 4 || col == 8));
      bool burst = tick >= 96 && tick < 144 && (col == scan || col == scan + 1);
      bool expanded = live && (tick / 12 + row + col) % 2;
      unsigned id = row * 10 + col;
      float    pad_x = expanded || burst ? 15 : 8;
      float    pad_y = expanded ? 7 : 12;
      scene_push((struct scene_node){.width = 108,
                                     .height = 108,
                                     .margin_left = expanded ? 6 : 0,
                                     .margin_right = expanded ? 4 : 10,
                                     .padding_left = pad_x,
                                     .padding_right = pad_x,
                                     .padding_top = pad_y,
                                     .padding_bottom = pad_y,
                                     .radius = burst ? 2 : 12,
                                     .column = 1,
                                     .color = burst      ? 0x37332aff
                                              : expanded ? 0x99883fff
                                                         : 0x111111ff,
                                     .animation_id = live ? 1 + id : 0});

      scene_text(_labels[(3 * row + col) % 4],
                 (struct scene_node){.text_color = 0xf0f5ffff});
      scene_text(_labels[(row + col + 1 + (live ? tick / 18 : 0)) % 4],
                 (struct scene_node){.margin_top = expanded ? 9 : 3,
                                     .padding_left = expanded ? 4 : 0,
                                     .animation_id = live ? 51 + id : 0,
                                     .text_color =
                                         expanded ? 0xc3ffebff : 0xb5c4d6ff});
      scene_text(
          _labels[(2 * row + col + 2) % 4],
          (struct scene_node){.margin_top = 12, .text_color = 0x94a5bcff});
      scene_pop();
    }

    scene_pop();
  }
}

static void _activity(unsigned tick) {
  unsigned wave = (tick / 8) % 12;
  unsigned count = wave < 6 ? wave : 12 - wave;

  scene_text("leif", (struct scene_node){.margin_top = 10,
                                         .margin_bottom = 6,
                                         .text_color = 0xf0f5ffff});

  scene_push((struct scene_node){0});
  for (unsigned i = 0; i < count; i++) {
    bool  highlight = (tick / 10 + i) % 2;
    float pad_x = highlight ? 14 : 6;
    float pad_y = highlight ? 6 : 13;
    scene_push((struct scene_node){.width = highlight ? 106 : 92,
                                   .height = highlight ? 106 : 92,
                                   .margin_right = highlight ? 15 : 5,
                                   .margin_top = highlight ? 0 : 12,
                                   .padding_left = pad_x,
                                   .padding_right = pad_x,
                                   .padding_top = pad_y,
                                   .padding_bottom = pad_y,
                                   .radius = highlight ? 18 : 8,
                                   .column = 1,
                                   .color = highlight ? 0x99883fff : 0x8f6a5aff,
                                   .animation_id = 100 + i});

    scene_text(_labels[(tick / 24 + i) % 4],
               (struct scene_node){.text_color = 0xffffffff});
    scene_text(highlight ? "Date" : "Egg",
               (struct scene_node){.text_color = 0xd5ccffff});
    if ((tick / 14 + i) % 3 == 0)
      scene_text(_labels[(i + 2) % 4],
                 (struct scene_node){.text_color = 0xc9d8ffff});

    scene_pop();
  }

  scene_pop();
}

void messy_scene(unsigned frame) {
  unsigned tick = frame % 240;
  /* let the running animations finish so some passes have no damage. */
  if (tick > 168)
    tick = 168;

  scene_push((struct scene_node){.column = 1,
                                 .padding_left = 16,
                                 .padding_right = 16,
                                 .padding_top = 16,
                                 .padding_bottom = 16});

  scene_text("runara", (struct scene_node){.margin_bottom = 10,
                                           .text_color = 0xffffffff});
  _tiles(tick);
  _activity(tick);
  scene_pop();
}
