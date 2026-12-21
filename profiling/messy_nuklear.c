#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_IMPLEMENTATION
#include <nuklear.h>

#include "messy.h"
#include <runara/text.h>

#include <float.h>
#include <limits.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

struct motion_t {
  struct lf_style_t from, target;
  unsigned          frame, started;
};

struct box_t {
  struct lf_style_t style;
  float             x, y, width, height;
};

struct messy_nuklear_t {
  struct nk_context         context;
  struct nk_user_font       font;
  struct nk_command_buffer *canvas;
  struct rn_text_t         *text;
  rn_text_font_handle_t     text_font;
  struct motion_t           motion[128];
  struct box_t              boxes[3];
  unsigned                  depth, frame;
  float                     label_width;
  bool                      failed;
};

static struct nk_color _nk_color(uint32_t color);
static uint32_t        _packed_color(struct nk_color color);
static float    _font_width(nk_handle handle, float height, const char *label,
                            int length);
static float    _lerp(float from, float to, float factor);
static uint32_t _blend(uint32_t from, uint32_t to, float factor);
static bool     _same_target(const struct lf_style_t *a,
                             const struct lf_style_t *b);
static struct lf_style_t _sample(const struct motion_t *motion, unsigned frame);
static struct lf_style_t _animate(struct messy_nuklear_t  *scene,
                                  const struct lf_style_t *style);
static struct nk_vec2    _position(const struct box_t      *parent,
                                   const struct lf_style_t *style);
static void _allocate(struct box_t *parent, const struct lf_style_t *style,
                      float width, float height);
static bool _place(struct messy_nuklear_t *scene, struct nk_rect *rect);
static void _begin(void *user, const struct lf_style_t *style);
static void _div(void *user, const struct lf_style_t *style);
static void _div_end(void *user);
static void _text(void *user, const struct lf_style_t *style,
                  const char *label);
static rn_result_t _render(struct messy_nuklear_t  *scene,
                           struct rn_state_t       *runara,
                           const struct rn_image_t *marker);

static struct nk_color _nk_color(uint32_t color) {
  return nk_rgba((color >> 24), (color >> 16) & 255, (color >> 8) & 255,
                 color & 255);
}

static uint32_t _packed_color(struct nk_color color) {
  return (uint32_t)color.r << 24 | (uint32_t)color.g << 16 |
         (uint32_t)color.b << 8 | color.a;
}

static float _font_width(nk_handle handle, float height, const char *label,
                         int length) {
  (void)height;
  (void)label;
  (void)length;
  /* runara has already measured this label before we give it to the canvas. */
  return ((struct messy_nuklear_t *)handle.ptr)->label_width;
}

static float _lerp(float from, float to, float factor) {
  return from + (to - from) * factor;
}

static uint32_t _blend(uint32_t from, uint32_t to, float factor) {
  uint32_t color = 0;
  for (unsigned shift = 0; shift < 32; shift += 8) {
    float channel = _lerp((from >> shift) & 255, (to >> shift) & 255, factor);
    color |= (uint32_t)(channel + 0.5f) << shift;
  }

  return color;
}

static bool _same_target(const struct lf_style_t *a,
                         const struct lf_style_t *b) {
  return a->fixed_width == b->fixed_width &&
         a->fixed_height == b->fixed_height &&
         a->margin_left == b->margin_left &&
         a->margin_right == b->margin_right && a->margin_top == b->margin_top &&
         a->padding_left == b->padding_left &&
         a->padding_top == b->padding_top &&
         a->corner_radius == b->corner_radius && a->color == b->color &&
         a->text_color == b->text_color;
}

static struct lf_style_t _sample(const struct motion_t *motion,
                                 unsigned               frame) {
  const struct lf_style_t *from = &motion->from, *to = &motion->target;
  struct lf_style_t        style = *to;
  float progress = (frame - motion->started) / (60.0f * to->animation_time);
  if (progress >= 1)
    return style;

  float remaining = 1 - progress;
  float factor = 1 - remaining * remaining * remaining;
  style.fixed_width = _lerp(from->fixed_width, to->fixed_width, factor);
  style.fixed_height = _lerp(from->fixed_height, to->fixed_height, factor);
  style.margin_left = _lerp(from->margin_left, to->margin_left, factor);
  style.margin_right = _lerp(from->margin_right, to->margin_right, factor);
  style.margin_top = _lerp(from->margin_top, to->margin_top, factor);
  style.padding_left = _lerp(from->padding_left, to->padding_left, factor);
  style.padding_right = _lerp(from->padding_right, to->padding_right, factor);
  style.padding_top = _lerp(from->padding_top, to->padding_top, factor);
  style.padding_bottom =
      _lerp(from->padding_bottom, to->padding_bottom, factor);
  style.corner_radius = _lerp(from->corner_radius, to->corner_radius, factor);
  style.color = _blend(from->color, to->color, factor);
  style.text_color = _blend(from->text_color, to->text_color, factor);
  return style;
}

