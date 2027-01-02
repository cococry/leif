/*
 * Copyright (c) 2026 Luca Machiedo
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

#ifndef LEIF_CONFIG_INCLUDED
#define LEIF_CONFIG_INCLUDED
#ifndef LEIF_VERSION_MAJOR
#define LEIF_VERSION_MAJOR 1
#endif
#ifndef LEIF_VERSION_MINOR
#define LEIF_VERSION_MINOR 0
#endif
#ifndef LEIF_VERSION_PATCH
#define LEIF_VERSION_PATCH 0
#endif
#ifndef LEIF_RUNARA
#define LEIF_RUNARA 1
#endif
#endif

#ifndef LEIF_CONFIG_ONLY
#ifndef LEIF_H
#define LEIF_H

#include <assert.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

struct lf_state_t;
struct lf_button_options_t;
#if defined(LEIF_RUNARA) && LEIF_RUNARA
#define LEIF_RUNARA_ENABLED 1
struct rn_init_options_t;
struct rn_state_t;
#else
#define LEIF_RUNARA_ENABLED 0
#endif

/* =============================================== */
/*                   PUBLIC API                    */
/* =============================================== */

/* colors are packed as 0xRRGGBBAA. */
#define LF_BLACK UINT32_C(0x000000ff)
#define LF_WHITE UINT32_C(0xffffffff)
#define LF_RED   UINT32_C(0xff0000ff)
#define LF_BLUE  UINT32_C(0x0000ffff)
#define LF_GREEN UINT32_C(0x00ff00ff)

#define LF_MOUSE_BUTTON_1      0
#define LF_MOUSE_BUTTON_2      1
#define LF_MOUSE_BUTTON_3      2
#define LF_MOUSE_BUTTON_4      3
#define LF_MOUSE_BUTTON_5      4
#define LF_MOUSE_BUTTON_6      5
#define LF_MOUSE_BUTTON_7      6
#define LF_MOUSE_BUTTON_8      7
#define LF_MOUSE_BUTTON_LAST   LF_MOUSE_BUTTON_8
#define LF_MOUSE_BUTTON_LEFT   LF_MOUSE_BUTTON_1
#define LF_MOUSE_BUTTON_RIGHT  LF_MOUSE_BUTTON_2
#define LF_MOUSE_BUTTON_MIDDLE LF_MOUSE_BUTTON_3

struct lf_position_t {
  float x, y;
};

struct lf_rect_t {
  float x, y, width, height;
};

#define LF_MAX_DAMAGE_RECTS 32

/* a damage rectangle in framebuffer pixels, rounded outward, with a top-left
 * origin. */
struct lf_damage_rect_t {
  int32_t  x, y;
  uint32_t width, height;
};

/* A list of damage rectangles. */
struct lf_damage_t {
  const struct lf_damage_rect_t *rects;
  size_t                         count;
};

/* A unique identifier for a leif UI element. */
typedef uint64_t lf_id_t;

enum lf_layout_direction_t {
  LF_LAYOUT_HORIZONTAL = 0, /* left to right */
  LF_LAYOUT_VERTICAL,       /* top to bottom */
};

enum lf_alignment_t {
  LF_ALIGNMENT_HORZ_START = 1 << 0,
  LF_ALIGNMENT_HORZ_CENTER = 1 << 1,
  LF_ALIGNMENT_HORZ_END = 1 << 2,
  LF_ALIGNMENT_VERT_START = 1 << 3,
  LF_ALIGNMENT_VERT_CENTER = 1 << 4,
  LF_ALIGNMENT_VERT_END = 1 << 5,
};

enum lf_sizing_t {
  LF_SIZING_FIT_PARENT = 0,
  LF_SIZING_FIT_CONTENT, /* children and padding */
};

struct lf_render_implementation_t {
  /* Required. Custom renderers are expected to initialize their render pass
   * here. */
  void (*begin_render)(void *ext_state);
  /* Required. Custom renderers are expected to render the given text at the
   * given absolute pixel positions with the given font. */
  void (*render_text)(void *ext_state, float x, float y, const char *text,
                      void *font, uint32_t color);
  /* Required. Custom renderers are expected to return the exact painted text
   * bounds, including glyph overhang. Failing to do so may result in incorrect
   * partial re-rendering.
   */
  void (*measure_text)(void *ext_state, const char *text, void *font,
                       float *o_width, float *o_height);
  /* Required. Custom renderers are expected to have drawn their queued list of
   * elements of the current pass after this function exits. */
  void (*end_render)(void *ext_state);
  /* Optional. Tear down callback for a custom renderer. */
  void (*render_fini)(void *ext_state);
  /* Required. Custom renderers are expected to return a font handle that
   * stays valid during the lifetime of the runara state. */
  void *(*font_load)(void *ext_state, const char *path, uint32_t size_px,
                     uint32_t face_index);
  /* Optional. Resize callback for a custom renderer. */
  void (*resize_canvas)(void *ext_state, uint32_t width, uint32_t height);
  void (*render_rect)(void *ext_state, float x, float y, float width,
                      float height, uint32_t color);
  /* Optional. clips subsequent text draws in screen coordinates, including
   * partially visible text in scrollable divs. copy the rectangle during the
   * call. NULL clears the clip.
   */
  void (*set_text_clip)(void *ext_state, const struct lf_rect_t *clip);
  /* Optional. The regular text measuring callback (measure_text) is used when
   * this is not provided. Note that not providing this callback can result in
   * undesirable visual outcomes.
   */
  void (*measure_text_wrapped)(void *ext_state, const char *text, void *font,
                               float max_width, float *o_width,
                               float *o_height);
  /* Optional. The regular text rendering callback (render_text) is used when
   * this is not provided. Note that not providing this callback can result in
   * undesirable visual outcomes.
   */
  void (*render_text_wrapped)(void *ext_state, float x, float y,
                              const char *text, void *font, float max_width,
                              uint32_t color);
  /* Optional. clears the target to a packed RGBA color before drawing. */
  void (*clear_color)(void *ext_state, uint32_t color);
  /* Optional rounded-background renderer. radius and bounds are in pixels.
   * without it, positive corner_radius falls back to render_rect and warns
   * once per state. radius is clamped to half the shorter side.
   */
  void (*render_rounded_rect)(void *ext_state, float x, float y, float width,
                              float height, float radius, uint32_t color);
  /* Optional. called before begin_render for frames that draw. NULL requests
   * a full redraw; otherwise the rectangles describe the changed regions.
   * the damage storage stays valid through end_render. skipped frames do not
   * call this callback.
   */
  void (*set_frame_damage)(void *ext_state, const struct lf_damage_t *damage);
};

/* An easing function that can be used to interpolate values for an animation.
 * easing receives progress in [0, 1] and returns the interpolation factor.
 */
typedef float (*lf_animation_func_t)(float progress);

/* Linear easing function, pass as animation_func in element style */
float lf_animate_linear(float progress);
/* Quadratic ease out easing function, pass as animation_func in element style
 */
float lf_animate_quadratic_ease_out(float progress);
/* Cubic ease out easing function, pass as animation_func in element style */
float lf_animate_cubic_ease_out(float progress);

struct lf_style_t {
  float margin_left, margin_right, margin_top, margin_bottom, padding_left,
      padding_right, padding_top, padding_bottom;
  uint32_t color; /* element background */
  uint32_t text_color;
  /* Background corner radius in pixels. zero keeps square corners. */
  float                      corner_radius;
  enum lf_layout_direction_t direction;
  enum lf_sizing_t           sizing;
  /* combine one horizontal and one vertical LF_ALIGNMENT flag. children are
   * aligned inside the padding, including their margins. defaults to start on
   * both axes; an omitted axis also starts. overflowing content stays at start.
   * the layout axis aligns the children as a group; the other aligns each
   * child.
   */
  uint32_t alignment;
  /* positive fixed_width and fixed_height set their axes in pixels, including
   * padding. fixed_size_percent applies to any remaining axes relative to the
   * parent's content box (50 means half). zero leaves an override unset.
   */
  float fixed_width, fixed_height, fixed_size_percent;
  bool  animated;
  /* In seconds. default is 0.15 */
  float animation_time;
  /* Easing function for animations. default is cubic ease-out */
  lf_animation_func_t animation_func;
  /* Optional stable identity for animated elements and scrollable divs.
   * zero identifies the element by its submission position and kind.
   */
  lf_id_t animation_id;
  /* divs and the root; off by default. fit-content children in a scrollable
   * div can grow past the viewport width.
   */
  bool scrollable;
  /* optional scrollbar style, borrowed through the close of the div.
   * fixed_width sets vertical thumb thickness and fixed_height sets horizontal
   * thumb thickness. fixed_size_percent can set either thickness. margins and
   * padding inset the thumb.
   */
  const struct lf_style_t *scrollbar_style;
  /* optional button callbacks shared by both thumbs, borrowed through the
   * close of the div. the event identifies the axis, shares the options id,
   * and can style the thumb's color and corner radius.
   */
  const struct lf_button_options_t *scrollbar_options;
};

struct lf_interaction_t {
  /* Returns if the press and release both hit the element */
  bool clicked;
  /* Returns if the element owns the currently active press, even outside its
   * bounds */
  bool held;
  /* Returns if the current cursor is over the element */
  bool hovered;
};

struct lf_element_id_t {
  lf_id_t key;
  /* Zero (0) for explicit ids */
  size_t ordinal;
};

enum lf_event_type_t {
  LF_EVENT_HOVER,
  LF_EVENT_HOLD,
  LF_EVENT_CLICK,
};

enum lf_scrollbar_axis_t {
  LF_SCROLLBAR_NONE,
  LF_SCROLLBAR_HORIZONTAL,
  LF_SCROLLBAR_VERTICAL,
};

struct lf_element_properties_t {
  struct lf_style_t style;
  const char       *text;
  void             *font;
};

struct lf_element_event_t {
  struct lf_state_t      *state;
  struct lf_element_id_t  id;
  enum lf_event_type_t    type;
  struct lf_interaction_t interaction;
  /* base bounds used for hit testing */
  struct lf_rect_t bounds;
  /* IMPORTANT: Changes to these properties affect only this pass. text remains
   * valid through lf_end, just like other submitted text.
   */
  struct lf_element_properties_t properties;
  enum lf_scrollbar_axis_t       scrollbar_axis;
};

typedef void (*lf_event_callback_t)(void                      *user_data,
                                    struct lf_element_event_t *event);

struct lf_button_options_t {
  /* Zero (0) uses the automatic id */
  lf_id_t             id;
  lf_event_callback_t on_click;
  lf_event_callback_t on_hover;
  lf_event_callback_t on_hold;
  void               *user_data;
};

enum lf_log_level_t {
  LF_LL_INFO,
  LF_LL_WARN,
  LF_LL_ERROR,
  LF_LL_FATAL,
};

/* called once per destination with arguments valid for the duration of the
 * call. */
typedef void (*lf_log_write_fn_t)(FILE *stream, enum lf_log_level_t level,
                                  const char *subsystem, const char *function,
                                  const char *file, int line,
                                  const char *format, va_list args);

struct lf_init_options_t {
  /* Enables a leif-owned logfile when log_stream is NULL. the default directory
   * is $XDG_STATE_HOME/leif/logs (or ~/.local/state/leif/logs) on Unix and
   * %LOCALAPPDATA%\leif\logs on Windows. */
  bool logfile;
  /* Enables informational logs. */
  bool log_verbose;
  /* Suppresses console output while file logging stays active. */
  bool log_quiet;

  /* The callback table and its context are used in custom renderer mode.
   * Runara mode also accepts the optional render_rounded_rect hook with this
   * context; the remaining callbacks stay owned by Leif. measurement runs
   * during layout, outside begin_render and end_render.
   */
  struct lf_render_implementation_t render_impl;
  void                             *render_state;

#if LEIF_RUNARA_ENABLED
  /* Leif owns the Runara renderer and text state created from these options.
   * Set gl_options or vk_options for the selected backend.
   */
  const struct rn_init_options_t *runara_options;
#endif

  /* Optional presentation for a renderer whose host owns buffer swapping. */
  void (*present)(void *user_data);
  void *present_user_data;
  /* Optional monotonic clock in seconds. defaults to the platform clock.
   * useful when the host already supplies time or for deterministic playback.
   */
  double (*animation_clock)(void *user_data);
  void *animation_clock_user_data;

  /* Borrowed stream used even when logfile is false. the host keeps it open
   * through lf_state_fini. stdout and stderr are treated as console sinks. */
  FILE *log_stream;
  /* Optional writer for leif logs. NULL selects the built-in writer. */
  lf_log_write_fn_t log_cb;
};

/* Initialize the leif library */
struct lf_state_t *lf_state_init(struct lf_init_options_t *opts);
/* Tear down the leif library */
void lf_state_fini(struct lf_state_t *state);

#if LEIF_RUNARA_ENABLED
/* Use the Leif-owned Runara state to create a surface for your window.
 * Runara selects it on creation and frees it when lf_state_fini runs. */
struct rn_state_t *lf_runara_state(struct lf_state_t *state);
#endif

/* Sets the clear color on renderers with a clear_color callback. */
void lf_set_clear_color(struct lf_state_t *state, uint32_t color);

/* Resizes the canvas in pixels and sets the bounds for the root background. */
void lf_resize_canvas(struct lf_state_t *state, uint32_t width,
                      uint32_t height);
/* Marks the last frame for repaint, for example after a window expose. */
void lf_invalidate_frame(struct lf_state_t *state);
/* Reports a cursor position in ui coordinates. a non-finite position means
 * the cursor is unavailable, for example after the cursor leaves the window.
 */
void lf_cursor_pos_event(struct lf_state_t *state, float x, float y);
/* Reports a mouse button edge. it uses the most recently reported cursor
 * position, and the next pass processes the latest left press and its release.
 */
void lf_mouse_button_event(struct lf_state_t *state, uint8_t button,
                           bool pressed);
/* reports wheel steps at the most recently reported cursor position.
 * positive x scrolls left, and positive y scrolls up.
 */
void lf_scroll_event(struct lf_state_t *state, float x, float y);
/* Discards pending mouse edges and clears the captured press, for example
 * when the host suspends ui passes while minimized.
 */
void lf_cancel_mouse_input(struct lf_state_t *state);
/* Consumes a pending update request for a follow-up pass and returns the
 * value prior to consumption.
 */
bool lf_take_update_request(struct lf_state_t *state);
/* Loads a font face at the given pixel size. index zero is the default face.
 * runara font handles belong to the state and stay valid until teardown.
 */
void *lf_font_load(struct lf_state_t *state, const char *path, uint32_t size_px,
                   uint32_t face_index);
/* Selects a font loaded by this state for subsequent text. */
void lf_use_font(struct lf_state_t *state, void *font);
/* Returns the pending style for the next element */
struct lf_style_t *lf_next_style(struct lf_state_t *state);
void lf_set_next_style(struct lf_state_t *state, struct lf_style_t style);

/* Adds a button with default hover and hold shading and returns true on click.
 * The automatic identity combines the label with its position in the sequence
 * of automatic ids.
 */
bool lf_button(struct lf_state_t *state, const char *label);
/* Adds a button with an explicit id unique within the pass. Zero uses an
 * automatic id. Returns true on click.
 */
bool lf_button_id(struct lf_state_t *state, lf_id_t id, const char *label);
/* Adds a button and returns its current interaction. Options may be null.
 * The base colors come from the pending style, with white as the default
 * background. The default shade follows hover and hold on the current pass.
 * In aligned layouts, hits and event bounds use the last displayed frame.
 */
struct lf_interaction_t lf_button_ex(struct lf_state_t                *state,
                                     const char                       *label,
                                     const struct lf_button_options_t *options);

static inline float _lf_style_margin(struct lf_style_t *style, float value) {
  style->margin_left = style->margin_right = value;
  style->margin_top = style->margin_bottom = value;
  return value;
}

static inline float _lf_style_margin_x(struct lf_style_t *style, float value) {
  return style->margin_left = style->margin_right = value;
}

static inline float _lf_style_margin_y(struct lf_style_t *style, float value) {
  return style->margin_top = style->margin_bottom = value;
}

static inline float _lf_style_padding(struct lf_style_t *style, float value) {
  style->padding_left = style->padding_right = value;
  style->padding_top = style->padding_bottom = value;
  return value;
}

static inline float _lf_style_padding_x(struct lf_style_t *style, float value) {
  return style->padding_left = style->padding_right = value;
}

static inline float _lf_style_padding_y(struct lf_style_t *style, float value) {
  return style->padding_top = style->padding_bottom = value;
}

#define LF_STYLE_SET(field, style, value)     LF_STYLE_SET_##field(style, value)
#define LF_STYLE_SET_color(style, value)      ((style)->color = (value))
#define LF_STYLE_SET_text_color(style, value) ((style)->text_color = (value))
#define LF_STYLE_SET_corner_radius(style, value)                               \
  ((style)->corner_radius = (value))
#define LF_STYLE_SET_animated(style, value) ((style)->animated = (value))
#define LF_STYLE_SET_animation_func(style, value)                              \
  ((style)->animation_func = (value))
#define LF_STYLE_SET_animation_time(style, value)                              \
  ((style)->animation_time = (value))
#define LF_STYLE_SET_animation_id(style, value)                                \
  ((style)->animation_id = (value))
