#include "messy.h"

static const char *const _labels[] = {"int main", "fizz", "buzz", "twr"};

static void _leif_begin(void *user, const struct lf_style_t *style);
static void _leif_div(void *user, const struct lf_style_t *style);
static void _leif_div_end(void *user);
static void _leif_text(void *user, const struct lf_style_t *style,
                       const char *label);
static void _tiles(const struct messy_ui_t *ui, unsigned tick);
static void _activity(const struct messy_ui_t *ui, unsigned tick);

static void _leif_begin(void *user, const struct lf_style_t *style) {
  lf_set_next_style(user, *style);
  lf_begin(user);
}

static void _leif_div(void *user, const struct lf_style_t *style) {
  lf_set_next_style(user, *style);
  lf_div(user);
}

static void _leif_div_end(void *user) { lf_div_end(user); }

static void _leif_text(void *user, const struct lf_style_t *style,
                       const char *label) {
  lf_set_next_style(user, *style);
  lf_text(user, label);
}

static void _tiles(const struct messy_ui_t *ui, unsigned tick) {
  unsigned scan = (tick / 24) % 10;

  for (unsigned row = 0; row < 4; row++) {
    ui->div(ui->user, &(struct lf_style_t){.sizing = LF_SIZING_FIT_CONTENT,
                                           .margin_bottom = 8});

    for (unsigned col = 0; col < 10; col++) {
      bool live =
          (row == 0 && col == 2) || (row == 2 && (col == 4 || col == 8));
      bool burst = tick >= 96 && tick < 144 && (col == scan || col == scan + 1);
      bool expanded = live && (tick / 12 + row + col) % 2;
      unsigned id = row * 10 + col;
      float    pad_x = expanded || burst ? 15 : 8;
      float    pad_y = expanded ? 7 : 12;
      ui->div(ui->user,
              &(struct lf_style_t){.fixed_width = 108,
                                   .fixed_height = 108,
                                   .margin_left = expanded ? 6 : 0,
                                   .margin_right = expanded ? 4 : 10,
                                   .padding_left = pad_x,
                                   .padding_right = pad_x,
                                   .padding_top = pad_y,
                                   .padding_bottom = pad_y,
                                   .corner_radius = burst ? 2 : 12,
                                   .direction = LF_LAYOUT_VERTICAL,
                                   .color = burst      ? 0x37332aff
                                            : expanded ? 0x99883fff
                                                       : 0x111111ff,
                                   .animated = live,
                                   .animation_time = MESSY_ANIMATION_SECONDS,
                                   .animation_id = 1 + id});

      ui->text(ui->user, &(struct lf_style_t){.text_color = 0xf0f5ffff},
               _labels[(3 * row + col) % 4]);
      ui->text(ui->user,
               &(struct lf_style_t){.margin_top = expanded ? 9 : 3,
                                    .padding_left = expanded ? 4 : 0,
                                    .animated = live,
                                    .animation_time = MESSY_ANIMATION_SECONDS,
                                    .animation_id = 51 + id,
                                    .text_color =
                                        expanded ? 0xc3ffebff : 0xb5c4d6ff},
               _labels[(row + col + 1 + (live ? tick / 18 : 0)) % 4]);
      ui->text(ui->user,
               &(struct lf_style_t){.margin_top = 12, .text_color = 0x94a5bcff},
               _labels[(2 * row + col + 2) % 4]);
      ui->div_end(ui->user);
    }

    ui->div_end(ui->user);
  }
}

static void _activity(const struct messy_ui_t *ui, unsigned tick) {
  unsigned wave = (tick / 8) % 12;
  unsigned count = wave < 6 ? wave : 12 - wave;

  ui->text(ui->user,
           &(struct lf_style_t){
               .margin_top = 10, .margin_bottom = 6, .text_color = 0xf0f5ffff},
           "buzz");

  ui->div(ui->user, &(struct lf_style_t){.sizing = LF_SIZING_FIT_CONTENT});
  for (unsigned i = 0; i < count; i++) {
    bool  highlight = (tick / 10 + i) % 2;
    float pad_x = highlight ? 14 : 6;
    float pad_y = highlight ? 6 : 13;
    ui->div(ui->user,
            &(struct lf_style_t){.fixed_width = highlight ? 106 : 92,
                                 .fixed_height = highlight ? 106 : 92,
                                 .margin_right = highlight ? 15 : 5,
                                 .margin_top = highlight ? 0 : 12,
                                 .padding_left = pad_x,
                                 .padding_right = pad_x,
                                 .padding_top = pad_y,
                                 .padding_bottom = pad_y,
                                 .corner_radius = highlight ? 18 : 8,
                                 .direction = LF_LAYOUT_VERTICAL,
                                 .color = highlight ? 0x99883fff : 0x8f6a5aff,
                                 .animated = true,
                                 .animation_time = MESSY_ANIMATION_SECONDS,
                                 .animation_id = 100 + i});

    ui->text(ui->user, &(struct lf_style_t){.text_color = 0xffffffff},
             _labels[(tick / 24 + i) % 4]);
    ui->text(ui->user, &(struct lf_style_t){.text_color = 0xd5ccffff},
             highlight ? "fizz" : "twr");
    if ((tick / 14 + i) % 3 == 0)
      ui->text(ui->user, &(struct lf_style_t){.text_color = 0xc9d8ffff},
               _labels[(i + 2) % 4]);

    ui->div_end(ui->user);
  }

  ui->div_end(ui->user);
}

void messy_emit(const struct messy_ui_t *ui, unsigned frame) {
  unsigned tick = frame % 240;
  /* let the running animations finish so some passes have no damage. */
  if (tick > 168)
    tick = 168;

  ui->begin(ui->user, &(struct lf_style_t){.direction = LF_LAYOUT_VERTICAL,
                                           .padding_left = 16,
                                           .padding_right = 16,
                                           .padding_top = 16,
                                           .padding_bottom = 16});

  ui->text(ui->user,
           &(struct lf_style_t){.margin_bottom = 10, .text_color = 0xffffffff},
           "int main");
  _tiles(ui, tick);
  _activity(ui, tick);
}

void messy_scene(struct lf_state_t *leif, unsigned frame) {
  const struct messy_ui_t ui = {.user = leif,
                                .begin = _leif_begin,
                                .div = _leif_div,
                                .div_end = _leif_div_end,
                                .text = _leif_text};
  messy_emit(&ui, frame);
}

struct rn_color_t messy_color(uint32_t color) {
  const float scale = 1.0f / 255.0f;
  return (struct rn_color_t){
      (color >> 24) * scale, ((color >> 16) & 0xff) * scale,
      ((color >> 8) & 0xff) * scale, (color & 0xff) * scale};
}

rn_result_t messy_draw_rect(struct rn_state_t       *runara,
                            const struct rn_image_t *marker,
                            struct rn_rect_t rect, float radius,
                            uint32_t color) {
  struct rn_color_t tint = messy_color(color);
#ifdef RN_HAS_ROUNDED_RECT
  (void)marker;
  return rn_draw_rect_rounded(runara, rect, radius, tint);
#else
  if (radius <= 0)
    return rn_draw_rect(runara, rect, tint);

  /* the rounded-rectangle shader reads the radius from the uv. */
  struct rn_image_t image = *marker;
  image.uv[0] = image.uv[2] = radius;
  image.uv[1] = image.uv[3] = radius * radius;
  return rn_draw_texture(runara, &image, rect, tint);
#endif
}
