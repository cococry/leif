#include "scenes.h"
#include <stdbool.h>

void aligned_scene(unsigned event) {
  static const char *const labels[] = {
      "Cat",    "Egg",    "Date", "Apple", "Cheese",
      "vortex", "runara", "leif", "still", "faith",
  };
  unsigned step = event % 8;
  bool     expanded = step >= 4 && step < 7;

  scene_push((struct scene_node){.column = 1, .center = 1});
  for (unsigned row = 0; row < 11; row++) {
    scene_push((struct scene_node){.width = 1280,
                                   .height = 52,
                                   .center = 1,
                                   .padding_left = !row && step >= 3 ? 32 : 0});
    unsigned count = row == 5 && expanded ? 10 : 9;
    for (unsigned col = 0; col < count; col++) {
      bool        selected = !row && !col && step >= 1 && step < 5;
      const char *label =
          !row && col == 1 && step >= 2 ? "runara" : labels[col];
      scene_text(label, (struct scene_node){.button_id = 1 + row * 10 + col,
                                            .width = 100,
                                            .height = 42,
                                            .margin_left = 5,
                                            .margin_right = 5,
                                            .center = 1,
                                            .color = selected ? 0x3478f6ff
                                                              : 0x243145ff,
                                            .text_color = 0xffffffff});
    }

    scene_pop();
  }

  scene_pop();
}