#define LF_STYLE_SET_direction(style, value)  ((style)->direction = (value))
#define LF_STYLE_SET_alignment(style, value)  ((style)->alignment = (value))
#define LF_STYLE_SET_sizing(style, value)     ((style)->sizing = (value))
#define LF_STYLE_SET_scrollable(style, value) ((style)->scrollable = (value))
#define LF_STYLE_SET_scrollbar_style(style, value)                             \
  ((style)->scrollbar_style = (value))
#define LF_STYLE_SET_scrollbar_options(style, value)                           \
  ((style)->scrollbar_options = (value))
#define LF_STYLE_SET_fixed_width(style, value) ((style)->fixed_width = (value))
#define LF_STYLE_SET_fixed_height(style, value)                                \
  ((style)->fixed_height = (value))
#define LF_STYLE_SET_fixed_size_percent(style, value)                          \
  ((style)->fixed_size_percent = (value))
#define LF_STYLE_SET_margin_left(style, value) ((style)->margin_left = (value))
#define LF_STYLE_SET_margin_right(style, value)                                \
  ((style)->margin_right = (value))
#define LF_STYLE_SET_margin_top(style, value) ((style)->margin_top = (value))
#define LF_STYLE_SET_margin_bottom(style, value)                               \
  ((style)->margin_bottom = (value))
#define LF_STYLE_SET_padding_left(style, value)                                \
  ((style)->padding_left = (value))
#define LF_STYLE_SET_padding_right(style, value)                               \
  ((style)->padding_right = (value))
#define LF_STYLE_SET_padding_top(style, value) ((style)->padding_top = (value))
#define LF_STYLE_SET_padding_bottom(style, value)                              \
  ((style)->padding_bottom = (value))
#define LF_STYLE_SET_margin(style, value)   _lf_style_margin((style), (value))
#define LF_STYLE_SET_margin_x(style, value) _lf_style_margin_x((style), (value))
#define LF_STYLE_SET_margin_y(style, value) _lf_style_margin_y((style), (value))
#define LF_STYLE_SET_padding(style, value)  _lf_style_padding((style), (value))
#define LF_STYLE_SET_padding_x(style, value)                                   \
  _lf_style_padding_x((style), (value))
#define LF_STYLE_SET_padding_y(style, value)                                   \
  _lf_style_padding_y((style), (value))

/* 'margin' and 'padding' fields set all four sides. 'margin_x'/'padding_x' sets
 * left and right, and '_y' sets top and bottom. later assignments override
 * earlier ones on matching sides.
 */
/* applies a setter to an existing style pointer, including event properties. */
#define LF_STYLE_EX(style, field, value) LF_STYLE_SET(field, (style), (value))
#define LF_STYLE(state, field, value)                                          \
  LF_STYLE_EX(lf_next_style(state), field, (value))
/* Begins the leif pass and applies the pending style to the root.
 * The canvas supplied by lf_resize_canvas is the root's parent for sizing.
 */
void lf_begin(struct lf_state_t *state);
/* Converts a position relative to the current container's content origin
 * to screen coordinates. Note that the root's margin and padding offset its
 * origin. alignment offsets are finalized when the parent container closes.
 */
struct lf_position_t lf_to_screen(const struct lf_state_t *state, float x,
                                  float y);
/* Queues text for lf_end.
 * NOTE: Keep the string valid and unchanged until lf_end.
 */
void lf_text(struct lf_state_t *state, const char *text);
/* begins a container. its content is clipped to the box inside its padding. */
void lf_div(struct lf_state_t *state);
/* resolves the div's final size and advances the parent layout. also returns
 * the resolved final size. its parent applies alignment when it closes. */
struct lf_rect_t lf_div_end(struct lf_state_t *state);
/* Retrieves the damage regions of the current frame.
 * An empty list means nothing changed, whereas NULL means full redraw.
 * lf_end passes this to the renderer's optional set_frame_damage callback.
 * Runara handles this automatically when enable_damage is set and a surface
 * is selected.
 */
const struct lf_damage_t *lf_get_damage_rects(struct lf_state_t *state);
/* Ends the leif pass and renders only if the queued drawing changed or the
 * last frame was invalidated. Returns true if it rendered anything and false if
 * nothing was rendered.
 */
bool lf_end(struct lf_state_t *state);

/* =============================================== */
/*               END PUBLIC API                    */
/* =============================================== */
#endif

/* the implementation is emitted in one source file with LEIF_IMPLEMENTATION. */
#if defined(LEIF_IMPLEMENTATION) && !defined(LEIF_IMPLEMENTATION_INCLUDED)
#define LEIF_IMPLEMENTATION_INCLUDED

#if (defined(LEIF_RUNARA) && LEIF_RUNARA) != LEIF_RUNARA_ENABLED
#error "configure LEIF_RUNARA before including the Leif declarations"
#endif

#if LEIF_RUNARA_ENABLED
#include <runara/runara.h>
#include <runara/text.h>
#endif

#include <errno.h>
#include <float.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#ifdef _WIN32
#include <direct.h>
#include <io.h>
#include <process.h>
#include <wchar.h>
#include <windows.h>

typedef wchar_t lf_log_path_char_t;
#define LF_LOG_PATH(s)     L##s
#define LF_LOG_PATH_FORMAT L"%ls"
#define LF_LOG_DIR_SUFFIX  L"\\leif\\logs"
#define LF_LOG_FILE_FORMAT L"\\leif-%ls-%ld.log"
#define LF_LOG_PATH_PRINT  swprintf
#define LF_LOG_PATH_TIME   wcsftime
#else
#include <unistd.h>
#ifdef __APPLE__
#include <mach/mach_time.h>
#elif defined(__linux__) && !defined(CLOCK_MONOTONIC)
/* Linux's clock id is part of its ABI even when strict libc modes hide it. */
#define LF_CLOCK_MONOTONIC 1
#if defined(__GLIBC__) && defined(__USE_TIME_BITS64) && __TIMESIZE == 32
extern int __REDIRECT_NTH(clock_gettime, (int clock_id, struct timespec *time),
                          __clock_gettime64);
#else
int clock_gettime(int clock_id, struct timespec *time);
#endif
#else
#define LF_CLOCK_MONOTONIC CLOCK_MONOTONIC
#endif

/* strict compiler modes can hide these declarations in libc headers. */
#if !defined(_POSIX_C_SOURCE) || _POSIX_C_SOURCE < 199506L
void flockfile(FILE *stream);
void funlockfile(FILE *stream);
#endif
#if !defined(_POSIX_C_SOURCE) && __STDC_VERSION__ < 202311L
#if defined(__GLIBC__) && defined(__USE_TIME_BITS64) && __TIMESIZE == 32
extern struct tm *__REDIRECT_NTH(localtime_r,
                                 (const time_t *time, struct tm *result),
                                 __localtime64_r);
#else
struct tm *localtime_r(const time_t *time, struct tm *result);
#endif
#endif

typedef char lf_log_path_char_t;
#define LF_LOG_PATH(s)     s
#define LF_LOG_PATH_FORMAT "%s"
#define LF_LOG_DIR_SUFFIX  "/leif/logs"
#define LF_LOG_FILE_FORMAT "/leif-%s-%ld.log"
#define LF_LOG_PATH_PRINT  snprintf
#define LF_LOG_PATH_TIME   strftime
#endif

/* the logging macros are only visible if defining LEIF_INTERNAL. */
#ifndef LEIF_INTERNAL
#define LEIF_INTERNAL
#define LEIF_UNDEF_INTERNAL
#endif

#ifdef LEIF_INTERNAL
#define LF_LOG(log, level, subsystem, ...)                                     \
  _lf_log_write(log, level, subsystem, __func__, __FILE__, __LINE__,           \
                __VA_ARGS__)
#define LF_INFO(log, subsystem, ...)                                           \
  LF_LOG(log, LF_LL_INFO, subsystem, __VA_ARGS__)
#define LF_WARN(log, subsystem, ...)                                           \
  LF_LOG(log, LF_LL_WARN, subsystem, __VA_ARGS__)
#define LF_ERROR(log, subsystem, ...)                                          \
  LF_LOG(log, LF_LL_ERROR, subsystem, __VA_ARGS__)
#define LF_FATAL(log, subsystem, ...)                                          \
  LF_LOG(log, LF_LL_FATAL, subsystem, __VA_ARGS__)
#endif

/* =============================================== */
/*             INTERNAL STRUCTS/ENUMS              */
/* =============================================== */

struct lf_log_t {
  FILE             *stream;
  lf_log_write_fn_t write_cb;
  bool              owns_stream;
  bool              verbose;
  bool              quiet;
};

#if LEIF_RUNARA_ENABLED
enum { LF_RUNARA_FONTS_PER_PAGE = 32 };

struct lf_runara_font_page_t {
  uint32_t              loaded;
  rn_text_font_handle_t handles[LF_RUNARA_FONTS_PER_PAGE];
};
#endif

struct lf_size_t {
  float width, height;
};

struct lf_text_metrics_t {
  struct lf_size_t size;
  bool             valid;
};

struct lf_element_box_t {
  struct lf_rect_t rect;
  float            wrap_width;
};

struct lf_layout_t {
  struct lf_position_t position, screen_origin;
  struct lf_rect_t     content;
  struct lf_size_t     scroll_extent;
  float                width, height;
  float                wrap_width; /* content width limit, or negative */
  struct lf_size_t     box_size;   /* negative axes size to content */
  struct lf_style_t    style;
  size_t               command_index;
  size_t               scroll_index; /* one-based */
  bool                 aligned; /* this layout or an ancestor aligns children */
};

enum lf_draw_command_type_t {
  LF_DRAW_COMMAND_TEXT,
  LF_DRAW_COMMAND_RECT,
  LF_DRAW_COMMAND_CONTAINER,
};

struct lf_draw_command_text_t {
  const char      *value;
  void            *font;
  float            wrap_width;
  struct lf_size_t size;
  struct lf_size_t outer_size;
  /* numbers of bytes when saving text, includes the \0 terminator. */
  size_t copy_size;
};

struct lf_draw_command_rect_t {
  float width, height, corner_radius;
  /* trailing commands outside the content clip */
  uint32_t overlay_count;
  /* exclusive end of a container's commands */
  size_t end_index;
  size_t scroll_index;
  /* local clip for the container's children */
  struct lf_rect_t content;
  /* size including margins, for alignment */
  struct lf_size_t       outer_size;
  struct lf_element_id_t id;

  bool aligned_interactive;
  bool hovered;
};

struct lf_draw_command_t {
  enum lf_draw_command_type_t type;
  struct lf_position_t        position;
  uint32_t                    color;

  struct lf_rect_t paint_bounds;

  union {
    struct lf_draw_command_text_t text;
    struct lf_draw_command_rect_t rect;
  } data;
};

struct lf_clip_scope_t {
  struct lf_rect_t rect;
  size_t           end_index;
};

struct lf_mouse_edges_t {
  struct lf_position_t press_pos, release_pos;
  bool                 pressed, released;
};

struct lf_scroll_axis_t {
  float                   offset, limit, travel, track_start, thumb_start;
  size_t                  thumb_command;
  struct lf_rect_t        thumb;
  struct lf_interaction_t interaction;
};

struct lf_scroll_t {
  struct lf_element_id_t  id;
  struct lf_rect_t        viewport;
  struct lf_scroll_axis_t axes[2];
};

struct lf_scroll_list_t {
  struct lf_scroll_t *items;
  size_t              count, capacity;
};

enum lf_animation_kind_t {
  LF_ANIMATION_ROOT,
  LF_ANIMATION_DIV,
  LF_ANIMATION_TEXT,
  LF_ANIMATION_BUTTON,
  LF_ANIMATION_SCROLLBAR,
};

struct lf_animation_t {
  struct lf_element_id_t   id;
  enum lf_animation_kind_t kind;
  uint64_t                 seen;
  struct lf_style_t        from, target;
  double                   started;
  bool                     active;
};

struct lf_state_t {
  struct lf_log_t                   log;
  struct lf_render_implementation_t render_impl;
  void                             *render_state;

  struct lf_position_t    cursor_pos, frame_cursor_pos;
  struct lf_mouse_edges_t mouse_edges, pending_mouse_edges;
  struct lf_element_id_t  active_element;
  size_t                  next_element_ordinal;
  bool                    active_element_seen;
  bool                    alignment_interactions;
  bool                    remember_frame;
  bool                    update_requested;
  struct lf_scroll_list_t scrolls, previous_scrolls;
  struct lf_element_id_t  scroll_drag_id;
  float                   scroll_drag_grab;
  uint32_t                scroll_drag_axis; /* one-based while captured */
  bool                    scrollbar_hovered, scrollbar_release;

  struct lf_animation_t *animations;
  size_t animation_count, animation_capacity, animation_seen_count,
      next_animation_ordinal;
  uint64_t animation_frame;
  double   animation_now, clock_scale;
  bool     animation_clock_read, animation_clock_started, animations_running;
  double (*animation_clock)(void *user_data);
  void *animation_clock_user_data;

  void    *current_font;
  uint32_t canvas_width, canvas_height;
  bool     canvas_sized;
  bool     clear_color_set;
  uint32_t clear_color;
  void (*present)(void *user_data);
  void *present_user_data;

  struct lf_layout_t layouts[128];
  size_t             layout_depth;
  size_t             skipped_divs;
  struct lf_style_t  next_style;

  struct lf_draw_command_t *draw_cmds;
  size_t                    draw_cmds_cap;
  size_t                    draw_cmds_num;
  bool                      draw_cmds_failed;
  bool                      rounded_rect_warned;

  struct lf_draw_command_t *previous_cmds;
  size_t                    previous_cmds_cap;
  size_t                    previous_cmds_num;
  char                     *previous_text;
  size_t                    previous_text_cap;
  bool                      reuse_text;
  bool                      frame_valid;

  struct lf_damage_rect_t damage_rects[LF_MAX_DAMAGE_RECTS];
  struct lf_damage_t      damage;
  bool                    full_damage;
  bool                    frame_prepared;

#if LEIF_RUNARA_ENABLED
  struct rn_state_t             *runara;
  struct rn_text_t              *runara_text;
  struct lf_runara_font_page_t **runara_font_pages;
  size_t                         runara_font_page_count;
  bool                           runara_frame_active;
  struct rn_damage_rect_t        runara_damage_rects[LF_MAX_DAMAGE_RECTS];
  void (*rounded_rect_override)(void *user, float x, float y, float width,
                                float height, float radius, uint32_t color);
  void *rounded_rect_user;
#endif
};

/* =============================================== */
/*                INTERNAL FUNCTIONS               */
/* =============================================== */

static bool _lf_log_localtime(struct tm *local) {
  time_t now = time(NULL);
#ifdef _WIN32
  return localtime_s(local, &now) == 0;
#else
  return localtime_r(&now, local) != NULL;
#endif
}

static void _lf_log_message(FILE *stream, enum lf_log_level_t level,
                            const char *subsystem, const char *function,
                            const char *file, int line, const char *format,
                            va_list args) {
  static const char *const names[] = {"INFO", "WARNING", "ERROR", "FATAL"};
  static const char *const colors[] = {"\033[1;36m", "\033[1;33m", "\033[1;31m",
                                       "\033[1;31m"};

  struct tm local;
  char      timebuf[9] = "00:00:00";
  if (_lf_log_localtime(&local))
    strftime(timebuf, sizeof(timebuf), "%H:%M:%S", &local);

  bool colorize = stream == stdout || stream == stderr;
#ifdef _WIN32
  if (colorize) {
    int   fd = _fileno(stream);
    DWORD mode;
    colorize = fd >= 0 && GetConsoleMode((HANDLE)_get_osfhandle(fd), &mode) &&
               (mode & ENABLE_VIRTUAL_TERMINAL_PROCESSING);
  }

  _lock_file(stream);
#else
  flockfile(stream);
#endif

  fprintf(stream, "[leif]: %s%s%s: %s%s%s: %s: ", colorize ? colors[level] : "",
          names[level], colorize ? "\033[0m" : "", colorize ? "\033[1;34m" : "",
          timebuf, colorize ? "\033[0m" : "", subsystem);
  if (level >= LF_LL_WARN)
    fprintf(stream, "%s (%s:%d): ", function, file, line);

  vfprintf(stream, format, args);
  fputc('\n', stream);
  fflush(stream);

#ifdef _WIN32
  _unlock_file(stream);
#else
  funlockfile(stream);
#endif
}

#if defined(__GNUC__) || defined(__clang__)
__attribute__((format(printf, 7, 8)))
#endif
static void _lf_log_write(const struct lf_log_t *log, enum lf_log_level_t level,
                          const char *subsystem, const char *function,
                          const char *file, int line, const char *format, ...) {
  if (!log->verbose && level < LF_LL_WARN)
    return;

  FILE *stream = log->stream;
  bool  console_stream = stream == stdout || stream == stderr;
  FILE *file_stream = console_stream ? NULL : stream;
  if (log->quiet && !file_stream)
    return;

  int     saved_errno = errno;
  va_list args;
  va_start(args, format);

  if (file_stream) {
    va_list copy;
    va_copy(copy, args);
    log->write_cb(file_stream, level, subsystem, function, file, line, format,
                  copy);
    va_end(copy);
  }

  if (!log->quiet) {
    FILE *console = level >= LF_LL_ERROR || stream == stderr ? stderr : stdout;
    log->write_cb(console, level, subsystem, function, file, line, format,
                  args);
  }

  va_end(args);
  errno = saved_errno;
}

