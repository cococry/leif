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

void              messy_emit(const struct messy_ui_t *ui, unsigned frame);
void              messy_scene(struct lf_state_t *leif, unsigned frame);
