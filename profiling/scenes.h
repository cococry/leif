#pragma once

#include <stdint.h>

enum scene_kind {
  MESSY,
  ALIGNED,
  SCROLLING,
  WRAPPING,
  ZOOM,
  TYPING,
  CLIPPING,
  SPARSE,
  COLORS,
  SCENE_COUNT
};

enum { ZOOM_MIN = 14, ZOOM_MAX = 44 };
extern const char *const scene_names[SCENE_COUNT];
int scene_index(const char *name);

struct scene_node {
  const char *label;
  uint32_t    end, button_id, animation_id, font_size;
  uint32_t    column, center, wrap, clip;
  uint32_t    color, text_color;
  float       width, height, radius;
  float       margin_left, margin_right, margin_top, margin_bottom;
  float       padding_left, padding_right, padding_top, padding_bottom;
};

const struct scene_node *scene_layout(unsigned kind, unsigned frame);
void                     scene_push(struct scene_node node);
void                     scene_pop(void);
void                     scene_text(const char *label, struct scene_node style);
void                     messy_scene(unsigned frame);
void                     aligned_scene(unsigned frame);