static bool _lf_log_mkdir(const lf_log_path_char_t *path) {
#ifdef _WIN32
  if (_wmkdir(path) == 0)
    return true;

  struct _stat st;
  if (errno != EEXIST || _wstat(path, &st) != 0)
    return false;

  if ((st.st_mode & _S_IFMT) == _S_IFDIR)
    return true;
#else
  if (mkdir(path, 0755) == 0)
    return true;

  struct stat st;
  if (errno != EEXIST || stat(path, &st) != 0)
    return false;

  if (S_ISDIR(st.st_mode))
    return true;
#endif

  errno = ENOTDIR;
  return false;
}

static bool _lf_log_mkdirs(lf_log_path_char_t *path, lf_log_path_char_t *end) {
  if (_lf_log_mkdir(path))
    return true;

  if (errno != ENOENT)
    return false;

  lf_log_path_char_t *parent = end;
  while (parent > path && *parent != '/'
#ifdef _WIN32
         && *parent != '\\'
#endif
  ) {
    parent--;
  }

  if (parent == path)
    return false;

#ifdef _WIN32
  if (parent == path + 2 && path[1] == ':')
    return false;
#endif

  lf_log_path_char_t separator = *parent;
  *parent = '\0';
  bool ok = _lf_log_mkdirs(path, parent);
  *parent = separator;
  return ok && _lf_log_mkdir(path);
}

static bool _lf_log_open_file(struct lf_log_t *log) {
  const lf_log_path_char_t *suffix = LF_LOG_PATH("");
#ifdef _WIN32
  const wchar_t *base = _wgetenv(L"LOCALAPPDATA");
  if (!base || !*base) {
    base = _wgetenv(L"USERPROFILE");
    suffix = L"\\AppData\\Local";
  }

  if (!base || !*base) {
    errno = ENOENT;
    LF_ERROR(log, "LOG",
             "cannot locate the log directory without LOCALAPPDATA "
             "or USERPROFILE");
    return false;
  }

  long pid = (long)_getpid();
#else
  const char *base = getenv("XDG_STATE_HOME");
  if (!base || !*base) {
    base = getenv("HOME");
    suffix = "/.local/state";
  }

  if (!base || !*base) {
    errno = ENOENT;
    LF_ERROR(log, "LOG",
             "cannot locate the log directory without "
             "XDG_STATE_HOME or HOME");
    return false;
  }

  long pid = (long)getpid();
#endif

  lf_log_path_char_t path[4096];
  size_t             capacity = sizeof(path) / sizeof(*path);
  int                n = LF_LOG_PATH_PRINT(
      path, capacity, LF_LOG_PATH_FORMAT LF_LOG_PATH_FORMAT LF_LOG_DIR_SUFFIX,
      base, suffix);
  if (n < 0 || (size_t)n >= capacity) {
    errno = ENAMETOOLONG;
    LF_ERROR(log, "LOG", "log directory path is too long");
    return false;
  }

  struct tm          local;
  lf_log_path_char_t timestamp[32];
  if (!_lf_log_localtime(&local) ||
      !LF_LOG_PATH_TIME(timestamp, sizeof(timestamp) / sizeof(*timestamp),
                        LF_LOG_PATH("%Y-%m-%d-%H%M"), &local)) {
    errno = EOVERFLOW;
    LF_ERROR(log, "LOG", "cannot format the log file timestamp");
    return false;
  }

  size_t dir_len = (size_t)n;
  n = LF_LOG_PATH_PRINT(path + dir_len, capacity - dir_len, LF_LOG_FILE_FORMAT,
                        timestamp, pid);
  if (n < 0 || (size_t)n >= capacity - dir_len) {
    errno = ENAMETOOLONG;
    LF_ERROR(log, "LOG", "log file path is too long");
    return false;
  }

  lf_log_path_char_t separator = path[dir_len];
  path[dir_len] = '\0';
  bool created = _lf_log_mkdirs(path, path + dir_len);
  path[dir_len] = separator;
  if (!created) {
    LF_ERROR(log, "LOG", "cannot create the log directory: %s",
             strerror(errno));
    return false;
  }

#ifdef _WIN32
  log->stream = _wfopen(path, L"a");
#else
  log->stream = fopen(path, "a");
#endif
  if (!log->stream) {
    LF_ERROR(log, "LOG", "cannot open the log file: %s", strerror(errno));
    return false;
  }

  log->owns_stream = true;
  return true;
}

static void _lf_log_close(struct lf_log_t *log) {
  if (!log->owns_stream)
    return;

  FILE *file = log->stream;
  log->stream = NULL;
  log->owns_stream = false;
  if (fclose(file) != 0)
    LF_ERROR(log, "LOG", "cannot close the log file: %s", strerror(errno));
}

static const struct lf_style_t _lf_default_style = {
    .text_color = LF_BLACK,
    .alignment = LF_ALIGNMENT_HORZ_START | LF_ALIGNMENT_VERT_START,
    .animation_time = 0.15f,
    .animation_func = lf_animate_cubic_ease_out,
};

static struct lf_style_t _lf_take_next_style(struct lf_state_t *state) {
  struct lf_style_t style = state->next_style;
  state->next_style = _lf_default_style;
  return style;
}

static double _lf_animation_time(struct lf_state_t *state) {
  if (state->animation_clock_read)
    return state->animation_now;

  double now = NAN;
  if (state->animation_clock) {
    now = state->animation_clock(state->animation_clock_user_data);
  } else {
#ifdef _WIN32
    LARGE_INTEGER counter;
    if (state->clock_scale > 0 && QueryPerformanceCounter(&counter))
      now = (double)counter.QuadPart * state->clock_scale;
#elif defined(__APPLE__)
    if (state->clock_scale > 0)
      now = (double)mach_absolute_time() * state->clock_scale;
#else
    struct timespec time;
    if (clock_gettime(LF_CLOCK_MONOTONIC, &time) == 0)
      now = (double)time.tv_sec + (double)time.tv_nsec * 1e-9;
#endif
  }

  if (isfinite(now)) {
    if (state->animation_clock_started && now < state->animation_now)
      now = state->animation_now;

    state->animation_clock_started = true;
  }

  state->animation_clock_read = true;
  state->animation_now = now;
  return now;
}

static size_t _lf_animation_hash(struct lf_element_id_t   id,
                                 enum lf_animation_kind_t kind) {
  uint64_t hash = id.key ^
                  ((uint64_t)id.ordinal * UINT64_C(0x9e3779b97f4a7c15)) ^
                  ((uint64_t)kind * UINT64_C(0xbf58476d1ce4e5b9));
  hash = (hash ^ (hash >> 30)) * UINT64_C(0xbf58476d1ce4e5b9);
  hash = (hash ^ (hash >> 27)) * UINT64_C(0x94d049bb133111eb);
  return (size_t)(hash ^ (hash >> 31));
}

static struct lf_animation_t *
_lf_animation_slot(struct lf_animation_t *table, size_t capacity,
                   struct lf_element_id_t id, enum lf_animation_kind_t kind) {
  if (!capacity)
    return NULL;

  size_t index = _lf_animation_hash(id, kind) & (capacity - 1);
  while (table[index].seen &&
         (table[index].id.key != id.key ||
          table[index].id.ordinal != id.ordinal || table[index].kind != kind)) {
    index = (index + 1) & (capacity - 1);
  }

  return &table[index];
}

static bool _lf_animation_reserve(struct lf_state_t *state) {
  if (state->animation_count < state->animation_capacity / 2)
    return true;

  size_t max_capacity = SIZE_MAX / sizeof(*state->animations);
  if (state->animation_capacity > max_capacity / 2)
    return false;

  size_t capacity =
      state->animation_capacity ? state->animation_capacity * 2 : 8;
  struct lf_animation_t *table =
      (struct lf_animation_t *)calloc(capacity, sizeof(*table));
  if (!table)
    return false;

  for (size_t i = 0; i < state->animation_capacity; i++) {
    const struct lf_animation_t *entry = &state->animations[i];
    if (entry->seen)
      *_lf_animation_slot(table, capacity, entry->id, entry->kind) = *entry;
  }

  free(state->animations);
  state->animations = table;
  state->animation_capacity = capacity;
  return true;
}

static void _lf_animation_remove(struct lf_state_t *state, size_t index) {
  size_t mask = state->animation_capacity - 1;
  size_t hole = index, next = (index + 1) & mask;
  while (state->animations[next].seen) {
    const struct lf_animation_t *entry = &state->animations[next];
    size_t home = _lf_animation_hash(entry->id, entry->kind) & mask;
    if (((next - home) & mask) >= ((next - hole) & mask)) {
      state->animations[hole] = *entry;
      hole = next;
    }

    next = (next + 1) & mask;
  }

  state->animations[hole] = (struct lf_animation_t){0};
  state->animation_count--;
}

static struct lf_element_id_t
_lf_animation_identity(struct lf_state_t *state, const struct lf_style_t *style,
                       lf_id_t explicit_id) {
  size_t  ordinal = state->next_animation_ordinal++;
  lf_id_t key = explicit_id ? explicit_id : style->animation_id;
  return (struct lf_element_id_t){key, key ? 0 : ordinal};
}

static bool _lf_animation_float_diff(float a, float b) {
  return isfinite(a) && isfinite(b) && a != b;
}

static bool _lf_animation_diff(const struct lf_style_t *a,
                               const struct lf_style_t *b) {
  return a->color != b->color || a->text_color != b->text_color ||
         _lf_animation_float_diff(a->corner_radius, b->corner_radius) ||
         _lf_animation_float_diff(a->margin_left, b->margin_left) ||
         _lf_animation_float_diff(a->margin_right, b->margin_right) ||
         _lf_animation_float_diff(a->margin_top, b->margin_top) ||
         _lf_animation_float_diff(a->margin_bottom, b->margin_bottom) ||
         _lf_animation_float_diff(a->padding_left, b->padding_left) ||
         _lf_animation_float_diff(a->padding_right, b->padding_right) ||
         _lf_animation_float_diff(a->padding_top, b->padding_top) ||
         _lf_animation_float_diff(a->padding_bottom, b->padding_bottom) ||
         (a->fixed_width > 0 && b->fixed_width > 0 &&
          _lf_animation_float_diff(a->fixed_width, b->fixed_width)) ||
         (a->fixed_height > 0 && b->fixed_height > 0 &&
          _lf_animation_float_diff(a->fixed_height, b->fixed_height)) ||
         (a->fixed_size_percent > 0 && b->fixed_size_percent > 0 &&
          _lf_animation_float_diff(a->fixed_size_percent,
                                   b->fixed_size_percent));
}

static bool _lf_animation_target_matches(const struct lf_style_t *a,
                                         const struct lf_style_t *b) {
  return a->color == b->color && a->text_color == b->text_color &&
         a->corner_radius == b->corner_radius &&
         a->margin_left == b->margin_left &&
         a->margin_right == b->margin_right && a->margin_top == b->margin_top &&
         a->margin_bottom == b->margin_bottom &&
         a->padding_left == b->padding_left &&
         a->padding_right == b->padding_right &&
         a->padding_top == b->padding_top &&
         a->padding_bottom == b->padding_bottom &&
         a->fixed_width == b->fixed_width &&
         a->fixed_height == b->fixed_height &&
         a->fixed_size_percent == b->fixed_size_percent &&
         a->direction == b->direction && a->sizing == b->sizing &&
         a->alignment == b->alignment && a->scrollable == b->scrollable &&
         a->animation_time == b->animation_time &&
         a->animation_func == b->animation_func;
}

static float _lf_animation_lerp(float a, float b, float factor) {
  if (!isfinite(a) || !isfinite(b))
    return b;

  float value = a + (b - a) * factor;
  return isfinite(value) ? value : b;
}

static uint32_t _lf_animation_color(uint32_t a, uint32_t b, float factor) {
  uint32_t color = 0;
  for (uint32_t shift = 0; shift < 32; shift += 8) {
    float channel = _lf_animation_lerp((float)((a >> shift) & 0xff),
                                       (float)((b >> shift) & 0xff), factor);
    channel = fmaxf(0, fminf(255, channel));
    color |= (uint32_t)(channel + 0.5f) << shift;
  }

  return color;
}

static struct lf_style_t _lf_animation_sample(struct lf_animation_t *entry,
                                              double                 now) {
  if (!entry->active)
    return entry->target;

  double elapsed = now - entry->started;
  if (!isfinite(now) || elapsed >= entry->target.animation_time) {
    entry->active = false;
    return entry->target;
  }

  float progress =
      elapsed > 0 ? (float)(elapsed / entry->target.animation_time) : 0;
  float factor = progress > 0 ? entry->target.animation_func(progress) : 0;
  if (!isfinite(factor))
    factor = progress;

  const struct lf_style_t *from = &entry->from, *to = &entry->target;
  struct lf_style_t        style = *to;
  style.color = _lf_animation_color(from->color, to->color, factor);
  style.text_color =
      _lf_animation_color(from->text_color, to->text_color, factor);
  style.corner_radius =
      _lf_animation_lerp(from->corner_radius, to->corner_radius, factor);
  style.margin_left =
      _lf_animation_lerp(from->margin_left, to->margin_left, factor);
  style.margin_right =
      _lf_animation_lerp(from->margin_right, to->margin_right, factor);
  style.margin_top =
      _lf_animation_lerp(from->margin_top, to->margin_top, factor);
  style.margin_bottom =
      _lf_animation_lerp(from->margin_bottom, to->margin_bottom, factor);
  style.padding_left =
      _lf_animation_lerp(from->padding_left, to->padding_left, factor);
  style.padding_right =
      _lf_animation_lerp(from->padding_right, to->padding_right, factor);
  style.padding_top =
      _lf_animation_lerp(from->padding_top, to->padding_top, factor);
  style.padding_bottom =
      _lf_animation_lerp(from->padding_bottom, to->padding_bottom, factor);
  if (from->fixed_width > 0 && to->fixed_width > 0)
    style.fixed_width =
        _lf_animation_lerp(from->fixed_width, to->fixed_width, factor);

  if (from->fixed_height > 0 && to->fixed_height > 0)
    style.fixed_height =
        _lf_animation_lerp(from->fixed_height, to->fixed_height, factor);

  if (from->fixed_size_percent > 0 && to->fixed_size_percent > 0)
    style.fixed_size_percent = _lf_animation_lerp(
        from->fixed_size_percent, to->fixed_size_percent, factor);

  return style;
}

static struct lf_style_t _lf_animate_style(struct lf_state_t       *state,
                                           struct lf_element_id_t   id,
                                           enum lf_animation_kind_t kind,
                                           struct lf_style_t        target) {
  if (!(target.corner_radius > 0) || !isfinite(target.corner_radius))
    target.corner_radius = 0;

  if (!target.animated && !state->animation_count)
    return target;

  struct lf_animation_t *entry = _lf_animation_slot(
      state->animations, state->animation_capacity, id, kind);
  if (!target.animated) {
    if (entry && entry->seen) {
      if (entry->seen == state->animation_frame)
        state->animation_seen_count--;

      _lf_animation_remove(state, (size_t)(entry - state->animations));
    }

    return target;
  }

  if (!target.animation_func)
    target.animation_func = lf_animate_cubic_ease_out;

  if (!isfinite(target.animation_time) || target.animation_time < 0)
    target.animation_time = 0;

  const struct lf_style_t          *scrollbar_style = target.scrollbar_style;
  const struct lf_button_options_t *scrollbar_options =
      target.scrollbar_options;
  target.scrollbar_style = NULL;
  target.scrollbar_options = NULL;
  if (!entry || !entry->seen) {
    if (!_lf_animation_reserve(state)) {
      LF_ERROR(&state->log, "ANIMATION", "cannot allocate style animation");
      target.scrollbar_style = scrollbar_style;
      target.scrollbar_options = scrollbar_options;
      return target;
    }

    entry = _lf_animation_slot(state->animations, state->animation_capacity, id,
                               kind);
    *entry = (struct lf_animation_t){.id = id,
                                     .kind = kind,
                                     .seen = state->animation_frame,
                                     .from = target,
                                     .target = target};
    state->animation_count++;
    state->animation_seen_count++;
    target.scrollbar_style = scrollbar_style;
    target.scrollbar_options = scrollbar_options;
    return target;
  }

  bool changed = !_lf_animation_target_matches(&entry->target, &target);
  if (!entry->active && !changed) {
    if (entry->seen != state->animation_frame)
      state->animation_seen_count++;

    entry->seen = state->animation_frame;
    target.scrollbar_style = scrollbar_style;
    target.scrollbar_options = scrollbar_options;
    return target;
  }

  double            now = _lf_animation_time(state);
  struct lf_style_t current = _lf_animation_sample(entry, now);
  if (changed) {
    entry->from = current;
    entry->target = target;
    entry->started = now;
    entry->active = isfinite(now) && target.animation_time > 0 &&
                    _lf_animation_diff(&current, &target);
    current = _lf_animation_sample(entry, now);
  }

  if (entry->seen != state->animation_frame)
    state->animation_seen_count++;

  entry->seen = state->animation_frame;
  state->animations_running |= entry->active;
  current.scrollbar_style = scrollbar_style;
  current.scrollbar_options = scrollbar_options;
  return current;
}

