#include "messy.h"

static const char *const _labels[] = {"int main", "fizz", "buzz", "twr"};

static void _text(struct lf_state_t *leif, const char *label, uint32_t color);
static void _tiles(struct lf_state_t *leif, unsigned tick);
static void _activity(struct lf_state_t *leif, unsigned tick);

static void _text(struct lf_state_t *leif, const char *label, uint32_t color) {
  LF_STYLE(leif, text_color, color);
  lf_text(leif, label);
}

static void _tiles(struct lf_state_t *leif, unsigned tick) {
  unsigned scan = (tick / 24) % 10;

  for (unsigned row = 0; row < 4; row++) {
    LF_STYLE(leif, sizing, LF_SIZING_FIT_CONTENT);
    LF_STYLE(leif, margin_bottom, 8);
    lf_div(leif);

    for (unsigned col = 0; col < 10; col++) {
      bool live =
          (row == 0 && col == 2) || (row == 2 && (col == 4 || col == 8));
      bool burst = tick >= 96 && tick < 144 && (col == scan || col == scan + 1);
      bool expanded = live && (tick / 12 + row + col) % 2;
      LF_STYLE(leif, fixed_size, 108);
      LF_STYLE(leif, margin_left, expanded ? 6 : 0);
      LF_STYLE(leif, margin_right, expanded ? 4 : 10);
      LF_STYLE(leif, padding_x, expanded || burst ? 15 : 8);
      LF_STYLE(leif, padding_y, expanded ? 7 : 12);
      LF_STYLE(leif, corner_radius, burst ? 2 : 12);
      LF_STYLE(leif, direction, LF_LAYOUT_VERTICAL);
      LF_STYLE(leif, color,
               burst      ? 0x37332aff
               : expanded ? 0x99883fff
                          : 0x111111ff);
      LF_STYLE(leif, animated, live);
      LF_STYLE(leif, animation_id, 1 + row * 10 + col);
      lf_div(leif);

      _text(leif, _labels[(3 * row + col) % 4], 0xf0f5ffff);
      LF_STYLE(leif, margin_top, expanded ? 9 : 3);
      LF_STYLE(leif, padding_left, expanded ? 4 : 0);
      LF_STYLE(leif, animation_id, 51 + row * 10 + col);
      LF_STYLE(leif, animated, live);
      _text(leif, _labels[(row + col + 1 + (live ? tick / 18 : 0)) % 4],
            expanded ? 0xc3ffebff : 0xb5c4d6ff);
      LF_STYLE(leif, margin_top, 12);
      _text(leif, _labels[(2 * row + col + 2) % 4], 0x94a5bcff);
      lf_div_end(leif);
    }

    lf_div_end(leif);
  }
}

static void _activity(struct lf_state_t *leif, unsigned tick) {
  unsigned wave = (tick / 8) % 12;
  unsigned count = wave < 6 ? wave : 12 - wave;

  LF_STYLE(leif, margin_top, 10);
  LF_STYLE(leif, margin_bottom, 6);
  _text(leif, "buzz", 0xf0f5ffff);

  LF_STYLE(leif, sizing, LF_SIZING_FIT_CONTENT);
  lf_div(leif);
  for (unsigned i = 0; i < count; i++) {
    bool highlight = (tick / 10 + i) % 2;
    LF_STYLE(leif, fixed_size, highlight ? 106 : 92);
    LF_STYLE(leif, margin_right, highlight ? 15 : 5);
    LF_STYLE(leif, margin_top, highlight ? 0 : 12);
    LF_STYLE(leif, padding_x, highlight ? 14 : 6);
    LF_STYLE(leif, padding_y, highlight ? 6 : 13);
    LF_STYLE(leif, corner_radius, highlight ? 18 : 8);
    LF_STYLE(leif, direction, LF_LAYOUT_VERTICAL);
    LF_STYLE(leif, color, highlight ? 0x99883fff : 0x8f6a5aff);
    LF_STYLE(leif, animated, true);
    LF_STYLE(leif, animation_id, 100 + i);
    lf_div(leif);

    _text(leif, _labels[(tick / 24 + i) % 4], 0xffffffff);
    _text(leif, highlight ? "fizz" : "twr", 0xd5ccffff);
    if ((tick / 14 + i) % 3 == 0)
      _text(leif, _labels[(i + 2) % 4], 0xc9d8ffff);

    lf_div_end(leif);
  }

  lf_div_end(leif);
}

void messy_scene(struct lf_state_t *leif, unsigned frame) {
  unsigned tick = frame % 240;
  /* let the running animations finish so some passes have no damage. */
  if (tick > 168)
    tick = 168;

  LF_STYLE(leif, direction, LF_LAYOUT_VERTICAL);
  LF_STYLE(leif, padding, 16);
  lf_begin(leif);

  LF_STYLE(leif, margin_bottom, 10);
  _text(leif, "int main", 0xffffffff);
  _tiles(leif, tick);
  _activity(leif, tick);
}
