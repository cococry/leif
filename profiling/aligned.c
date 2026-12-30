#include "aligned.h"

bool aligned_scene(struct lf_state_t *leif, unsigned event) {
  static const char *const labels[] = {
      "09:00", "10:00", "11:00", "12:00", "13:00",
      "14:00", "15:00", "16:00", "17:00", "18:00",
  };
  unsigned step = event % 8;
  bool     expanded = step >= 4 && step < 7;
  uint32_t center = LF_ALIGNMENT_HORZ_CENTER | LF_ALIGNMENT_VERT_CENTER;
  bool     hover_correct = true;

  LF_STYLE(leif, direction, LF_LAYOUT_VERTICAL);
  LF_STYLE(leif, alignment, center);
  lf_begin(leif);

  for (unsigned row = 0; row < 11; row++) {
    LF_STYLE(leif, fixed_height, 52);
    LF_STYLE(leif, alignment, center);
    if (!row && step >= 3)
      LF_STYLE(leif, padding_left, 32);

    lf_div(leif);
    unsigned count = row == 5 && expanded ? 10 : 9;
    for (unsigned col = 0; col < count; col++) {
      struct lf_button_options_t button = {.id = 1 + row * 10 + col};
      bool        selected = !row && !col && step >= 1 && step < 5;
      const char *label =
          !row && col == 1 && step >= 2 ? "Booked" : labels[col];

      LF_STYLE(leif, fixed_width, 100);
      LF_STYLE(leif, fixed_height, 42);
      LF_STYLE(leif, margin_x, 5);
      LF_STYLE(leif, alignment, center);
      LF_STYLE(leif, color, selected ? 0x3478f6ff : 0x243145ff);
      LF_STYLE(leif, text_color, LF_WHITE);
      bool expected = !expanded && row == 5 && col == 4;
      if (lf_button_ex(leif, label, &button).hovered != expected)
        hover_correct = false;
    }

    lf_div_end(leif);
  }

  return hover_correct;
}