static void _lf_finish_animations(struct lf_state_t *state) {
  if (state->animation_seen_count != state->animation_count) {
    for (size_t i = 0; i < state->animation_capacity;) {
      const struct lf_animation_t *entry = &state->animations[i];
      if (entry->seen && entry->seen != state->animation_frame) {
        _lf_animation_remove(state, i);
        continue;
      }

      i++;
    }
  }

  state->update_requested |= state->animations_running;
}

static lf_id_t _lf_element_key(const char *label) {
  lf_id_t hash = UINT64_C(14695981039346656037);
  if (label) {
    for (const uint8_t *p = (const uint8_t *)label; *p; p++) {
      hash = (hash ^ *p) * UINT64_C(1099511628211);
    }
  }

  return hash;
}

static bool _lf_point_intersects_rect(struct lf_position_t point,
                                      struct lf_rect_t     rect) {
  return point.x >= rect.x && point.x < rect.x + rect.width &&
         point.y >= rect.y && point.y < rect.y + rect.height;
}

static struct lf_rect_t _lf_content_box(const struct lf_style_t *style,
                                        float width, float height) {
  float left = fmaxf(0, style->padding_left);
  float top = fmaxf(0, style->padding_top);
  return (struct lf_rect_t){
      left,
      top,
      width < 0 ? -1 : fmaxf(0, width - left - fmaxf(0, style->padding_right)),
      height < 0 ? -1
                 : fmaxf(0, height - top - fmaxf(0, style->padding_bottom)),
  };
}

static bool _lf_hit_test(const struct lf_state_t *state,
                         struct lf_position_t point, struct lf_rect_t rect,
                         bool previous) {
  if (!_lf_point_intersects_rect(point, rect))
    return false;

  if (state->canvas_sized &&
      (point.x < 0 || point.y < 0 || point.x >= (float)state->canvas_width ||
       point.y >= (float)state->canvas_height))
    return false;

  for (size_t i = 0; i <= state->layout_depth; i++) {
    const struct lf_layout_t *layout = &state->layouts[i];
    const struct lf_rect_t   *content = &layout->content;
    float                     x = layout->position.x + content->x;
    float                     y = layout->position.y + content->y;
    if (previous) {
      size_t index = layout->command_index;
      if (index >= state->previous_cmds_num)
        return false;

      const struct lf_draw_command_t *command = &state->previous_cmds[index];
      const struct lf_draw_command_t *current = &state->draw_cmds[index];
      if (command->type != LF_DRAW_COMMAND_CONTAINER ||
          command->data.rect.id.key != current->data.rect.id.key ||
          command->data.rect.id.ordinal != current->data.rect.id.ordinal ||
          command->data.rect.end_index <= state->draw_cmds_num)
        return false;

      content = &command->data.rect.content;
      x = command->position.x + content->x;
      y = command->position.y + content->y;
    }

    if (point.x < x || point.y < y ||
        (content->width >= 0 && point.x >= x + content->width) ||
        (content->height >= 0 && point.y >= y + content->height))
      return false;
  }

  return true;
}

static struct lf_rect_t _lf_element_hit_bounds(const struct lf_state_t *state,
                                               struct lf_element_id_t   id,
                                               struct lf_rect_t bounds) {
  if (!state->layouts[state->layout_depth].aligned)
    return bounds;

  /* aligned positions are final at close; hits use the displayed frame. */
  size_t index = state->draw_cmds_num;
  if (index < state->previous_cmds_num) {
    const struct lf_draw_command_t *command = &state->previous_cmds[index];
    if (command->type == LF_DRAW_COMMAND_CONTAINER &&
        command->data.rect.id.key == id.key &&
        command->data.rect.id.ordinal == id.ordinal)
      return (struct lf_rect_t){command->position.x, command->position.y,
                                command->data.rect.width,
                                command->data.rect.height};
  }

  return (struct lf_rect_t){0};
}

static struct lf_interaction_t
_lf_element_interact(struct lf_state_t *state, struct lf_element_id_t *id,
                     const char *label, struct lf_rect_t rect, bool previous) {
  struct lf_interaction_t interaction = {
      /* hovered interactions can happen on all elements, including non-active
       * ones.
       */
      .hovered = !state->scrollbar_hovered && !state->scroll_drag_axis &&
                 _lf_hit_test(state, state->frame_cursor_pos, rect, previous),
  };

  bool pressed_and_hit =
      state->mouse_edges.pressed &&
      _lf_hit_test(state, state->mouse_edges.press_pos, rect, previous);

  if (!pressed_and_hit && state->active_element.ordinal != id->ordinal)
    return interaction;

  if (id->ordinal && !id->key)
    id->key = _lf_element_key(label);

  if (pressed_and_hit) {
    state->active_element = *id;
    state->mouse_edges.pressed = false;
  } else if (state->active_element.key != id->key) {
    return interaction;
  }

  state->active_element_seen = true;
  interaction.held = !state->mouse_edges.released &&
                     !state->scrollbar_hovered && !state->scroll_drag_axis;

  if (state->mouse_edges.released) {
    state->active_element = (struct lf_element_id_t){0};
    interaction.clicked =
        !state->scrollbar_release &&
        _lf_hit_test(state, state->mouse_edges.release_pos, rect, previous);
  }

  return interaction;
}

static uint32_t _lf_button_shade(uint32_t color, bool held) {
  uint32_t r = color >> 24;
  uint32_t g = (color >> 16) & 0xff;
  uint32_t b = (color >> 8) & 0xff;
  uint32_t amount = held ? 3 : 1;
  uint32_t target = 3 * r + 6 * g + b < 1280 ? 255 * amount : 0;
  uint32_t base = 16 - amount;
  r = (r * base + target) >> 4;
  g = (g * base + target) >> 4;
  b = (b * base + target) >> 4;
  return (r << 24) | (g << 16) | (b << 8) | (color & 0xff);
}

static struct lf_layout_t *_lf_layout_current(struct lf_state_t *state) {
  return &state->layouts[state->layout_depth];
}

static const struct lf_layout_t *
_lf_layout_current_const(const struct lf_state_t *state) {
  return &state->layouts[state->layout_depth];
}

static bool _lf_alignment_enabled(uint32_t alignment) {
  return alignment & (LF_ALIGNMENT_HORZ_CENTER | LF_ALIGNMENT_HORZ_END |
                      LF_ALIGNMENT_VERT_CENTER | LF_ALIGNMENT_VERT_END);
}

static float _lf_alignment_offset(uint32_t alignment, float available,
                                  float used, bool vertical) {
  float remaining = available - used;
  if (!(remaining > 0))
    return 0;

  if (alignment & (vertical ? LF_ALIGNMENT_VERT_END : LF_ALIGNMENT_HORZ_END))
    return remaining;

  if (alignment &
      (vertical ? LF_ALIGNMENT_VERT_CENTER : LF_ALIGNMENT_HORZ_CENTER))
    return remaining * 0.5f;

  return 0;
}

static void _lf_layout_align(struct lf_state_t        *state,
                             const struct lf_layout_t *layout, float width,
                             float height) {
  if (!_lf_alignment_enabled(layout->style.alignment))
    return;

  bool  vertical = layout->style.direction == LF_LAYOUT_VERTICAL;
  float x = _lf_alignment_offset(layout->style.alignment, layout->content.width,
                                 width, false);
  float y = _lf_alignment_offset(layout->style.alignment,
                                 layout->content.height, height, true);
  for (size_t i = layout->command_index + 1; i < state->draw_cmds_num;) {
    const struct lf_draw_command_t *child = &state->draw_cmds[i];
    bool                            text = child->type == LF_DRAW_COMMAND_TEXT;
    size_t           end = text ? i + 1 : child->data.rect.end_index;
    struct lf_size_t outer_size =
        text ? child->data.text.outer_size : child->data.rect.outer_size;
    float dx = x, dy = y;
    if (vertical)
      dx = _lf_alignment_offset(layout->style.alignment, layout->content.width,
                                outer_size.width, false);
    else
      dy = _lf_alignment_offset(layout->style.alignment, layout->content.height,
                                outer_size.height, true);

    if (dx || dy) {
      for (size_t j = i; j < end; j++) {
        state->draw_cmds[j].position.x += dx;
        state->draw_cmds[j].position.y += dy;
      }
    }

    i = end;
  }
}

static struct lf_position_t _lf_layout_place(const struct lf_layout_t *layout,
                                             const struct lf_style_t  *style) {
  struct lf_position_t position = {
      .x = style->margin_left,
      .y = style->margin_top,
  };
  if (layout->style.direction == LF_LAYOUT_VERTICAL)
    position.y += layout->height;
  else
    position.x += layout->width;

  return position;
}

static void _lf_layout_allocate(struct lf_layout_t *layout, float width,
                                float height, const struct lf_style_t *style) {
  if (layout->scroll_index) {
    /* margins between children affect placement; trailing margins are outside
     * the last content box. */
    struct lf_position_t position = _lf_layout_place(layout, style);
    layout->scroll_extent.width =
        fmaxf(layout->scroll_extent.width, position.x + width);
    layout->scroll_extent.height =
        fmaxf(layout->scroll_extent.height, position.y + height);
  }

  float total_width = style->margin_left + width + style->margin_right;
  float total_height = style->margin_top + height + style->margin_bottom;
  if (layout->style.direction == LF_LAYOUT_VERTICAL) {
    layout->height += total_height;
    if (total_width > layout->width)
      layout->width = total_width;
  } else {
    layout->width += total_width;
    if (total_height > layout->height)
      layout->height = total_height;
  }
}

static float _lf_fit_axis(float available, float used, float margins,
                          float fraction) {
  if (available < 0)
    return -1;

  if (fraction > 0) {
    float size = available * fraction;
    return isfinite(size) ? size : FLT_MAX;
  }

  float size = available - used - margins;
  return size > 0 ? size : 0;
}

static float _lf_fixed_axis(float value) {
  return value > 0 && isfinite(value) ? value : -1;
}

static float _lf_layout_remaining_width(const struct lf_layout_t *layout,
                                        const struct lf_style_t  *style) {
  if (layout->style.scrollable)
    return -1;

  float used =
      layout->style.direction == LF_LAYOUT_HORIZONTAL ? layout->width : 0;
  return _lf_fit_axis(layout->wrap_width, used,
                      style->margin_left + style->margin_right, 0);
}

static float _lf_layout_wrap_width(const struct lf_state_t  *state,
                                   const struct lf_layout_t *parent,
                                   const struct lf_style_t  *style,
                                   float                     width) {
  if (width < 0) {
    /* fit-content layouts inherit a limit from the available horizontal space
     */
    if (parent) {
      width = _lf_layout_remaining_width(parent, style);
    } else if (state->canvas_sized) {
      width = _lf_fit_axis((float)state->canvas_width, 0,
                           style->margin_left + style->margin_right, 0);
    }
  }

  return _lf_fit_axis(width, 0, style->padding_left + style->padding_right, 0);
}

static struct lf_size_t _lf_layout_box_size(const struct lf_state_t  *state,
                                            const struct lf_layout_t *parent,
                                            const struct lf_style_t  *style) {
  if (!parent && state->canvas_sized &&
      (!state->canvas_width || !state->canvas_height))
    return (struct lf_size_t){0};

  struct lf_size_t fixed = {_lf_fixed_axis(style->fixed_width),
                            _lf_fixed_axis(style->fixed_height)};
  if (fixed.width > 0 && fixed.height > 0)
    return fixed;

  float percent = style->fixed_size_percent;
  float fraction = percent > 0 && isfinite(percent) ? percent / 100.0f : 0;
  if (!fraction && style->sizing == LF_SIZING_FIT_CONTENT)
    return fixed;

  struct lf_size_t available = {-1, -1};
  struct lf_size_t used = {0};
  if (parent) {
    available = parent->box_size;
    if (available.width >= 0) {
      float width = available.width - parent->style.padding_left -
                    parent->style.padding_right;
      available.width = width > 0 ? width : 0;
    }

    if (available.height >= 0) {
      float height = available.height - parent->style.padding_top -
                     parent->style.padding_bottom;
      available.height = height > 0 ? height : 0;
    }

    if (parent->style.direction == LF_LAYOUT_VERTICAL)
      used.height = parent->height;
    else
      used.width = parent->width;
  } else if (state->canvas_sized) {
    available = (struct lf_size_t){(float)state->canvas_width,
                                   (float)state->canvas_height};
  }

  return (struct lf_size_t){
      .width = fixed.width > 0
                   ? fixed.width
                   : _lf_fit_axis(available.width, used.width,
                                  style->margin_left + style->margin_right,
                                  fraction),
      .height = fixed.height > 0
                    ? fixed.height
                    : _lf_fit_axis(available.height, used.height,
                                   style->margin_top + style->margin_bottom,
                                   fraction),
  };
}

static float _lf_text_wrap_width(const struct lf_state_t *state,
                                 float                    available) {
  const struct lf_render_implementation_t *render = &state->render_impl;
  return render->measure_text_wrapped && render->render_text_wrapped &&
                 available > 0 && isfinite(available)
             ? available
             : 0;
}

static struct lf_text_metrics_t _lf_measure_text(const struct lf_state_t *state,
                                                 const char *text, void *font,
                                                 float wrap_width) {
  struct lf_text_metrics_t metrics = {0};
  if (!text || !*text)
    return metrics;

  if (!font) {
    LF_ERROR(&state->log, "UI",
             "trying to render text without a currently selected font");
    return metrics;
  }

  const struct lf_render_implementation_t *render = &state->render_impl;
  if (wrap_width > 0) {
    render->measure_text_wrapped(state->render_state, text, font, wrap_width,
                                 &metrics.size.width, &metrics.size.height);
  } else {
    render->measure_text(state->render_state, text, font, &metrics.size.width,
                         &metrics.size.height);
  }

  float width = metrics.size.width, height = metrics.size.height;
  if (!isfinite(width) || !isfinite(height) || width < 0 || height <= 0)
    return metrics;

  if (wrap_width > 0 && width > wrap_width)
    metrics.size.width = wrap_width;

  metrics.valid = true;
  return metrics;
}

static struct lf_element_box_t _lf_element_box(const struct lf_state_t *state,
                                               const struct lf_style_t *style) {
  const struct lf_layout_t *parent = _lf_layout_current_const(state);
  struct lf_position_t      position = _lf_layout_place(parent, style);
  struct lf_size_t          size = _lf_layout_box_size(state, parent, style);
  return (struct lf_element_box_t){
      .rect = {parent->screen_origin.x + position.x,
               parent->screen_origin.y + position.y, size.width, size.height},
      .wrap_width = _lf_text_wrap_width(
          state, _lf_layout_wrap_width(state, parent, style, size.width)),
  };
}

static struct lf_rect_t _lf_element_bounds(struct lf_rect_t         rect,
                                           const struct lf_style_t *style,
                                           struct lf_text_metrics_t text) {
  if (rect.width < 0)
    rect.width = style->padding_left + (text.valid ? text.size.width : 0) +
                 style->padding_right;

  if (rect.height < 0)
    rect.height = style->padding_top + (text.valid ? text.size.height : 0) +
                  style->padding_bottom;

  return rect;
}

static struct lf_draw_command_t *
_lf_draw_commands_alloc(struct lf_state_t *state, size_t count) {
  size_t index = state->draw_cmds_num;
  if (count > state->draw_cmds_cap - index) {
    size_t max_cap = SIZE_MAX / sizeof(*state->draw_cmds);
    if (count > max_cap - index) {
      LF_ERROR(&state->log, "UI", "draw command capacity exceeded");
      state->draw_cmds_failed = true;
      return NULL;
    }

    size_t cap = state->draw_cmds_cap ? state->draw_cmds_cap * 2 : 32;
    if (cap > max_cap)
      cap = max_cap;

    if (cap < index + count)
      cap = index + count;

    struct lf_draw_command_t *commands = (struct lf_draw_command_t *)realloc(
        state->draw_cmds, cap * sizeof(*commands));
    if (!commands) {
      LF_ERROR(&state->log, "UI", "cannot allocate draw commands");
      state->draw_cmds_failed = true;
      return NULL;
    }

    state->draw_cmds = commands;
    state->draw_cmds_cap = cap;
  }

  state->draw_cmds_num += count;
  return &state->draw_cmds[index];
}

static bool _lf_has_background(const struct lf_state_t *state, uint32_t color) {
  return (color & 0xff) && state->render_impl.render_rect;
}

static bool _lf_button_feedback(struct lf_element_event_t        *event,
                                const struct lf_button_options_t *options) {
  struct lf_state_t      *state = event->state;
  struct lf_interaction_t interaction = event->interaction;

  lf_event_callback_t on_click =
      options && interaction.clicked ? options->on_click : NULL;
  lf_event_callback_t on_hover =
      options && interaction.hovered ? options->on_hover : NULL;
  lf_event_callback_t on_hold =
      options && interaction.held ? options->on_hold : NULL;
  void *user_data = options ? options->user_data : NULL;

  bool has_callback = on_click || on_hover || on_hold;
  if (has_callback && event->id.ordinal && !event->id.key)
    event->id.key = _lf_element_key(event->properties.text);

  uint32_t *color = &event->properties.style.color;
  if (interaction.hovered) {
    if (on_hover) {
      event->type = LF_EVENT_HOVER;
      on_hover(user_data, event);
    } else if ((!interaction.held || on_hold) &&
               _lf_has_background(state, *color)) {
      *color = _lf_button_shade(*color, false);
    }
  }

  if (interaction.held) {
    if (on_hold) {
      event->type = LF_EVENT_HOLD;
      on_hold(user_data, event);
    } else if (interaction.hovered && _lf_has_background(state, *color)) {
      *color = _lf_button_shade(*color, true);
    }
  }

  if (on_click) {
    event->type = LF_EVENT_CLICK;
    on_click(user_data, event);
    state->update_requested = true;
  }

  return has_callback;
}