static struct lf_style_t _animate(struct messy_nuklear_t  *scene,
                                  const struct lf_style_t *style) {
  if (!style->animated)
    return *style;

  struct motion_t *motion = &scene->motion[style->animation_id];
  if (!motion->target.animated || !scene->frame ||
      motion->frame != scene->frame - 1) {
    *motion = (struct motion_t){
        .from = *style, .target = *style, .started = scene->frame};
  } else if (!_same_target(&motion->target, style)) {
    motion->from = _sample(motion, scene->frame);
    motion->target = *style;
    motion->started = scene->frame;
  }

  motion->frame = scene->frame;
  return _sample(motion, scene->frame);
}

static struct nk_vec2 _position(const struct box_t      *parent,
                                const struct lf_style_t *style) {
  float x = parent->x + parent->style.padding_left + style->margin_left;
  float y = parent->y + parent->style.padding_top + style->margin_top;
  if (parent->style.direction == LF_LAYOUT_VERTICAL)
    y += parent->height;
  else
    x += parent->width;

  return nk_vec2(x, y);
}

static void _allocate(struct box_t *parent, const struct lf_style_t *style,
                      float width, float height) {
  width += style->margin_left + style->margin_right;
  height += style->margin_top + style->margin_bottom;
  if (parent->style.direction == LF_LAYOUT_VERTICAL) {
    parent->height += height;
    parent->width = fmaxf(parent->width, width);
  } else {
    parent->width += width;
    parent->height = fmaxf(parent->height, height);
  }
}

static bool _place(struct messy_nuklear_t *scene, struct nk_rect *rect) {
  nk_layout_space_push(&scene->context, *rect);
  return nk_widget(rect, &scene->context) != NK_WIDGET_INVALID;
}

static void _begin(void *user, const struct lf_style_t *style) {
  struct messy_nuklear_t *scene = user;
  scene->depth = 0;
  scene->boxes[0] = (struct box_t){.style = *style};
}

static void _div(void *user, const struct lf_style_t *style) {
  struct messy_nuklear_t *scene = user;
  struct lf_style_t       current = _animate(scene, style);
  struct nk_vec2 pos = _position(&scene->boxes[scene->depth], &current);
  scene->depth++;
  scene->boxes[scene->depth] =
      (struct box_t){.style = current, .x = pos.x, .y = pos.y};
  if (current.color && current.fixed_width > 0 && current.fixed_height > 0) {
    struct nk_rect rect =
        nk_rect(pos.x, pos.y, current.fixed_width, current.fixed_height);
    if (_place(scene, &rect))
      nk_fill_rect(scene->canvas, rect, current.corner_radius,
                   _nk_color(current.color));
  }
}

static void _div_end(void *user) {
  struct messy_nuklear_t *scene = user;
  const struct box_t     *box = &scene->boxes[scene->depth];
  scene->depth--;
  float width =
      box->style.fixed_width > 0 ? box->style.fixed_width : box->width;
  float height =
      box->style.fixed_height > 0 ? box->style.fixed_height : box->height;
  _allocate(&scene->boxes[scene->depth], &box->style, width, height);
}

static void _text(void *user, const struct lf_style_t *style,
                  const char *label) {
  struct messy_nuklear_t *scene = user;
  if (scene->failed)
    return;

  struct rn_text_preserved_layout_t *layout;
  scene->failed = rn_text_preserved_layout(scene->text, label, scene->text_font,
                                           FLT_MAX, &layout) != RN_OK;
  if (scene->failed)
    return;

  struct rn_text_layout_metrics_t metrics;
  scene->failed = rn_text_preserved_layout_metrics(layout, &metrics) != RN_OK;
  rn_text_preserved_layout_release(layout);
  if (scene->failed)
    return;

  struct lf_style_t current = _animate(scene, style);
  struct box_t     *parent = &scene->boxes[scene->depth];
  struct nk_vec2    pos = _position(parent, &current);
  struct nk_rect    rect = nk_rect(pos.x + current.padding_left, pos.y,
                                   ceilf(metrics.width), ceilf(metrics.height));
  scene->label_width = metrics.width;
  if (_place(scene, &rect))
    nk_draw_text(scene->canvas, rect, label, (int)strlen(label), &scene->font,
                 nk_rgba(0, 0, 0, 0), _nk_color(current.text_color));

  _allocate(parent, &current, metrics.width + current.padding_left,
            metrics.height);
}

