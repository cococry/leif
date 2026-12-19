#pragma once

#include "leif.h"
#include <runara/runara.h>

#define MESSY_ANIMATION_SECONDS 0.15f
#define MESSY_CLEAR_COLOR       UINT32_C(0x181818ff)

struct messy_ui_t {
  void *user;
  void (*begin)(void *user, const struct lf_style_t *style);
  void (*div)(void *user, const struct lf_style_t *style);
  void (*div_end)(void *user);
  void (*text)(void *user, const struct lf_style_t *style, const char *label);
};

struct messy_nuklear_t;

void              messy_emit(const struct messy_ui_t *ui, unsigned frame);
void              messy_scene(struct lf_state_t *leif, unsigned frame);
struct rn_color_t messy_color(uint32_t color);
rn_result_t       messy_draw_rect(struct rn_state_t       *runara,
                                  const struct rn_image_t *marker,
                                  struct rn_rect_t rect, float radius,
                                  uint32_t color);

struct messy_nuklear_t *messy_nuklear_init(const char *font_path);
void                    messy_nuklear_fini(struct messy_nuklear_t *scene);
bool                    messy_nuklear_draw(struct messy_nuklear_t  *scene,
                                           struct rn_state_t       *runara,
                                           const struct rn_image_t *marker, uint32_t width,
                                           uint32_t height, unsigned frame);