static struct lf_draw_command_t _lf_rect_command(struct lf_position_t position,
                                                 float width, float height,
                                                 float    corner_radius,
                                                 uint32_t color) {
  struct lf_draw_command_rect_t rect = {
      .width = width,
      .height = height,
      .corner_radius = corner_radius > 0
                           ? fminf(corner_radius, fminf(width, height) * 0.5f)
                           : 0};

  return (struct lf_draw_command_t){
      .type = LF_DRAW_COMMAND_RECT,
      .position = position,
      .color = color,
      .data = {.rect = rect},
  };
}

static struct lf_draw_command_t
_lf_text_command(struct lf_position_t position, const char *text, void *font,
                 float wrap_width, uint32_t color, struct lf_size_t size) {
  struct lf_draw_command_text_t text_cmd = {
      .value = text, .font = font, .wrap_width = wrap_width, .size = size};

  return (struct lf_draw_command_t){.type = LF_DRAW_COMMAND_TEXT,
                                    .position = position,
                                    .color = color,
                                    .data = {.text = text_cmd}};
}

static struct lf_draw_command_t *
_lf_queue_element(struct lf_state_t                    *state,
                  const struct lf_element_properties_t *properties,
                  struct lf_rect_t bounds, float wrap_width,
                  struct lf_text_metrics_t text, struct lf_element_id_t id) {

  bool                     has_text = text.valid;
  const struct lf_style_t *style = &properties->style;
  struct lf_layout_t      *parent = _lf_layout_current(state);
  _lf_layout_allocate(parent, bounds.width, bounds.height, style);

  if (parent->command_index == SIZE_MAX ||
      (!has_text && !_lf_has_background(state, style->color)))
    return NULL;

  size_t                    n_cmds = has_text ? 2 : 1;
  struct lf_draw_command_t *commands = _lf_draw_commands_alloc(state, n_cmds);
  if (!commands)
    return NULL;

  commands[0] =
      _lf_rect_command((struct lf_position_t){bounds.x, bounds.y}, bounds.width,
                       bounds.height, style->corner_radius, style->color);
  commands[0].type = LF_DRAW_COMMAND_CONTAINER;
  commands[0].data.rect.end_index = state->draw_cmds_num;
  commands[0].data.rect.id = id;
  commands[0].data.rect.content =
      (struct lf_rect_t){0, 0, bounds.width, bounds.height};
  commands[0].data.rect.outer_size = (struct lf_size_t){
      style->margin_left + bounds.width + style->margin_right,
      style->margin_top + bounds.height + style->margin_bottom};
  if (has_text) {
    struct lf_position_t position = {bounds.x + style->padding_left,
                                     bounds.y + style->padding_top};
    struct lf_rect_t     content =
        _lf_content_box(style, bounds.width, bounds.height);
    position.x += _lf_alignment_offset(style->alignment, content.width,
                                       text.size.width, false);
    position.y += _lf_alignment_offset(style->alignment, content.height,
                                       text.size.height, true);
    commands[1] = _lf_text_command(position, properties->text, properties->font,
                                   wrap_width, style->text_color, text.size);
  }

  return commands;
}

static struct lf_scroll_t *_lf_scroll_find(struct lf_scroll_list_t *list,
                                           struct lf_element_id_t   id,
                                           size_t                   hint) {
  if (hint < list->count && list->items[hint].id.key == id.key &&
      list->items[hint].id.ordinal == id.ordinal)
    return &list->items[hint];

  for (size_t i = 0; i < list->count; i++) {
    if (list->items[i].id.key == id.key &&
        list->items[i].id.ordinal == id.ordinal)
      return &list->items[i];
  }

  return NULL;
}

static void _lf_scroll_open(struct lf_state_t     *state,
                            struct lf_layout_t    *layout,
                            struct lf_element_id_t id) {
  struct lf_scroll_list_t *list = &state->scrolls;
  if (list->count == list->capacity) {
    size_t max_capacity = SIZE_MAX / sizeof(*list->items);
    if (list->capacity > max_capacity / 2)
      return;

    size_t              capacity = list->capacity ? list->capacity * 2 : 8;
    struct lf_scroll_t *items =
        (struct lf_scroll_t *)realloc(list->items, capacity * sizeof(*items));
    if (!items) {
      LF_ERROR(&state->log, "LAYOUT", "cannot allocate scrollable div");
      return;
    }

    list->items = items;
    list->capacity = capacity;
  }

  const struct lf_scroll_t *previous =
      _lf_scroll_find(&state->previous_scrolls, id, list->count);
  struct lf_scroll_t scroll = {.id = id};
  if (previous) {
    scroll.axes[0].offset = previous->axes[0].offset;
    scroll.axes[1].offset = previous->axes[1].offset;
    scroll.axes[0].interaction = previous->axes[0].interaction;
    scroll.axes[1].interaction = previous->axes[1].interaction;
    layout->screen_origin.x -= scroll.axes[0].offset;
    layout->screen_origin.y -= scroll.axes[1].offset;
  }

  list->items[list->count++] = scroll;
  layout->scroll_index = list->count;
}

static float _lf_scroll_clamp(float offset, float limit) {
  return fminf(fmaxf(offset, 0), limit);
}

static void _lf_scroll_thumb(struct lf_state_t                *state,
                             struct lf_scroll_t               *scroll,
                             const struct lf_style_t          *style,
                             const struct lf_button_options_t *options,
                             bool vertical, struct lf_rect_t track,
                             float viewport_length) {
  struct lf_scroll_axis_t *axis = &scroll->axes[vertical];
  float                    length = vertical ? track.height : track.width;
  float                    thickness = vertical ? track.width : track.height;
  if (!(axis->limit > 0 && length > 0 && thickness > 0 &&
        _lf_has_background(state, style->color)))
    return;

  float thumb =
      fmaxf(fminf(12, length * 0.75f),
            length * (viewport_length / (viewport_length + axis->limit)));
  axis->travel = length - thumb;
  float                start = axis->travel * (axis->offset / axis->limit);
  struct lf_position_t position = {track.x, track.y};
  if (vertical)
    position.y += start;
  else
    position.x += start;

  float width = vertical ? thickness : thumb,
        height = vertical ? thumb : thickness;
  uint32_t                color = style->color;
  float                   radius = style->corner_radius;
  struct lf_interaction_t interaction = axis->interaction;
  if (interaction.hovered || interaction.held || interaction.clicked) {
    struct lf_element_event_t event = {
        .state = state,
        .id = options && options->id ? (struct lf_element_id_t){options->id, 0}
                                     : scroll->id,
        .interaction = interaction,
        .bounds = {position.x, position.y, width, height},
        .properties = {.style = *style},
        .scrollbar_axis =
            vertical ? LF_SCROLLBAR_VERTICAL : LF_SCROLLBAR_HORIZONTAL,
    };
    _lf_button_feedback(&event, options);
    color = event.properties.style.color;
    radius = event.properties.style.corner_radius;
  }

  struct lf_draw_command_t *command = _lf_draw_commands_alloc(state, 1);
  if (command) {
    axis->thumb_command = state->draw_cmds_num;
    *command = _lf_rect_command(position, width, height, radius, color);
  }
}

static void _lf_scroll_close(struct lf_state_t  *state,
                             struct lf_layout_t *layout) {
  struct lf_scroll_t *scroll = &state->scrolls.items[layout->scroll_index - 1];
  const struct lf_style_t *style = &layout->style;
  float                    width = layout->width, height = layout->height;

  scroll->axes[0].limit =
      fmaxf(0, layout->scroll_extent.width - layout->content.width);
  scroll->axes[1].limit =
      fmaxf(0, layout->scroll_extent.height - layout->content.height);

  float x = _lf_scroll_clamp(scroll->axes[0].offset, scroll->axes[0].limit);
  float y = _lf_scroll_clamp(scroll->axes[1].offset, scroll->axes[1].limit);
  float dx = scroll->axes[0].offset - x, dy = scroll->axes[1].offset - y;

  scroll->axes[0].offset = x;
  scroll->axes[1].offset = y;

  if (dx || dy) {
    for (size_t i = layout->command_index + 1; i < state->draw_cmds_num; i++) {
      state->draw_cmds[i].position.x += dx;
      state->draw_cmds[i].position.y += dy;
    }

    layout->screen_origin.x += dx;
    layout->screen_origin.y += dy;
    state->update_requested = true;
  }

  if (!scroll->axes[0].limit && !scroll->axes[1].limit)
    return;

  struct lf_style_t bar =
      style->scrollbar_style ? *style->scrollbar_style : (struct lf_style_t){0};
  if (!bar.color)
    bar.color = UINT32_C(0xd3d3d3ff);

  if (style->scrollbar_style)
    bar = _lf_animate_style(state, scroll->id, LF_ANIMATION_SCROLLBAR, bar);

  float left = fmaxf(0, bar.margin_left + bar.padding_left);
  float right = fmaxf(0, bar.margin_right + bar.padding_right);
  float top = fmaxf(0, bar.margin_top + bar.padding_top);
  float bottom = fmaxf(0, bar.margin_bottom + bar.padding_bottom);
  const struct lf_position_t position = layout->position;
  float                      inner_width = fmaxf(0, width - left - right);
  float                      inner_height = fmaxf(0, height - top - bottom);
  float                      fraction =
      isfinite(bar.fixed_size_percent) ? bar.fixed_size_percent / 100 : 0;
  float fixed_width = _lf_fixed_axis(bar.fixed_width);
  float fixed_height = _lf_fixed_axis(bar.fixed_height);
  float w = fminf(inner_width, fixed_width > 0 ? fixed_width
                               : fraction > 0  ? width * fraction
                                               : 8);
  float h = fminf(inner_height, fixed_height > 0 ? fixed_height
                                : fraction > 0   ? height * fraction
                                                 : 8);
  if (scroll->axes[0].limit > 0 && scroll->axes[1].limit > 0) {
    w = fminf(w, inner_width * 0.5f);
    h = fminf(h, inner_height * 0.5f);
  }

  _lf_scroll_thumb(
      state, scroll, &bar, style->scrollbar_options, false,
      (struct lf_rect_t){position.x + left, position.y + height - bottom - h,
                         inner_width - (scroll->axes[1].limit > 0 ? w : 0), h},
      layout->content.width);
  _lf_scroll_thumb(
      state, scroll, &bar, style->scrollbar_options, true,
      (struct lf_rect_t){position.x + width - right - w, position.y + top, w,
                         inner_height - (scroll->axes[0].limit > 0 ? h : 0)},
      layout->content.height);
}

static void _lf_layout_open(struct lf_state_t       *state,
                            struct lf_position_t     position,
                            const struct lf_style_t *style,
                            struct lf_element_id_t   id) {
  const struct lf_layout_t *parent =
      state->layout_depth ? &state->layouts[state->layout_depth - 1] : NULL;
  size_t command_index = SIZE_MAX;
  if (!parent || parent->command_index != SIZE_MAX) {
    size_t                    index = state->draw_cmds_num;
    struct lf_draw_command_t *command = _lf_draw_commands_alloc(state, 1);
    if (command) {
      *command = (struct lf_draw_command_t){.type = LF_DRAW_COMMAND_CONTAINER,
                                            .position = position,
                                            .color = style->color,
                                            .data = {.rect = {.id = id}}};
      command_index = index;
    }
  }

  struct lf_size_t box_size = _lf_layout_box_size(state, parent, style);
  *_lf_layout_current(state) = (struct lf_layout_t){
      .position = position,
      .screen_origin = {.x = position.x + style->padding_left,
                        .y = position.y + style->padding_top},
      .content = _lf_content_box(style, box_size.width, box_size.height),
      .wrap_width = _lf_layout_wrap_width(state, parent, style, box_size.width),
      .box_size = box_size,
      .style = *style,
      .command_index = command_index,
      .aligned = (parent && parent->aligned) ||
                 _lf_alignment_enabled(style->alignment),
  };

  if (style->scrollable && command_index != SIZE_MAX)
    _lf_scroll_open(state, _lf_layout_current(state), id);
}

static void _lf_layout_close(struct lf_state_t  *state,
                             struct lf_layout_t *layout) {
  const struct lf_style_t *style = &layout->style;
  float content_width = layout->width, content_height = layout->height;
  layout->width =
      layout->box_size.width >= 0
          ? layout->box_size.width
          : style->padding_left + content_width + style->padding_right;
  layout->height =
      layout->box_size.height >= 0
          ? layout->box_size.height
          : style->padding_top + content_height + style->padding_bottom;
  if (layout->command_index != SIZE_MAX) {
    if (layout->box_size.width < 0 || layout->box_size.height < 0)
      layout->content = _lf_content_box(style, layout->width, layout->height);

    _lf_layout_align(state, layout, content_width, content_height);
    size_t content_end = state->draw_cmds_num;

    if (layout->scroll_index)
      _lf_scroll_close(state, layout);

    struct lf_draw_command_t *command =
        &state->draw_cmds[layout->command_index];

    if (state->draw_cmds_num == layout->command_index + 1 &&
        !_lf_has_background(state, command->color) && !layout->scroll_index) {
      state->draw_cmds_num--;
      return;
    }

    command->data.rect.width = layout->width;
    command->data.rect.height = layout->height;
    command->data.rect.corner_radius =
        style->corner_radius > 0
            ? fminf(style->corner_radius,
                    fminf(layout->width, layout->height) * 0.5f)
            : 0;
    command->data.rect.end_index = state->draw_cmds_num;
    command->data.rect.scroll_index = layout->scroll_index;
    command->data.rect.content = layout->content;
    command->data.rect.outer_size = (struct lf_size_t){
        style->margin_left + layout->width + style->margin_right,
        style->margin_top + layout->height + style->margin_bottom};
    command->data.rect.overlay_count =
        (uint32_t)(state->draw_cmds_num - content_end);
  }
}

static bool _lf_clip_rect(struct lf_rect_t       *rect,
                          const struct lf_rect_t *clip) {
  if (!(rect->width > 0 && rect->height > 0))
    return false;

  if (clip) {
    float right = rect->x + rect->width;
    float bottom = rect->y + rect->height;
    float clip_right = clip->x + clip->width;
    float clip_bottom = clip->y + clip->height;
    if (rect->x < clip->x || rect->y < clip->y || right > clip_right ||
        bottom > clip_bottom) {
      rect->x = rect->x < clip->x ? clip->x : rect->x;
      rect->y = rect->y < clip->y ? clip->y : rect->y;
      rect->width = (right > clip_right ? clip_right : right) - rect->x;
      rect->height = (bottom > clip_bottom ? clip_bottom : bottom) - rect->y;
    }
  }

  return rect->width > 0 && rect->height > 0;
}

static bool _lf_rect_matches(struct lf_rect_t a, struct lf_rect_t b) {
  return a.x == b.x && a.y == b.y && a.width == b.width && a.height == b.height;
}

static bool _lf_command_geometry_matches(const struct lf_draw_command_t *a,
                                         const struct lf_draw_command_t *b) {
  if (a->type != b->type || a->position.x != b->position.x ||
      a->position.y != b->position.y)
    return false;

  if (a->type == LF_DRAW_COMMAND_TEXT) {
    return a->data.text.font == b->data.text.font &&
           a->data.text.wrap_width == b->data.text.wrap_width &&
           a->data.text.size.width == b->data.text.size.width &&
           a->data.text.size.height == b->data.text.size.height;
  }

  return a->data.rect.width == b->data.rect.width &&
         a->data.rect.height == b->data.rect.height &&
         a->data.rect.corner_radius == b->data.rect.corner_radius;
}

static bool
_lf_background_visibility_changed(const struct lf_state_t        *state,
                                  const struct lf_draw_command_t *a,
                                  const struct lf_draw_command_t *b) {
  return a->type != LF_DRAW_COMMAND_TEXT &&
         _lf_has_background(state, a->color) !=
             _lf_has_background(state, b->color);
}

static const struct lf_rect_t *
_lf_command_clip(const struct lf_draw_command_t *command, size_t index,
                 struct lf_clip_scope_t *scopes, size_t *depth,
                 const struct lf_rect_t *canvas_clip) {
  while (*depth && scopes[*depth - 1].end_index <= index) {
    (*depth)--;
  }

  const struct lf_rect_t *clip =
      *depth ? &scopes[*depth - 1].rect : canvas_clip;
  if (command->type == LF_DRAW_COMMAND_CONTAINER) {
    size_t end =
        command->data.rect.end_index - command->data.rect.overlay_count;
    if (end > index + 1) {
      struct lf_rect_t rect = command->data.rect.content;
      rect.x += command->position.x;
      rect.y += command->position.y;
      if (!_lf_clip_rect(&rect, clip))
        rect = (struct lf_rect_t){0};

      scopes[(*depth)++] = (struct lf_clip_scope_t){rect, end};
    }
  }

  return clip;
}