static rn_result_t _render(struct messy_nuklear_t  *scene,
                           struct rn_state_t       *runara,
                           const struct rn_image_t *marker) {
  const struct nk_command *command;
  nk_foreach(command, &scene->context) {
    rn_result_t result = RN_OK;
    switch (command->type) {
    case NK_COMMAND_RECT_FILLED: {
      const struct nk_command_rect_filled *rect =
          (const struct nk_command_rect_filled *)command;
      result = messy_draw_rect(
          runara, marker,
          (struct rn_rect_t){rect->x, rect->y, rect->w, rect->h},
          rect->rounding, _packed_color(rect->color));
      break;
    }

    case NK_COMMAND_TEXT: {
      const struct nk_command_text *text =
          (const struct nk_command_text *)command;
      struct rn_text_preserved_layout_t *layout;
      result = rn_text_preserved_layout(scene->text, text->string,
                                        scene->text_font, FLT_MAX, &layout);
      if (result == RN_OK) {
        rn_text_set_color(scene->text,
                          messy_color(_packed_color(text->foreground)));
        result = rn_text_render_preserved(scene->text, runara, text->x, text->y,
                                          layout);
        rn_text_preserved_layout_release(layout);
      }

      break;
    }

    default:
      /* the borderless window uses the whole framebuffer as its clip. */
      break;
    }

    if (result != RN_OK)
      return result;
  }

  return RN_OK;
}

struct messy_nuklear_t *messy_nuklear_init(const char *font_path) {
  struct messy_nuklear_t *scene = calloc(1, sizeof(*scene));
  if (!scene)
    return NULL;

  scene->font = (struct nk_user_font){
      .userdata = nk_handle_ptr(scene), .height = 16, .width = _font_width};
  if (!nk_init_default(&scene->context, &scene->font) ||
      rn_text_init(&scene->text) != RN_OK ||
      rn_text_load_primary_font(scene->text, font_path, 16, 0,
                                &scene->text_font) != RN_OK) {
    messy_nuklear_fini(scene);
    return NULL;
  }

  struct nk_style_window *window = &scene->context.style.window;
  window->fixed_background = nk_style_item_hide();
  window->padding = nk_vec2(0, 0);
  window->spacing = nk_vec2(0, 0);
  return scene;
}

void messy_nuklear_fini(struct messy_nuklear_t *scene) {
  if (scene) {
    nk_free(&scene->context);
    rn_text_fini(scene->text);
    free(scene);
  }
}

bool messy_nuklear_draw(struct messy_nuklear_t  *scene,
                        struct rn_state_t       *runara,
                        const struct rn_image_t *marker, uint32_t width,
                        uint32_t height, unsigned frame) {
  if (width > SHRT_MAX || height > SHRT_MAX)
    return false;

  scene->frame = frame;
  bool visible =
      nk_begin(&scene->context, "Messy", nk_rect(0, 0, width, height),
               NK_WINDOW_NO_SCROLLBAR | NK_WINDOW_NO_INPUT);
  if (visible) {
    scene->canvas = nk_window_get_canvas(&scene->context);
    const struct messy_ui_t ui = {.user = scene,
                                  .begin = _begin,
                                  .div = _div,
                                  .div_end = _div_end,
                                  .text = _text};
    /* place the shared scene inside one fixed, framebuffer-sized panel. */
    nk_layout_space_begin(&scene->context, NK_STATIC, height, INT_MAX);
    messy_emit(&ui, frame);
    nk_layout_space_end(&scene->context);
  }

  nk_end(&scene->context);
  bool ok = visible && !scene->failed && rn_begin(runara) == RN_OK;
  if (ok) {
    ok = rn_clear_color(runara, messy_color(MESSY_CLEAR_COLOR)) == RN_OK &&
         _render(scene, runara, marker) == RN_OK;
    ok = rn_end(runara) == RN_OK && ok && !rn_frame_skipped(runara);
  }

  nk_clear(&scene->context);
  return ok;
}