static void _lf_scroll_prepare(struct lf_state_t *state) {
  size_t remaining = state->scrolls.count;
  if (!remaining)
    return;

  struct lf_clip_scope_t
         scopes[sizeof(state->layouts) / sizeof(*state->layouts)];
  size_t depth = 0;
  const struct lf_rect_t  canvas = {0, 0, (float)state->canvas_width,
                                    (float)state->canvas_height};
  const struct lf_rect_t *canvas_clip = state->canvas_sized ? &canvas : NULL;
  for (size_t i = 0; i < state->draw_cmds_num && remaining; i++) {
    const struct lf_draw_command_t *command = &state->draw_cmds[i];
    const struct lf_rect_t         *clip =
        _lf_command_clip(command, i, scopes, &depth, canvas_clip);
    if (command->type != LF_DRAW_COMMAND_CONTAINER ||
        !command->data.rect.scroll_index)
      continue;

    remaining--;
    struct lf_scroll_t *scroll =
        &state->scrolls.items[command->data.rect.scroll_index - 1];
    struct lf_rect_t viewport = {command->position.x, command->position.y,
                                 command->data.rect.width,
                                 command->data.rect.height};
    if (!_lf_clip_rect(&viewport, clip))
      continue;

    scroll->viewport = viewport;
    for (uint32_t j = 0; j < 2; j++) {
      struct lf_scroll_axis_t *axis = &scroll->axes[j];
      if (!axis->thumb_command)
        continue;

      const struct lf_draw_command_t *thumb =
          &state->draw_cmds[axis->thumb_command - 1];
      struct lf_rect_t rect = {thumb->position.x, thumb->position.y,
                               thumb->data.rect.width, thumb->data.rect.height};
      axis->thumb_start = j ? rect.y : rect.x;
      axis->track_start =
          axis->thumb_start - axis->travel * (axis->offset / axis->limit);
      if (_lf_clip_rect(&rect, &viewport))
        axis->thumb = rect;
    }
  }
}

static struct lf_scroll_t *_lf_scrollbar_at(struct lf_scroll_list_t *list,
                                            struct lf_position_t     point,
                                            uint32_t                *hit_axis) {
  struct lf_scroll_t *scroll = NULL;
  size_t              top_command = 0;
  for (size_t i = 0; i < list->count; i++) {
    struct lf_scroll_t *candidate = &list->items[i];
    if (!_lf_point_intersects_rect(point, candidate->viewport))
      continue;

    for (uint32_t j = 0; j < 2; j++) {
      const struct lf_scroll_axis_t *axis = &candidate->axes[j];
      if (axis->thumb_command > top_command &&
          _lf_point_intersects_rect(point, axis->thumb)) {
        scroll = candidate;
        top_command = axis->thumb_command;
        *hit_axis = j;
      }
    }
  }

  return scroll;
}

static void _lf_scroll_input(struct lf_state_t *state) {
  struct lf_mouse_edges_t *edges = &state->mouse_edges;
  for (size_t i = 0; i < state->scrolls.count; i++) {
    state->scrolls.items[i].axes[0].interaction = (struct lf_interaction_t){0};
    state->scrolls.items[i].axes[1].interaction = (struct lf_interaction_t){0};
  }

  uint32_t            hover_axis = 0, release_axis = 0;
  struct lf_scroll_t *hover =
      _lf_scrollbar_at(&state->scrolls, state->frame_cursor_pos, &hover_axis);
  struct lf_scroll_t *release =
      edges->released
          ? _lf_scrollbar_at(&state->scrolls, edges->release_pos, &release_axis)
          : NULL;
  state->scrollbar_hovered = hover != NULL;
  state->scrollbar_release = release != NULL;
  if (hover)
    hover->axes[hover_axis].interaction.hovered = true;

  struct lf_scroll_t *scroll = NULL;
  if (edges->pressed) {
    uint32_t j;
    scroll = _lf_scrollbar_at(&state->scrolls, edges->press_pos, &j);
    state->scroll_drag_axis = 0;
    if (scroll) {
      const struct lf_scroll_axis_t *axis = &scroll->axes[j];
      state->scroll_drag_axis = j + 1;
      state->scroll_drag_id = scroll->id;
      float position = j ? edges->press_pos.y : edges->press_pos.x;
      state->scroll_drag_grab = position - axis->thumb_start;
      edges->pressed = false;
    }
  } else if (state->scroll_drag_axis) {
    scroll = _lf_scroll_find(&state->scrolls, state->scroll_drag_id, SIZE_MAX);
  }

  if (scroll) {
    uint32_t                 j = state->scroll_drag_axis - 1;
    struct lf_scroll_axis_t *axis = &scroll->axes[j];
    axis->interaction.held = !edges->released;
    axis->interaction.clicked =
        edges->released && scroll == release && j == release_axis;
    struct lf_position_t cursor =
        edges->released ? edges->release_pos : state->frame_cursor_pos;
    float position = j ? cursor.y : cursor.x;
    if (scroll->viewport.width > 0 && axis->thumb_command && axis->travel > 0 &&
        isfinite(position)) {
      /* the cursor maps directly onto the track using the grab point from
       * the last painted thumb, independently of the draw-command buffers. */
      float fraction =
          (position - state->scroll_drag_grab - axis->track_start) /
          axis->travel;
      axis->offset = _lf_scroll_clamp(fraction, 1) * axis->limit;
    }

    state->scrollbar_release |= edges->released;
  }

  if (!scroll || edges->released)
    state->scroll_drag_axis = 0;
}

static bool _lf_command_bounds(struct lf_state_t        *state,
                               struct lf_draw_command_t *command,
                               const struct lf_rect_t   *clip) {
  struct lf_rect_t rect = {command->position.x, command->position.y, 0, 0};
  command->paint_bounds = (struct lf_rect_t){0};
  if (clip && !(clip->width > 0 && clip->height > 0))
    return true;

  if (command->type == LF_DRAW_COMMAND_TEXT) {
#if LEIF_RUNARA_ENABLED
    struct rn_rect_t      bounds;
    float                 wrap_width = command->data.text.wrap_width;
    rn_text_font_handle_t font =
        *(const rn_text_font_handle_t *)command->data.text.font;
    if (rn_text_measure_exact(
            state->runara_text, rect.x, rect.y, command->data.text.value, font,
            wrap_width > 0 ? wrap_width : FLT_MAX, &bounds) != RN_OK) {
      command->paint_bounds.width = -1;
      return false;
    }

    rect = (struct lf_rect_t){bounds.x, bounds.y, bounds.width, bounds.height};
#else
    rect.width = command->data.text.size.width;
    rect.height = command->data.text.size.height;
#endif

  } else {
    if (!_lf_has_background(state, command->color))
      return true;

    rect.width = command->data.rect.width;
    rect.height = command->data.rect.height;
  }

  if (!isfinite(rect.x) || !isfinite(rect.y) || !isfinite(rect.width) ||
      !isfinite(rect.height) || !isfinite(rect.x + rect.width) ||
      !isfinite(rect.y + rect.height)) {
    command->paint_bounds.width = -1;
    return false;
  }

  struct lf_rect_t clipped = rect;
  if (_lf_clip_rect(&clipped, clip))
    command->paint_bounds = command->type == LF_DRAW_COMMAND_TEXT &&
                                    !state->render_impl.set_text_clip
                                ? rect
                                : clipped;

  return true;
}

static bool _lf_damage_add(struct lf_state_t *state, struct lf_rect_t rect) {
  if (rect.width < 0)
    return false;

  if (!(rect.width > 0 && rect.height > 0))
    return true;

  double x1 = floor((double)rect.x), y1 = floor((double)rect.y);
  double x2 = ceil((double)rect.x + rect.width);
  double y2 = ceil((double)rect.y + rect.height);
  if (!isfinite(x1) || !isfinite(y1) || !isfinite(x2) || !isfinite(y2) ||
      x1 < INT32_MIN || x1 > INT32_MAX || y1 < INT32_MIN || y1 > INT32_MAX ||
      x2 - x1 > UINT32_MAX || y2 - y1 > UINT32_MAX)
    return false;

  int64_t left = (int64_t)x1, top = (int64_t)y1;
  int64_t right = (int64_t)x2, bottom = (int64_t)y2;
  for (size_t i = 0; i < state->damage.count;) {
    const struct lf_damage_rect_t *other = &state->damage_rects[i];
    int64_t other_right = (int64_t)other->x + other->width;
    int64_t other_bottom = (int64_t)other->y + other->height;
    if (right < other->x || other_right < left || bottom < other->y ||
        other_bottom < top) {
      i++;
      continue;
    }

    left = left < other->x ? left : other->x;
    top = top < other->y ? top : other->y;
    right = right > other_right ? right : other_right;
    bottom = bottom > other_bottom ? bottom : other_bottom;
    state->damage_rects[i] = state->damage_rects[--state->damage.count];
    i = 0;
  }

  /* keep a bounded list even when many disjoint commands change at once. */
  if (state->damage.count == LF_MAX_DAMAGE_RECTS) {
    for (size_t i = 0; i < state->damage.count; i++) {
      const struct lf_damage_rect_t *other = &state->damage_rects[i];
      int64_t other_right = (int64_t)other->x + other->width;
      int64_t other_bottom = (int64_t)other->y + other->height;
      left = left < other->x ? left : other->x;
      top = top < other->y ? top : other->y;
      right = right > other_right ? right : other_right;
      bottom = bottom > other_bottom ? bottom : other_bottom;
    }

    state->damage.count = 0;
  }

  if (right - left > UINT32_MAX || bottom - top > UINT32_MAX)
    return false;

  state->damage_rects[state->damage.count++] = (struct lf_damage_rect_t){
      (int32_t)left,
      (int32_t)top,
      (uint32_t)(right - left),
      (uint32_t)(bottom - top),
  };
  return true;
}

static bool _lf_calculate_damage(struct lf_state_t *state) {
  bool   valid = state->frame_valid;
  size_t prefix = 0;
  state->reuse_text = true;

  if (valid && state->draw_cmds_num == state->previous_cmds_num) {
    /* same-number-of-draw-commands fast path */ 
    for (; prefix < state->draw_cmds_num; prefix++) {
      struct lf_draw_command_t       *current = &state->draw_cmds[prefix];
      const struct lf_draw_command_t *previous = &state->previous_cmds[prefix];

      /* a draw command changed, we cannot take the fast path, so break. */
      if (!_lf_command_geometry_matches(current, previous) ||
          (current->type == LF_DRAW_COMMAND_TEXT &&
           strcmp(current->data.text.value, previous->data.text.value)) ||
          previous->paint_bounds.width < 0 ||
          (current->type == LF_DRAW_COMMAND_CONTAINER &&
           (current->data.rect.end_index != previous->data.rect.end_index ||
            current->data.rect.overlay_count !=
                previous->data.rect.overlay_count ||
            !_lf_rect_matches(current->data.rect.content,
                              previous->data.rect.content))))
        break;

      if (state->alignment_interactions &&
          current->type == LF_DRAW_COMMAND_CONTAINER &&
          (current->data.rect.id.key != previous->data.rect.id.key ||
           current->data.rect.id.ordinal != previous->data.rect.id.ordinal))
        break;

      /* fastest path, only color changed, so only add one damage rect */
      if (current->color != previous->color) {
        /* if the background visibility changed (meaning fully transparent to
         * colored or vise versa), we still need to recalculate paint bounds
         * unfortunately */
        if (_lf_background_visibility_changed(state, current, previous))
          break;

        if (!_lf_damage_add(state, previous->paint_bounds)) {
          valid = false;
          break;
        }
      }

      /* we know that the bounds did not change, so initialize the current paint
       * bounds with the old bounds */
      current->paint_bounds = previous->paint_bounds;
    }

    if (prefix == state->draw_cmds_num)
      return true;
  }

  struct lf_clip_scope_t
      current_scopes[sizeof(state->layouts) / sizeof(*state->layouts)],
      previous_scopes[sizeof(state->layouts) / sizeof(*state->layouts)];

  size_t                  current_depth = 0, previous_depth = 0;
  const struct lf_rect_t  canvas = {0, 0, (float)state->canvas_width,
                                    (float)state->canvas_height};
  const struct lf_rect_t *canvas_clip = state->canvas_sized ? &canvas : NULL;

  size_t count = state->draw_cmds_num > state->previous_cmds_num
                     ? state->draw_cmds_num
                     : state->previous_cmds_num;

  state->remember_frame = true;

  /* only ancestors of the first mismatch can still clip the remaining
   * commands. their clips are identical in both frames. */
  for (size_t i = 0; i < prefix; i++) {
    const struct lf_draw_command_t *command = &state->draw_cmds[i];
    if (command->type != LF_DRAW_COMMAND_CONTAINER)
      continue;

    if (command->data.rect.end_index <= prefix) {
      i = command->data.rect.end_index - 1;
      continue;
    }

    _lf_command_clip(command, i, current_scopes, &current_depth, canvas_clip);
  }

  if (current_depth) {
    memcpy(previous_scopes, current_scopes,
           current_depth * sizeof(*current_scopes));
    previous_depth = current_depth;
  }

  size_t suffix = 0;
  if (valid && state->draw_cmds_num != state->previous_cmds_num) {
    while (suffix < state->draw_cmds_num && suffix < state->previous_cmds_num &&
           _lf_command_geometry_matches(
               &state->draw_cmds[state->draw_cmds_num - suffix - 1],
               &state->previous_cmds[state->previous_cmds_num - suffix - 1])) {
      suffix++;
    }

    if (suffix)
      state->reuse_text = false;
  }

  size_t ci = prefix, pi = prefix;
  size_t current_end = state->draw_cmds_num - suffix;
  size_t previous_end = state->previous_cmds_num - suffix;
  for (size_t i = prefix; i < count; i++) {
    bool tail = i >= count - suffix;
    struct lf_draw_command_t *current =
        tail || ci < current_end ? &state->draw_cmds[ci] : NULL;
    const struct lf_draw_command_t *previous =
        tail || pi < previous_end ? &state->previous_cmds[pi] : NULL;

    const struct lf_rect_t *current_clip =
        current ? _lf_command_clip(current, ci++, current_scopes,
                                   &current_depth, canvas_clip)
                : NULL;

    const struct lf_rect_t *previous_clip =
        previous ? _lf_command_clip(previous, pi++, previous_scopes,
                                    &previous_depth, canvas_clip)
                 : NULL;

    bool matches = tail || (current && previous &&
                            _lf_command_geometry_matches(current, previous));

    bool clip_matches = current_clip && previous_clip
                            ? _lf_rect_matches(*current_clip, *previous_clip)
                            : current_clip == previous_clip;

    bool reuse_bounds = false;
    if (current) {
      /* a label can move or reflow without changing its string */
      if (current->type == LF_DRAW_COMMAND_TEXT &&
          (matches || state->reuse_text)) {
        if (!previous || previous->type != LF_DRAW_COMMAND_TEXT ||
            strcmp(current->data.text.value, previous->data.text.value)) {
          matches = false;
          state->reuse_text = false;
        }
      }

      reuse_bounds =
          state->frame_valid && matches && clip_matches &&
          previous->paint_bounds.width >= 0 &&
          (current->color == previous->color ||
           !_lf_background_visibility_changed(state, current, previous));
      if (reuse_bounds)
        current->paint_bounds = previous->paint_bounds;
      else if (!_lf_command_bounds(state, current, current_clip))
        valid = false;

      if (!state->update_requested &&
          current->type == LF_DRAW_COMMAND_CONTAINER &&
          current->data.rect.aligned_interactive) {
        struct lf_rect_t bounds = {
            current->position.x,
            current->position.y,
            current->data.rect.width,
            current->data.rect.height,
        };

        bool hovered =
            !state->scrollbar_hovered && !state->scroll_drag_axis &&
            _lf_point_intersects_rect(state->frame_cursor_pos, bounds) &&
            (!current_clip ||
             _lf_point_intersects_rect(state->frame_cursor_pos, *current_clip));

        if (hovered != current->data.rect.hovered)
          state->update_requested = true;
      }
    }

    if (!valid)
      continue;

    if (reuse_bounds && current->color == previous->color)
      continue;

    /* avoids adding rects with the same bounds */
    bool same_bounds =
        reuse_bounds ||
        (previous && current &&
         _lf_rect_matches(previous->paint_bounds, current->paint_bounds));

    if ((previous && !_lf_damage_add(state, previous->paint_bounds)) ||
        (current && !same_bounds &&
         !_lf_damage_add(state, current->paint_bounds)))
      valid = false;
  }

  return valid;
}

static bool _lf_copy_frame_text(struct lf_state_t *state) {
  size_t text_size = 0;
  for (size_t i = 0; i < state->draw_cmds_num; i++) {
    struct lf_draw_command_t *command = &state->draw_cmds[i];
    if (command->type == LF_DRAW_COMMAND_TEXT) {
      size_t size = strlen(command->data.text.value) + 1;
      if (size > SIZE_MAX - text_size)
        return false;

      command->data.text.copy_size = size;
      text_size += size;
    }
  }

  if (text_size > state->previous_text_cap) {
    char *text = (char *)realloc(state->previous_text, text_size);
    if (!text)
      return false;

    state->previous_text = text;
    state->previous_text_cap = text_size;
  }

  /* the caller only owns the text through lf_end, so the saved frame owns a
   * copy */
  char *text = state->previous_text;
  for (size_t i = 0; i < state->draw_cmds_num; i++) {
    struct lf_draw_command_t *command = &state->draw_cmds[i];
    if (command->type == LF_DRAW_COMMAND_TEXT) {
      size_t size = command->data.text.copy_size;
      memcpy(text, command->data.text.value, size);
      command->data.text.value = text;
      text += size;
    }
  }

  return true;
}

static bool _lf_remember_frame(struct lf_state_t *state) {
  /* only redirect pointers once we know the entire buffer can be reused */
  if (state->reuse_text) {
    for (size_t i = 0; i < state->draw_cmds_num; i++) {
      struct lf_draw_command_t *command = &state->draw_cmds[i];
      if (command->type == LF_DRAW_COMMAND_TEXT)
        command->data.text.value = state->previous_cmds[i].data.text.value;
    }
  } else if (!_lf_copy_frame_text(state))
    return false;

  struct lf_draw_command_t *commands = state->previous_cmds;
  size_t                    capacity = state->previous_cmds_cap;
  state->previous_cmds = state->draw_cmds;
  state->previous_cmds_cap = state->draw_cmds_cap;
  state->previous_cmds_num = state->draw_cmds_num;
  state->draw_cmds = commands;
  state->draw_cmds_cap = capacity;
  state->draw_cmds_num = 0;
  return true;
}

static void _lf_draw_dispatch(struct lf_state_t *state) {
  const struct lf_render_implementation_t *render = &state->render_impl;
  void                                    *context = state->render_state;
  struct lf_clip_scope_t
         scopes[sizeof(state->layouts) / sizeof(*state->layouts)];
  size_t depth = 0;
  bool   text_clip_dirty = true, text_clip_set = false;
  const struct lf_rect_t  canvas = {0, 0, (float)state->canvas_width,
                                    (float)state->canvas_height};
  const struct lf_rect_t *canvas_clip = state->canvas_sized ? &canvas : NULL;
  for (size_t i = 0; i < state->draw_cmds_num; i++) {
    const struct lf_draw_command_t *command = &state->draw_cmds[i];
    size_t                          old_depth = depth;
    const struct lf_rect_t         *clip =
        _lf_command_clip(command, i, scopes, &depth, canvas_clip);
    if (depth != old_depth || command->type == LF_DRAW_COMMAND_CONTAINER)
      text_clip_dirty = true;

    float x = command->position.x, y = command->position.y;
    if (command->type == LF_DRAW_COMMAND_TEXT) {
      if (command->paint_bounds.width == 0)
        continue;

#if LEIF_RUNARA_ENABLED
      const struct lf_rect_t *bounds = &command->paint_bounds;
      if (state->runara_frame_active && bounds->width > 0 &&
          !rn_damage_intersects(
              state->runara, (struct rn_rect_t){bounds->x, bounds->y,
                                                bounds->width, bounds->height}))
        continue;
#endif

      if (render->set_text_clip && text_clip_dirty) {
        render->set_text_clip(context, clip);
        text_clip_dirty = false;
        text_clip_set = clip != NULL;
      }

      if (command->data.text.wrap_width > 0) {
        render->render_text_wrapped(
            context, x, y, command->data.text.value, command->data.text.font,
            command->data.text.wrap_width, command->color);
      } else {
        render->render_text(context, x, y, command->data.text.value,
                            command->data.text.font, command->color);
      }

      continue;
    }

    struct lf_rect_t rect = {x, y, command->data.rect.width,
                             command->data.rect.height};
    bool             visible = _lf_clip_rect(&rect, clip);
    if (visible && _lf_has_background(state, command->color)) {
      float radius = command->data.rect.corner_radius;
      if (radius > 0 && render->render_rounded_rect) {
        radius = fminf(radius, fminf(rect.width, rect.height) * 0.5f);
        render->render_rounded_rect(context, rect.x, rect.y, rect.width,
                                    rect.height, radius, command->color);
      } else {
        if (radius > 0 && !state->rounded_rect_warned) {
          LF_WARN(&state->log, "RENDER",
                  "corner_radius requires render_rounded_rect; using "
                  "render_rect instead");
          state->rounded_rect_warned = true;
        }

        render->render_rect(context, rect.x, rect.y, rect.width, rect.height,
                            command->color);
      }
    }

    if (!visible && command->type == LF_DRAW_COMMAND_CONTAINER)
      i = command->data.rect.end_index - 1;
  }

  if (text_clip_set)
    render->set_text_clip(context, NULL);
}

/* =============================================== */
/*            INTERNAL RUNARA FUNCTIONS            */
/* =============================================== */

#if LEIF_RUNARA_ENABLED
static struct rn_color_t _lf_runara_color(uint32_t color) {
  const float scale = 1.0f / 255.0f;
  return (struct rn_color_t){
      .r = (color >> 24) * scale,
      .g = ((color >> 16) & 0xff) * scale,
      .b = ((color >> 8) & 0xff) * scale,
      .a = (color & 0xff) * scale,
  };
}

static void _lf_runara_set_frame_damage(void                     *ext_state,
                                        const struct lf_damage_t *damage) {
  struct lf_state_t *state = (struct lf_state_t *)ext_state;
  struct rn_damage_t frame_damage = {.rects = state->runara_damage_rects};
  if (damage) {
    frame_damage.count = damage->count;
    for (size_t i = 0; i < damage->count; i++) {
      const struct lf_damage_rect_t *rect = &damage->rects[i];
      state->runara_damage_rects[i] = (struct rn_damage_rect_t){
          rect->x, rect->y, rect->width, rect->height};
    }
  }

  rn_result_t result =
      rn_set_frame_damage(state->runara, damage ? &frame_damage : NULL);
  if (result != RN_OK) {
    LF_ERROR(&state->log, "RUNARA", "cannot set frame damage: %s",
             rn_result_to_str(result));
    lf_invalidate_frame(state);
  }
}

static void _lf_runara_begin(void *ext_state) {
  struct lf_state_t *state = (struct lf_state_t *)ext_state;
  rn_result_t        result = rn_begin(state->runara);
  if (result != RN_OK) {
    LF_ERROR(&state->log, "RUNARA", "cannot begin rendering: %s",
             rn_result_to_str(result));
    lf_invalidate_frame(state);
    return;
  }

  state->runara_frame_active = true;
}

static void _lf_runara_clear_color(void *ext_state, uint32_t color) {
  struct lf_state_t *state = (struct lf_state_t *)ext_state;
  rn_result_t result = rn_clear_color(state->runara, _lf_runara_color(color));
  if (result != RN_OK) {
    LF_ERROR(&state->log, "RUNARA", "cannot clear canvas: %s",
             rn_result_to_str(result));
    lf_invalidate_frame(state);
  }
}

static void _lf_runara_measure_text_wrapped(void *ext_state, const char *text,
                                            void *font, float max_width,
                                            float *width, float *height) {
  struct lf_state_t                 *state = (struct lf_state_t *)ext_state;
  struct rn_text_preserved_layout_t *layout;
  rn_result_t                        result = rn_text_preserved_layout(
      state->runara_text, text, *(const rn_text_font_handle_t *)font, max_width,
      &layout);
  if (result == RN_OK) {
    struct rn_text_layout_metrics_t metrics;
    result = rn_text_preserved_layout_metrics(layout, &metrics);
    rn_text_preserved_layout_release(layout);
    if (result == RN_OK) {
      *width = metrics.width;
      *height = metrics.height;
      return;
    }
  }

  LF_ERROR(&state->log, "RUNARA", "cannot measure text: %s",
           rn_result_to_str(result));
}

static void _lf_runara_measure_text(void *ext_state, const char *text,
                                    void *font, float *width, float *height) {
  _lf_runara_measure_text_wrapped(ext_state, text, font, FLT_MAX, width,
                                  height);
}

static void _lf_runara_set_text_clip(void                   *ext_state,
                                     const struct lf_rect_t *clip) {
  struct lf_state_t *state = (struct lf_state_t *)ext_state;
  struct rn_rect_t   rect;
  if (clip)
    rect = (struct rn_rect_t){clip->x, clip->y, clip->width, clip->height};

  rn_result_t result =
      rn_text_set_clip(state->runara_text, clip ? &rect : NULL);
  if (result != RN_OK) {
    LF_ERROR(&state->log, "RUNARA", "cannot set text clip: %s",
             rn_result_to_str(result));
    lf_invalidate_frame(state);
  }
}

static void _lf_runara_render_text_wrapped(void *ext_state, float x, float y,
                                           const char *text, void *font,
                                           float max_width, uint32_t color) {
  struct lf_state_t *state = (struct lf_state_t *)ext_state;
  if (!state->runara_frame_active)
    return;

  /* the same layout key keeps measurement and drawing in runara's cache */
  struct rn_text_preserved_layout_t *layout;
  rn_result_t                        result = rn_text_preserved_layout(
      state->runara_text, text, *(const rn_text_font_handle_t *)font, max_width,
      &layout);
  if (result == RN_OK) {
    rn_text_set_color(state->runara_text, _lf_runara_color(color));
    result = rn_text_render_preserved(state->runara_text, state->runara, x, y,
                                      layout);
    rn_text_preserved_layout_release(layout);
  }

  if (result != RN_OK) {
    LF_ERROR(&state->log, "RUNARA", "cannot render text: %s",
             rn_result_to_str(result));
    lf_invalidate_frame(state);
  }
}

static void _lf_runara_render_text(void *ext_state, float x, float y,
                                   const char *text, void *font,
                                   uint32_t color) {
  _lf_runara_render_text_wrapped(ext_state, x, y, text, font, FLT_MAX, color);
}

static void _lf_runara_render_rect(void *ext_state, float x, float y,
                                   float width, float height, uint32_t color) {
  struct lf_state_t *state = (struct lf_state_t *)ext_state;
  if (!state->runara_frame_active)
    return;

  struct rn_rect_t rect = {.x = x, .y = y, .width = width, .height = height};
  rn_result_t      result =
      rn_draw_rect(state->runara, rect, _lf_runara_color(color));
  if (result != RN_OK) {
    LF_ERROR(&state->log, "RUNARA", "cannot render rectangle: %s",
             rn_result_to_str(result));
    lf_invalidate_frame(state);
  }
}

static void _lf_runara_end(void *ext_state) {
  struct lf_state_t *state = (struct lf_state_t *)ext_state;
  if (!state->runara_frame_active)
    return;

  state->runara_frame_active = false;
  rn_result_t result = rn_end(state->runara);
  if (result != RN_OK) {
    LF_ERROR(&state->log, "RUNARA", "cannot end rendering: %s",
             rn_result_to_str(result));
    lf_invalidate_frame(state);
  } else if (rn_frame_skipped(state->runara)) {
    lf_invalidate_frame(state);
    state->update_requested = true;
  }
}

static void _lf_runara_render_rounded_rect(void *ext_state, float x, float y,
                                           float width, float height,
                                           float radius, uint32_t color) {
  struct lf_state_t *state = (struct lf_state_t *)ext_state;
  if (state->runara_frame_active && state->rounded_rect_override)
    state->rounded_rect_override(state->rounded_rect_user, x, y, width, height,
                                 radius, color);
}

static bool _lf_runara_grow_font_pages(struct lf_state_t *state,
                                       size_t             needed) {
  size_t count = state->runara_font_page_count * 2;
  if (count < needed)
    count = needed;

  struct lf_runara_font_page_t **pages =
      (struct lf_runara_font_page_t **)realloc(state->runara_font_pages,
                                               count * sizeof(*pages));

  if (!pages)
    return false;

  for (size_t i = state->runara_font_page_count; i < count; i++) {
    pages[i] = NULL;
  }

  state->runara_font_pages = pages;
  state->runara_font_page_count = count;
  return true;
}

static void *_lf_runara_font_load(void *ext_state, const char *path,
                                  uint32_t size_px, uint32_t face_index) {
  struct lf_state_t    *state = (struct lf_state_t *)ext_state;
  rn_text_font_handle_t font;
  if (rn_text_load_primary_font(state->runara_text, path, size_px, face_index,
                                &font) != RN_OK)
    return NULL;

  /* the page index follows runara's handle. allocated pages stay in place. */
  size_t                        page_index = font / LF_RUNARA_FONTS_PER_PAGE;
  size_t                        slot = font % LF_RUNARA_FONTS_PER_PAGE;
  uint32_t                      bit = UINT32_C(1) << slot;
  struct lf_runara_font_page_t *page =
      page_index < state->runara_font_page_count
          ? state->runara_font_pages[page_index]
          : NULL;
  if (page && (page->loaded & bit))
    return &page->handles[slot];

  /* reading metrics opens the font face that runara registered lazily. */
  struct rn_text_font_metrics_t metrics;
  if (rn_text_font_metrics(rn_text_font_manager(state->runara_text), font,
                           &metrics) != RN_OK)
    return NULL;

  if (!page) {
    if (page_index >= state->runara_font_page_count &&
        !_lf_runara_grow_font_pages(state, page_index + 1))
      return NULL;

    page = (struct lf_runara_font_page_t *)calloc(1, sizeof(*page));
    if (!page)
      return NULL;

    state->runara_font_pages[page_index] = page;
  }

  page->handles[slot] = font;
  page->loaded |= bit;
  return &page->handles[slot];
}

static void _lf_runara_resize_canvas(void *ext_state, uint32_t width,
                                     uint32_t height) {
  struct lf_state_t  *state = (struct lf_state_t *)ext_state;
  struct rn_box_u32_t canvas = {.width = width, .height = height};
  rn_canvas_set_bounds(state->runara, &canvas);
}

static bool _lf_runara_init(struct lf_state_t              *state,
                            const struct rn_init_options_t *options) {
  if (!options) {
    LF_ERROR(&state->log, "RUNARA", "missing Runara initialization options");
    return false;
  }

  state->runara = rn_state_init(options);
  if (!state->runara) {
    LF_ERROR(&state->log, "RUNARA", "cannot initialize Runara renderer");
    return false;
  }

  rn_result_t result = rn_text_init(&state->runara_text);
  if (result != RN_OK) {
    LF_ERROR(&state->log, "RUNARA", "cannot initialize Runara text: %s",
             rn_result_to_str(result));
    return false;
  }

  state->render_impl = (struct lf_render_implementation_t){
      .begin_render = _lf_runara_begin,
      .render_text = _lf_runara_render_text,
      .measure_text = _lf_runara_measure_text,
      .end_render = _lf_runara_end,
      .font_load = _lf_runara_font_load,
      .resize_canvas = _lf_runara_resize_canvas,
      .render_rect = _lf_runara_render_rect,
      .set_text_clip = _lf_runara_set_text_clip,
      .measure_text_wrapped = _lf_runara_measure_text_wrapped,
      .render_text_wrapped = _lf_runara_render_text_wrapped,
      .clear_color = _lf_runara_clear_color,
      .render_rounded_rect =
          state->rounded_rect_override ? _lf_runara_render_rounded_rect : NULL,
      .set_frame_damage =
          options->enable_damage ? _lf_runara_set_frame_damage : NULL,
  };
  state->render_state = state;
  return true;
}
#endif

/* =============================================== */
/*                 PUBLIC FUNCTIONS                */
/* =============================================== */

float lf_animate_linear(float progress) { return progress; }

float lf_animate_quadratic_ease_out(float progress) {
  return progress * (2 - progress);
}

float lf_animate_cubic_ease_out(float progress) {
  float remaining = 1 - progress;
  return 1 - remaining * remaining * remaining;
}

struct lf_state_t *lf_state_init(struct lf_init_options_t *opts) {
  struct lf_log_t log = {.write_cb = _lf_log_message};
  if (opts) {
    log.stream = opts->log_stream;
    log.verbose = opts->log_verbose;
    log.quiet = opts->log_quiet;
    if (opts->log_cb)
      log.write_cb = opts->log_cb;

    if (opts->logfile && !log.stream && !_lf_log_open_file(&log))
      return NULL;
  }

  struct lf_state_t *state = (struct lf_state_t *)calloc(1, sizeof(*state));

  if (!state) {
    int saved_errno = errno;
    LF_ERROR(&log, "STATE", "cannot allocate Leif state");
    _lf_log_close(&log);
    errno = saved_errno;
    return NULL;
  }

  state->log = log;
  state->next_style = _lf_default_style;
  state->cursor_pos = (struct lf_position_t){NAN, NAN};
  state->animation_clock = opts ? opts->animation_clock : NULL;
  state->animation_clock_user_data =
      opts ? opts->animation_clock_user_data : NULL;
#ifdef _WIN32
  LARGE_INTEGER frequency;
  if (QueryPerformanceFrequency(&frequency) && frequency.QuadPart > 0)
    state->clock_scale = 1.0 / (double)frequency.QuadPart;
#elif defined(__APPLE__)
  mach_timebase_info_data_t timebase;
  if (mach_timebase_info(&timebase) == KERN_SUCCESS)
    state->clock_scale = (double)timebase.numer / timebase.denom * 1e-9;
#endif

  LF_INFO(&state->log, "STATE", "allocated Leif state");

#if LEIF_RUNARA_ENABLED
  state->rounded_rect_override =
      opts ? opts->render_impl.render_rounded_rect : NULL;
  state->rounded_rect_user = opts ? opts->render_state : NULL;
  if (!_lf_runara_init(state, opts ? opts->runara_options : NULL)) {
    lf_state_fini(state);
    return NULL;
  }
#else
  if (!opts || !opts->render_impl.begin_render ||
      !opts->render_impl.end_render || !opts->render_impl.render_text ||
      !opts->render_impl.measure_text || !opts->render_impl.font_load) {
    LF_ERROR(&state->log, "STATE",
             "custom renderer requires begin, end, text, measure, and font "
             "callbacks");
    lf_state_fini(state);
    return NULL;
  }

  state->render_impl = opts->render_impl;
  state->render_state = opts->render_state;
#endif

  state->present = opts->present;
  state->present_user_data = opts->present_user_data;

  return state;
}

void lf_state_fini(struct lf_state_t *state) {
  if (!state)
    return;

  if (state->render_impl.render_fini)
    state->render_impl.render_fini(state->render_state);

#if LEIF_RUNARA_ENABLED
  for (size_t i = 0; i < state->runara_font_page_count; i++) {
    free(state->runara_font_pages[i]);
  }

  free(state->runara_font_pages);
  rn_text_fini(state->runara_text);
  if (state->runara)
    rn_state_fini(state->runara);
#endif

  free(state->draw_cmds);
  free(state->previous_cmds);
  free(state->previous_text);
  free(state->animations);
  free(state->scrolls.items);
  free(state->previous_scrolls.items);
  LF_INFO(&state->log, "STATE", "freeing Leif state");
  _lf_log_close(&state->log);
  free(state);
}

#if LEIF_RUNARA_ENABLED
struct rn_state_t *lf_runara_state(struct lf_state_t *state) {
  assert(state);
  return state->runara;
}
#endif

void lf_set_clear_color(struct lf_state_t *state, uint32_t color) {
  assert(state);
  if (state->render_impl.clear_color &&
      (!state->clear_color_set || color != state->clear_color)) {
    state->clear_color_set = true;
    state->clear_color = color;
    lf_invalidate_frame(state);
  }
}

void lf_resize_canvas(struct lf_state_t *state, uint32_t width,
                      uint32_t height) {
  assert(state);
  if (state->canvas_sized && state->canvas_width == width &&
      state->canvas_height == height)
    return;

  lf_invalidate_frame(state);
  state->canvas_width = width;
  state->canvas_height = height;
  state->canvas_sized = true;
  if (state->render_impl.resize_canvas)
    state->render_impl.resize_canvas(state->render_state, width, height);
}

void lf_invalidate_frame(struct lf_state_t *state) {
  assert(state);
  state->frame_valid = false;
  state->full_damage = true;
}

void lf_cursor_pos_event(struct lf_state_t *state, float x, float y) {
  assert(state);
  state->cursor_pos = (struct lf_position_t){x, y};
}

void lf_mouse_button_event(struct lf_state_t *state, uint8_t button,
                           bool pressed) {
  assert(state);
  if (button != LF_MOUSE_BUTTON_LEFT)
    return;

  struct lf_mouse_edges_t *edges = &state->pending_mouse_edges;
  if (pressed) {
    edges->press_pos = state->cursor_pos;
    edges->pressed = true;
    edges->released = false;
  } else {
    edges->release_pos = state->cursor_pos;
    edges->released = true;
  }
}

void lf_scroll_event(struct lf_state_t *state, float x, float y) {
  assert(state);
  float delta[] = {isfinite(x) ? -x * 40 : 0, isfinite(y) ? -y * 40 : 0};
  for (size_t i = state->scrolls.count; i && (delta[0] || delta[1]); i--) {
    struct lf_scroll_t *scroll = &state->scrolls.items[i - 1];
    if (!_lf_point_intersects_rect(state->cursor_pos, scroll->viewport))
      continue;

    for (uint32_t j = 0; j < 2; j++) {
      struct lf_scroll_axis_t *axis = &scroll->axes[j];
      float offset = _lf_scroll_clamp(axis->offset + delta[j], axis->limit);
      if (offset != axis->offset) {
        axis->offset = offset;
        delta[j] = 0;
        state->update_requested = true;
      }
    }
  }
}

void lf_cancel_mouse_input(struct lf_state_t *state) {
  assert(state);
  state->pending_mouse_edges = (struct lf_mouse_edges_t){0};
  state->mouse_edges = (struct lf_mouse_edges_t){0};
  state->active_element = (struct lf_element_id_t){0};
  state->scroll_drag_axis = 0;
}

bool lf_take_update_request(struct lf_state_t *state) {
  assert(state);
  bool requested = state->update_requested;
  state->update_requested = false;
  return requested;
}

void *lf_font_load(struct lf_state_t *state, const char *path, uint32_t size_px,
                   uint32_t face_index) {
  assert(state);

  if (!path || !*path || !size_px) {
    LF_ERROR(&state->log, "UI", "font loading requires a path and pixel size");
    return NULL;
  }

  void *font = state->render_impl.font_load(state->render_state, path, size_px,
                                            face_index);
  if (!font) {
    LF_ERROR(&state->log, "UI", "cannot load font '%s'", path);
    return NULL;
  }

  return font;
}

void lf_use_font(struct lf_state_t *state, void *font) {
  assert(state);
  state->current_font = font;
}

struct lf_style_t *lf_next_style(struct lf_state_t *state) {
  assert(state);
  return &state->next_style;
}

void lf_set_next_style(struct lf_state_t *state, struct lf_style_t style) {
  assert(state);
  state->next_style = style;
}

bool lf_button(struct lf_state_t *state, const char *label) {
  return lf_button_ex(state, label, NULL).clicked;
}

bool lf_button_id(struct lf_state_t *state, lf_id_t id, const char *label) {
  struct lf_button_options_t options = {.id = id};
  return lf_button_ex(state, label, &options).clicked;
}

struct lf_interaction_t
lf_button_ex(struct lf_state_t *state, const char *label,
             const struct lf_button_options_t *options) {
  assert(state);

  struct lf_style_t style = _lf_take_next_style(state);

  struct lf_element_id_t id = {.key = options ? options->id : 0};
  if (!id.key)
    id.ordinal = state->next_element_ordinal++;

  if (state->skipped_divs)
    return (struct lf_interaction_t){0};

  if (state->layout_depth + 1 ==
      sizeof(state->layouts) / sizeof(*state->layouts)) {
    LF_ERROR(&state->log, "LAYOUT", "maximum div nesting depth exceeded");
    return (struct lf_interaction_t){0};
  }

  style.sizing = LF_SIZING_FIT_CONTENT;
  style.direction = LF_LAYOUT_HORIZONTAL;
  if (!style.color)
    style.color = LF_WHITE;

  struct lf_element_id_t animation_id =
      _lf_animation_identity(state, &style, options ? options->id : 0);
  void *font = state->current_font;

  struct lf_element_box_t  box = _lf_element_box(state, &style);
  struct lf_text_metrics_t text =
      _lf_measure_text(state, label, font, box.wrap_width);

  struct lf_rect_t bounds = _lf_element_bounds(box.rect, &style, text);

  bool layout_aligned = _lf_layout_current_const(state)->aligned;
  state->alignment_interactions |= layout_aligned;

  struct lf_rect_t hit_bounds =
      _lf_element_hit_bounds(state, animation_id, bounds);

  struct lf_interaction_t interaction =
      _lf_element_interact(state, &id, label, hit_bounds, layout_aligned);

  struct lf_element_event_t event = {
      .state = state,
      .id = id,
      .interaction = interaction,
      .bounds = hit_bounds,
      .properties = {.style = style, .text = label, .font = font},
  };
  bool has_callback = _lf_button_feedback(&event, options);

  bool animated = style.animated || event.properties.style.animated;

  event.properties.style = _lf_animate_style(
      state, animation_id, LF_ANIMATION_BUTTON, event.properties.style);

  if (has_callback || animated) {
    float wrap_width = box.wrap_width;
    box = _lf_element_box(state, &event.properties.style);
    if (event.properties.text != label || event.properties.font != font ||
        box.wrap_width != wrap_width)
      text = _lf_measure_text(state, event.properties.text,
                              event.properties.font, box.wrap_width);

    bounds = _lf_element_bounds(box.rect, &event.properties.style, text);
  }

  struct lf_draw_command_t *cmds = _lf_queue_element(
      state, &event.properties, bounds, box.wrap_width, text, animation_id);

  assert(cmds);

  struct lf_draw_command_t *rect_cmd = &cmds[0];
  rect_cmd->data.rect.aligned_interactive = layout_aligned;
  rect_cmd->data.rect.hovered = interaction.hovered;

  return interaction;
}

void lf_begin(struct lf_state_t *state) {
  assert(state);

  state->layout_depth = 0;
  state->skipped_divs = 0;
  state->draw_cmds_num = 0;
  state->draw_cmds_failed = false;
  state->frame_prepared = false;
  state->next_element_ordinal = 1;
  state->active_element_seen = false;
  state->alignment_interactions = false;
  state->remember_frame = false;
  state->update_requested = false;
  state->next_animation_ordinal = 1;
  state->animation_seen_count = 0;
  state->animation_frame++;
  if (!state->animation_frame) {
    if (state->animation_capacity)
      memset(state->animations, 0,
             state->animation_capacity * sizeof(*state->animations));
    state->animation_count = 0;
    state->animation_frame = 1;
  }

  state->animation_clock_read = false;
  if (state->animations_running)
    _lf_animation_time(state);

  state->animations_running = false;
  state->mouse_edges = state->pending_mouse_edges;
  state->pending_mouse_edges.pressed = false;
  state->pending_mouse_edges.released = false;
  state->frame_cursor_pos = state->cursor_pos;
  if (state->mouse_edges.pressed)
    state->active_element = (struct lf_element_id_t){0};

  _lf_scroll_input(state);

  struct lf_scroll_list_t previous = state->previous_scrolls;
  state->previous_scrolls = state->scrolls;
  state->scrolls = previous;
  state->scrolls.count = 0;

  struct lf_style_t      style = _lf_take_next_style(state);
  struct lf_element_id_t id = {style.animation_id, 0};
  style = _lf_animate_style(state, id, LF_ANIMATION_ROOT, style);
  id.ordinal = SIZE_MAX;
  _lf_layout_open(state,
                  (struct lf_position_t){style.margin_left, style.margin_top},
                  &style, id);
}

struct lf_position_t lf_to_screen(const struct lf_state_t *state, float x,
                                  float y) {
  assert(state);
  struct lf_position_t origin = _lf_layout_current_const(state)->screen_origin;
  return (struct lf_position_t){.x = origin.x + x, .y = origin.y + y};
}

void lf_text(struct lf_state_t *state, const char *text) {
  assert(state);

  struct lf_style_t      style = _lf_take_next_style(state);
  struct lf_element_id_t animation_id =
      _lf_animation_identity(state, &style, 0);
  if (state->skipped_divs || !text || !*text)
    return;

  style = _lf_animate_style(state, animation_id, LF_ANIMATION_TEXT, style);
  struct lf_layout_t *layout = _lf_layout_current(state);
  float               fixed_width = _lf_fixed_axis(style.fixed_width);
  float               fixed_height = _lf_fixed_axis(style.fixed_height);
  float               available = fixed_width > 0
                                      ? fixed_width
                                      : _lf_layout_remaining_width(layout, &style);
  float               wrap_width = _lf_text_wrap_width(
      state,
      _lf_fit_axis(available, 0, style.padding_left + style.padding_right, 0));
  struct lf_text_metrics_t metrics =
      _lf_measure_text(state, text, state->current_font, wrap_width);
  if (!metrics.valid)
    return;

  struct lf_position_t position = _lf_layout_place(layout, &style);
  position = lf_to_screen(state, position.x, position.y);
  if (fixed_width > 0 || fixed_height > 0) {
    struct lf_rect_t bounds = {position.x, position.y, fixed_width,
                               fixed_height};
    struct lf_element_properties_t properties = {style, text,
                                                 state->current_font};
    bounds = _lf_element_bounds(bounds, &style, metrics);
    _lf_queue_element(state, &properties, bounds, wrap_width, metrics,
                      animation_id);
    return;
  }

  float width = metrics.size.width + style.padding_left + style.padding_right;
  float height = metrics.size.height + style.padding_top + style.padding_bottom;
  _lf_layout_allocate(layout, width, height, &style);
  if (layout->command_index == SIZE_MAX)
    return;

  bool has_background = _lf_has_background(state, style.color);
  struct lf_draw_command_t *command =
      _lf_draw_commands_alloc(state, has_background ? 2 : 1);
  if (!command)
    return;

  struct lf_size_t outer_size = {style.margin_left + width + style.margin_right,
                                 style.margin_top + height +
                                     style.margin_bottom};
  if (has_background) {
    *command = _lf_rect_command(position, width, height, style.corner_radius,
                                style.color);
    command->data.rect.end_index = state->draw_cmds_num;
    command->data.rect.outer_size = outer_size;
    command++;
  }

  position.x += style.padding_left;
  position.y += style.padding_top;
  *command = _lf_text_command(position, text, state->current_font, wrap_width,
                              style.text_color, metrics.size);
  command->data.text.outer_size = outer_size;
}

void lf_div(struct lf_state_t *state) {
  assert(state);

  struct lf_style_t      style = _lf_take_next_style(state);
  struct lf_element_id_t animation_id =
      _lf_animation_identity(state, &style, 0);
  if (state->layout_depth + 1 ==
      sizeof(state->layouts) / sizeof(*state->layouts)) {
    if (state->skipped_divs++ == 0)
      LF_ERROR(&state->log, "LAYOUT", "maximum div nesting depth exceeded");

    return;
  }

  style = _lf_animate_style(state, animation_id, LF_ANIMATION_DIV, style);
  struct lf_position_t position =
      _lf_layout_place(_lf_layout_current(state), &style);
  position = lf_to_screen(state, position.x, position.y);
  state->layout_depth++;
  _lf_layout_open(state, position, &style, animation_id);
}

struct lf_rect_t lf_div_end(struct lf_state_t *state) {
  assert(state);

  struct lf_rect_t ret = {0};
  if (state->skipped_divs) {
    state->skipped_divs--;
    return ret;
  }

  if (!state->layout_depth) {
    LF_WARN(&state->log, "LAYOUT", "div end without an open div");
    return ret;
  }

  struct lf_layout_t *layout = _lf_layout_current(state);

  _lf_layout_close(state, layout);
  ret = (struct lf_rect_t){
      .x = layout->position.x,
      .y = layout->position.y,
      .width = layout->width,
      .height = layout->height,
  };

  state->layout_depth--;
  _lf_layout_allocate(_lf_layout_current(state), layout->width, layout->height,
                      &layout->style);

  return ret;
}

const struct lf_damage_t *lf_get_damage_rects(struct lf_state_t *state) {
  assert(state);
  if (state->frame_prepared)
    return state->full_damage ? NULL : &state->damage;

  if (state->mouse_edges.released || !state->active_element_seen)
    state->active_element = (struct lf_element_id_t){0};

  if (state->layout_depth) {
    LF_WARN(&state->log, "LAYOUT", "closing unfinished divs at frame end");
    state->skipped_divs = 0;
    while (state->layout_depth) {
      lf_div_end(state);
    }
  }

  _lf_layout_close(state, &state->layouts[0]);
  _lf_scroll_prepare(state);
  uint32_t                  hover_axis = 0;
  const struct lf_scroll_t *hover =
      _lf_scrollbar_at(&state->scrolls, state->frame_cursor_pos, &hover_axis);
  if (state->scrollbar_hovered != (hover != NULL) ||
      (hover && !hover->axes[hover_axis].interaction.hovered))
    state->update_requested = true;
  state->next_style = _lf_default_style;
  _lf_finish_animations(state);

  state->damage = (struct lf_damage_t){.rects = state->damage_rects};
  state->full_damage = state->draw_cmds_failed || !_lf_calculate_damage(state);

  state->frame_prepared = true;
  return state->full_damage ? NULL : &state->damage;
}

bool lf_end(struct lf_state_t *state) {
  assert(state);
  const struct lf_damage_t *damage = lf_get_damage_rects(state);
  if (state->draw_cmds_failed)
    return false;

  if (damage && !damage->count) {
    if (state->alignment_interactions && state->remember_frame &&
        !_lf_remember_frame(state)) {
      LF_ERROR(&state->log, "UI", "cannot save the aligned frame");
      lf_invalidate_frame(state);
    }

    return false;
  }

  const struct lf_render_implementation_t *render = &state->render_impl;
  void                                    *context = state->render_state;
  state->frame_valid = true;
  if (render->set_frame_damage) {
    render->set_frame_damage(context, damage);
    if (!state->frame_valid)
      return true;
  }

  render->begin_render(context);
  if (state->frame_valid && state->clear_color_set)
    render->clear_color(context, state->clear_color);

  if (state->frame_valid)
    _lf_draw_dispatch(state);

  render->end_render(context);
  if (!state->frame_valid)
    return true;

  if (state->present)
    state->present(state->present_user_data);

  if (!_lf_remember_frame(state)) {
    LF_ERROR(&state->log, "UI", "cannot save the rendered frame");
    lf_invalidate_frame(state);
  }
  return true;
}

#ifdef LEIF_UNDEF_INTERNAL
#undef LEIF_UNDEF_INTERNAL
#undef LEIF_INTERNAL
#undef LF_LOG
#undef LF_INFO
#undef LF_WARN
#undef LF_ERROR
#undef LF_FATAL
#endif

#undef LF_LOG_PATH
#undef LF_LOG_PATH_FORMAT
#undef LF_LOG_DIR_SUFFIX
#undef LF_LOG_FILE_FORMAT
#undef LF_LOG_PATH_PRINT
#undef LF_LOG_PATH_TIME
#ifdef LF_CLOCK_MONOTONIC
#undef LF_CLOCK_MONOTONIC
#endif

#endif
#endif
