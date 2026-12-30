#define GLFW_INCLUDE_VULKAN
#define GLFW_EXPOSE_NATIVE_EGL
#include <GLFW/glfw3.h>
#include <GLFW/glfw3native.h>

#include "gpu_timer.h"
#include "runara/opengl.h"
#include "scenes.h"
#include "scrolling.h"

#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define LEIF_IMPLEMENTATION
#include "leif.h"

struct options_t {
  bool     vulkan;
  int      scene;
  unsigned frames, warmup;
};

struct results_t {
  unsigned            passes, rendered, partial;
  uint32_t            width, height;
  uint64_t            cpu_ns, process_ns, pixels;
  double              wall_ms;
  struct gpu_result_t gpu;
};

struct scene_t {
  struct lf_state_t *leif;
  struct rn_state_t *runara;
  uint32_t           width, height;
  void              *fonts[ZOOM_MAX + 1];
  double             animation_time;
  bool               draw_failed, hover_correct;
};

struct comparison_t {
  struct results_t leif, gpui;
};

static bool _parse_count(const char *arg, unsigned minimum, unsigned *out);
static bool _parse_options(int argc, char **argv, struct options_t *out);
static void _glfw_error(int code, const char *description);
static GLFWwindow        *_create_window(bool vulkan);
static const char *const *_vk_extensions(void *user, uint32_t *count);
static VkResult           _vk_surface(void *user, VkInstance instance,
                                      VkSurfaceKHR *surface);
static void _framebuffer_size(void *user, uint32_t *width, uint32_t *height);
static void _surface_size(void *user, uint32_t *width, uint32_t *height);
static void _swap_gl(void *user);
static rn_result_t _present_gl(void *user, uint32_t width, uint32_t height,
                               const struct rn_damage_t *damage);
static double      _animation_clock(void *user);
static void        _rounded_rect(void *user, float x, float y, float width,
                                 float height, float radius, uint32_t color);
static bool        _initialize_scene(struct scene_t *scene, GLFWwindow *window,
                                     const struct options_t *options);
static void        _scrolling_node(struct lf_state_t             *leif,
                                   const struct scrolling_node_t *nodes, unsigned i);
static void        _node(struct scene_t *scene, const struct scene_node *nodes,
                         unsigned i, unsigned hovered);
static bool        _frame(struct scene_t *scene, unsigned frame, int kind,
                          bool *rendered);
static uint64_t    _cpu_ns(clockid_t clock);
static bool        _run_event(struct scene_t *scene, unsigned event, int kind,
                              struct results_t *results);
static bool _run(const struct options_t *options, struct results_t *results);
static bool _run_gpui(const struct options_t *options,
                      struct results_t       *results);
static void _add_results(struct results_t *sum, const struct results_t *part);
static void _metric(const char *name, double leif, double gpui,
                    unsigned events);
static void _print_comparison(const char *name, const struct comparison_t *pair,
                              unsigned events);

static bool _parse_count(const char *arg, unsigned minimum, unsigned *out) {
  if (*arg < '0' || *arg > '9')
    return false;

  char *end;
  errno = 0;
  unsigned long value = strtoul(arg, &end, 10);
  if (errno || *end || value < minimum || value > 10000)
    return false;

  *out = (unsigned)value;
  return true;
}

static bool _parse_options(int argc, char **argv, struct options_t *out) {
  *out = (struct options_t){.frames = 600, .warmup = 120};
  for (int i = 1; i < argc; i += 2) {
    if (i + 1 == argc)
      return false;

    const char *arg = argv[i];
    const char *value = argv[i + 1];
    if (!strcmp(arg, "-r") || !strcmp(arg, "--renderer") ||
        !strcmp(arg, "-renderer")) {
      if (strcmp(value, "gl") != 0 && strcmp(value, "vk") != 0)
        return false;

      out->vulkan = strcmp(value, "vk") == 0;
    } else if (!strcmp(arg, "-s") || !strcmp(arg, "--scene")) {
      out->scene = !strcmp(value, "all") ? SCENE_COUNT : scene_index(value);
      if (out->scene < 0)
        return false;
    } else if (!strcmp(arg, "-f") || !strcmp(arg, "--frames")) {
      if (!_parse_count(value, 1, &out->frames))
        return false;
    } else if (!strcmp(arg, "-w") || !strcmp(arg, "--warmup")) {
      if (!_parse_count(value, 0, &out->warmup))
        return false;
    } else {
      return false;
    }
  }

  return true;
}

static void _glfw_error(int code, const char *description) {
  fprintf(stderr, "GLFW error %d: %s\n", code, description);
}

static GLFWwindow *_create_window(bool vulkan) {
  glfwDefaultWindowHints();
  glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
  if (vulkan) {
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
  } else {
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_STENCIL_BITS, 8);
    glfwWindowHint(GLFW_CONTEXT_CREATION_API, GLFW_EGL_CONTEXT_API);
  }

  GLFWwindow *window =
      glfwCreateWindow(1280, 720, "Leif profiling", NULL, NULL);
  if (!window && !vulkan) {
    glfwWindowHint(GLFW_CONTEXT_CREATION_API, GLFW_NATIVE_CONTEXT_API);
    window = glfwCreateWindow(1280, 720, "Leif profiling", NULL, NULL);
  }

  if (window && !vulkan) {
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
  }

  return window;
}

static const char *const *_vk_extensions(void *user, uint32_t *count) {
  (void)user;
  return glfwGetRequiredInstanceExtensions(count);
}

static VkResult _vk_surface(void *user, VkInstance instance,
                            VkSurfaceKHR *surface) {
  return glfwCreateWindowSurface(instance, user, NULL, surface);
}

static void _framebuffer_size(void *user, uint32_t *width, uint32_t *height) {
  int w, h;
  glfwGetFramebufferSize(user, &w, &h);
  *width = w > 0 ? (uint32_t)w : 0;
  *height = h > 0 ? (uint32_t)h : 0;
}

static void _surface_size(void *user, uint32_t *width, uint32_t *height) {
  const struct scene_t *scene = glfwGetWindowUserPointer(user);
  *width = scene->width;
  *height = scene->height;
}

static void _swap_gl(void *user) {
  gpu_gl_end_query();
  glfwSwapBuffers(user);
}

static rn_result_t _present_gl(void *user, uint32_t width, uint32_t height,
                               const struct rn_damage_t *damage) {
  (void)width;
  (void)height;
  (void)damage;
  _swap_gl(user);
  return RN_OK;
}

static double _animation_clock(void *user) {
  return ((struct scene_t *)user)->animation_time;
}

static void _rounded_rect(void *user, float x, float y, float width,
                          float height, float radius, uint32_t color) {
  struct scene_t   *scene = user;
  struct rn_color_t tint = {
      (color >> 24) / 255.0f, ((color >> 16) & 255) / 255.0f,
      ((color >> 8) & 255) / 255.0f, (color & 255) / 255.0f};
  if (rn_draw_rect_rounded(scene->runara,
                           (struct rn_rect_t){x, y, width, height}, radius,
                           tint) != RN_OK)
    scene->draw_failed = true;
}

static bool _initialize_scene(struct scene_t *scene, GLFWwindow *window,
                              const struct options_t *options) {
  bool vulkan = options->vulkan;
  glfwSetWindowUserPointer(window, scene);
  _framebuffer_size(window, &scene->width, &scene->height);
  if (!scene->width || !scene->height)
    return false;

  const struct rn_vk_init_options_t vk = {
      .mode = RN_VK_TARGET_MANAGED,
      .user = window,
      .instance_extensions = _vk_extensions,
  };
  const struct rn_init_options_t runara = {
      .render_backend =
          vulkan ? RN_RENDER_BACKEND_VULKAN : RN_RENDER_BACKEND_OPENGL,
      .enable_damage = true,
      .gl_load_proc = vulkan ? NULL : gpu_gl_load_proc,
      .vk_options = vulkan ? &vk : NULL,
      .log.quiet = true,
  };
  struct lf_init_options_t leif_options = {
      .runara_options = &runara,
      .render_impl = {.render_rounded_rect = _rounded_rect},
      .render_state = scene,
      .animation_clock = _animation_clock,
      .animation_clock_user_data = scene,
  };
  scene->leif = lf_state_init(&leif_options);
  if (!scene->leif)
    return false;

  scene->runara = lf_runara_state(scene->leif);
  struct rn_state_t         *rn = scene->runara;
  struct rn_damage_target_t *target = NULL;
  rn_result_t                result = RN_OK;
  if (vulkan) {
    const struct rn_vk_surface_impl_t impl = {
        .user = window,
        .create_vk_surface = _vk_surface,
        .framebuffer_size = _surface_size,
        .disable_vsync = false,
        .allow_vsync_fallback = true,
    };
    struct rn_vk_managed_surface_t *surface;
    result = rn_vk_surface_create(rn, &impl, &surface);
    if (result == RN_OK)
      result = rn_damage_target_create(rn, NULL, &target);
  } else {
    result = RN_ERROR_BACKEND;
    if (glfwGetWindowAttrib(window, GLFW_CONTEXT_CREATION_API) ==
        GLFW_EGL_CONTEXT_API)
      result = rn_gl_egl_damage_target_create(
          rn, glfwGetEGLDisplay(), glfwGetEGLSurface(window), &target);

    if (result != RN_OK) {
      const struct rn_present_impl_t present = {
          .user = window,
          .present = _present_gl,
      };
      result = rn_damage_target_create(rn, &present, &target);
    }
  }

  if (result == RN_OK)
    result = rn_damage_target_set(rn, target);

  if (result != RN_OK) {
    fprintf(stderr, "Renderer initialization failed: %s\n",
            rn_result_to_str(result));
    return false;
  }

  lf_resize_canvas(scene->leif, scene->width, scene->height);
  unsigned first = options->scene == ZOOM ? ZOOM_MIN : 16;
  unsigned last = options->scene == ZOOM ? ZOOM_MAX : 16;
  for (unsigned size = first; size <= last; size++) {
    scene->fonts[size] = lf_font_load(scene->leif, RUNARA_FONT_PATH, size, 0);
    if (!scene->fonts[size]) {
      fprintf(stderr, "Could not load %s at %u px\n", RUNARA_FONT_PATH, size);
      return false;
    }
  }

  lf_use_font(scene->leif, scene->fonts[16]);
  lf_set_clear_color(scene->leif, 0x181818ff);
  return true;
}

static void _scrolling_node(struct lf_state_t             *leif,
                            const struct scrolling_node_t *nodes, unsigned i) {
  const struct scrolling_node_t *node = &nodes[i];
  unsigned center = LF_ALIGNMENT_HORZ_CENTER | LF_ALIGNMENT_VERT_CENTER;
  LF_STYLE(leif, fixed_width, node->width);
  LF_STYLE(leif, fixed_height, node->height);

  if (node->kind == SCROLL_TEXT) {
    LF_STYLE(leif, padding_left, 16);
    LF_STYLE(leif, text_color, node->color);
    LF_STYLE(leif, alignment, LF_ALIGNMENT_VERT_CENTER);
    lf_text(leif, node->label);
    return;
  }

  LF_STYLE(leif, color, node->color);
  if (node->kind == SCROLL_BUTTON) {
    LF_STYLE(leif, margin_x, 4);
    LF_STYLE(leif, corner_radius, 6);
    LF_STYLE(leif, alignment, center);
    LF_STYLE(leif, text_color, LF_WHITE);
    lf_button_id(leif, i, node->label);
    return;
  }

  if (node->kind == SCROLL_VIEW) {
    LF_STYLE(leif, direction, LF_LAYOUT_VERTICAL);
    LF_STYLE(leif, scrollable, true);
    LF_STYLE(leif, animation_id, node->scroll_id);
    if (i)
      LF_STYLE(leif, margin_x, 6);

    struct lf_scroll_list_t *previous =
        i ? &leif->previous_scrolls : &leif->scrolls;
    if (node->scroll_id <= previous->count)
      previous->items[node->scroll_id - 1].axes[1].offset = node->offset;
  } else {
    LF_STYLE(leif, alignment, center);
  }

  if (i)
    lf_div(leif);
  else
    lf_begin(leif);

  for (unsigned j = i + 1; j < node->end; j = nodes[j].end)
    _scrolling_node(leif, nodes, j);

  if (i)
    lf_div_end(leif);
}

static void _node(struct scene_t *scene, const struct scene_node *nodes,
                  unsigned i, unsigned hovered) {
  struct lf_state_t       *leif = scene->leif;
  const struct scene_node *node = &nodes[i];
  lf_set_next_style(
      leif,
      (struct lf_style_t){
          .fixed_width = node->width,
          .fixed_height = node->height,
          .sizing = i ? LF_SIZING_FIT_CONTENT : LF_SIZING_FIT_PARENT,
          .direction = node->column ? LF_LAYOUT_VERTICAL : LF_LAYOUT_HORIZONTAL,
          .alignment = node->center
                           ? LF_ALIGNMENT_HORZ_CENTER | LF_ALIGNMENT_VERT_CENTER
                           : LF_ALIGNMENT_HORZ_START | LF_ALIGNMENT_VERT_START,
          .margin_left = node->margin_left,
          .margin_right = node->margin_right,
          .margin_top = node->margin_top,
          .margin_bottom = node->margin_bottom,
          .padding_left = node->padding_left,
          .padding_right = node->padding_right,
          .padding_top = node->padding_top,
          .padding_bottom = node->padding_bottom,
          .color = node->color,
          .text_color = node->text_color,
          .corner_radius = node->radius,
          .animated = node->animation_id != 0,
          .animation_id = node->animation_id,
          .animation_time = 0.15f,
      });

  if (node->button_id) {
    struct lf_button_options_t button = {.id = node->button_id};
    struct lf_interaction_t    interaction =
        lf_button_ex(leif, node->label, &button);
    if (interaction.hovered != (node->button_id == hovered))
      scene->hover_correct = false;

    return;
  }

  if (node->label) {
    if (node->font_size)
      lf_use_font(leif, scene->fonts[node->font_size]);

    lf_text(leif, node->label);
    return;
  }

  if (i)
    lf_div(leif);
  else
    lf_begin(leif);

  for (unsigned j = i + 1; j < node->end; j = nodes[j].end)
    _node(scene, nodes, j, hovered);

  if (i)
    lf_div_end(leif);
}

static bool _frame(struct scene_t *scene, unsigned frame, int kind,
                   bool *rendered) {
  struct lf_state_t *leif = scene->leif;
  scene->animation_time = (double)frame / 60.0;
  if (kind == SCROLLING) {
    _scrolling_node(leif, scrolling_layout(frame), 0);
  } else {
    const struct scene_node *nodes = scene_layout(kind, frame);
    unsigned                 step = frame % 8;
    unsigned hovered = kind == ALIGNED && (step < 4 || step == 7) ? 55 : 0;
    scene->hover_correct = true;
    _node(scene, nodes, 0, hovered);
  }

  *rendered = lf_end(leif);
  if (scene->draw_failed || leif->draw_cmds_failed ||
      (*rendered && !leif->frame_valid))
    return false;

  if (*rendered && rn_frame_skipped(scene->runara)) {
    lf_invalidate_frame(leif);
    *rendered = false;
  }

  return rn_set_frame_damage(scene->runara, NULL) == RN_OK;
}

static uint64_t _cpu_ns(clockid_t clock) {
  struct timespec time;
  if (clock_gettime(clock, &time) != 0) {
    perror("clock_gettime");
    exit(EXIT_FAILURE);
  }

  return (uint64_t)time.tv_sec * UINT64_C(1000000000) + (uint64_t)time.tv_nsec;
}

/* each input can require one follow-up to correct hover after layout */
#define ALIGNED_MAX_PASSES 2

static bool _run_event(struct scene_t *scene, unsigned event, int kind,
                       struct results_t *results) {
  bool aligned = kind == ALIGNED;
  for (unsigned pass = 0; pass < ALIGNED_MAX_PASSES; pass++) {
    bool rendered;
    if (!results) {
      if (!_frame(scene, event, kind, &rendered))
        return false;
    } else {
      gpu_timer_begin(results->passes);
      double   wall_start = glfwGetTime();
      uint64_t cpu_start = _cpu_ns(CLOCK_THREAD_CPUTIME_ID);
      bool     ok = _frame(scene, event, kind, &rendered);
      results->cpu_ns += _cpu_ns(CLOCK_THREAD_CPUTIME_ID) - cpu_start;
      results->wall_ms += 1000.0 * (glfwGetTime() - wall_start);
      gpu_timer_end();
      if (!ok)
        return false;

      results->passes++;
      if (rendered) {
        results->rendered++;
        uint64_t                area = (uint64_t)scene->width * scene->height;
        uint64_t                pixels = 0;
        struct rn_damage_rect_t rect;
        for (size_t j = 0; rn_get_frame_damage_rect(scene->runara, j, &rect);
             j++)
          pixels += (uint64_t)rect.width * rect.height;

        results->pixels += pixels;
        if (pixels < area)
          results->partial++;
      }
    }

    if (!aligned)
      return true;

    if (!lf_take_update_request(scene->leif)) {
      if (!scene->hover_correct)
        fprintf(stderr, "Incorrect hover after event %u\n", event);

      return scene->hover_correct;
    }
  }

  fprintf(stderr, "UI did not settle after event %u\n", event);
  return false;
}

static bool _run(const struct options_t *options, struct results_t *results) {
  GLFWwindow *window = _create_window(options->vulkan);
  if (!window)
    return false;

  struct scene_t scene = {0};
  bool           ok = _initialize_scene(&scene, window, options);
  if (ok) {
    results->width = scene.width;
    results->height = scene.height;
    if (options->scene == ALIGNED)
      lf_cursor_pos_event(scene.leif, scene.width * 0.5f, scene.height * 0.5f);

    unsigned passes = options->scene == ALIGNED ? ALIGNED_MAX_PASSES : 1;
    unsigned capacity = options->frames * passes;
    ok = gpu_timer_init(scene.runara, options->vulkan, capacity);
    if (!ok)
      fputs("Cannot initialize Leif hardware GPU timing\n", stderr);

    uint64_t start = 0;
    for (unsigned i = 0; ok && i < options->warmup + options->frames; i++) {
      if (i == options->warmup)
        start = _cpu_ns(CLOCK_PROCESS_CPUTIME_ID);

      glfwPollEvents();
      uint32_t width, height;
      _framebuffer_size(window, &width, &height);
      if (glfwWindowShouldClose(window) || width != results->width ||
          height != results->height) {
        fputs("Window closed or framebuffer size changed during measurement\n",
              stderr);
        ok = false;
        break;
      }

      ok = _run_event(&scene, i, options->scene,
                      i < options->warmup ? NULL : results);
      if (!ok)
        break;
    }

    results->process_ns = _cpu_ns(CLOCK_PROCESS_CPUTIME_ID) - start;
    results->gpu = gpu_timer_collect(results->rendered);
    if (ok && (!results->gpu.available ||
               (results->rendered && !results->gpu.total_ns))) {
      fputs("Incomplete Leif GPU timings\n", stderr);
      ok = false;
    }
  }

  lf_state_fini(scene.leif);
  glfwDestroyWindow(window);
  return ok;
}

static bool _run_gpui(const struct options_t *options,
                      struct results_t       *results) {
  char command[sizeof(RUNARA_FONT_PATH) + 96];
  int  length =
      snprintf(command, sizeof(command),
               "sh gpui/run.sh %s %s %u %u '" RUNARA_FONT_PATH "'",
               options->vulkan ? "vk" : "gl", scene_names[options->scene],
               options->frames, options->warmup);
  if (length < 0 || (size_t)length >= sizeof(command))
    return false;

  FILE *pipe = popen(command, "r");
  if (!pipe)
    return false;

  int fields = fscanf(
      pipe, "GPUI %u %u %u %" SCNu64 " %lf %u %lf %" SCNu64, &results->width,
      &results->height, &results->passes, &results->cpu_ns, &results->wall_ms,
      &results->gpu.samples, &results->gpu.total_ns, &results->process_ns);
  if (pclose(pipe) != 0 || fields != 8 || results->passes != options->frames)
    return false;

  results->rendered = results->passes;
  results->gpu.available = results->gpu.samples == results->passes;
  return true;
}

static void _add_results(struct results_t *sum, const struct results_t *part) {
  sum->cpu_ns += part->cpu_ns;
  sum->process_ns += part->process_ns;
  sum->wall_ms += part->wall_ms;
  sum->gpu.available =
      (!sum->passes || sum->gpu.available) && part->gpu.available;
  sum->gpu.total_ns += part->gpu.total_ns;
  sum->gpu.samples += part->gpu.samples;
  sum->passes += part->passes;
  sum->rendered += part->rendered;
  sum->partial += part->partial;
  sum->pixels += part->pixels;
  sum->width = part->width;
  sum->height = part->height;
}

static void _metric(const char *name, double leif, double gpui,
                    unsigned events) {
  double scale = 1.0 / (1000.0 * events);
  printf("  %-15s %12.3f %12.3f", name, leif * scale, gpui * scale);
  if (gpui > 0)
    printf("  %+8.1f%%", 100.0 * (leif / gpui - 1.0));

  putchar('\n');
}

static void _print_comparison(const char *name, const struct comparison_t *pair,
                              unsigned events) {
  const struct results_t *leif = &pair->leif, *gpui = &pair->gpui;
  printf("\n%s (%u events)\n", name, events);
  printf("  %-15s %12s %12s %10s\n", "us/event", "Leif", "GPUI", "Leif delta");
  _metric("CPU thread", leif->cpu_ns, gpui->cpu_ns, events);
  _metric("CPU process", leif->process_ns, gpui->process_ns, events);
  if (leif->gpu.available && gpui->gpu.available)
    _metric("GPU render", leif->gpu.total_ns, gpui->gpu.total_ns, events);
  else
    printf("  GPU render unavailable (timed %u/%u Leif, %u/%u GPUI)\n",
           leif->gpu.samples, leif->rendered, gpui->gpu.samples,
           gpui->rendered);

  printf("  Callback wall time (ms/event)    Leif %.3f    GPUI %.3f\n",
         leif->wall_ms / events, gpui->wall_ms / events);
  printf("  Leif passes %u (follow-ups %u), %u full, %u partial, %u skipped, "
         "%.1f%% pixels/event\n",
         leif->passes, leif->passes - events, leif->rendered - leif->partial,
         leif->partial, leif->passes - leif->rendered,
         100.0 * leif->pixels / ((double)events * leif->width * leif->height));
  fflush(stdout);
}

int main(int argc, char **argv) {
  struct options_t options;
  if (!_parse_options(argc, argv, &options)) {
    fputs("Invalid arguments. Try 'benchmark.sh --help'.\n", stderr);
    return 2;
  }

  if (system("sh gpui/run.sh --build") != 0)
    return 1;

  glfwSetErrorCallback(_glfw_error);
  bool                all = options.scene == SCENE_COUNT;
  struct comparison_t total = {0};
  printf("Leif + Runara (damage) vs GPUI 0.3.0 (wgpu), both %s, 1280x720, %u "
         "warmup per scene\n",
         options.vulkan ? "Vulkan" : "OpenGL", options.warmup);
  puts("Negative deltas mean lower Leif time. Process CPU includes event loops "
       "and driver threads.");
  puts("GPU timing excludes presentation. Skips and follow-ups count toward "
       "the triggering event.");
  puts("GPUI receives one refresh per event. Callback wall time includes "
       "presentation waits and excludes time between callbacks.");
  fflush(stdout);
  int first = all ? 0 : options.scene;
  int end = all ? SCENE_COUNT : first + 1;
  for (int i = first; i < end; i++) {
    options.scene = i;
    struct comparison_t pair = {0};
    fprintf(stderr, "Running %s (%u events per framework)\n", scene_names[i],
            options.frames);
    if (!glfwInit())
      return 1;

    bool ok = _run(&options, &pair.leif);
    glfwTerminate();
    if (!ok || !_run_gpui(&options, &pair.gpui)) {
      fprintf(stderr, "%s failed for %s\n", ok ? "GPUI" : "Leif",
              scene_names[i]);
      return 1;
    }

    if (pair.leif.width != pair.gpui.width ||
        pair.leif.height != pair.gpui.height) {
      fputs("Framebuffer dimensions differed between benchmark runs\n", stderr);
      return 1;
    }

    _print_comparison(scene_names[i], &pair, options.frames);
    _add_results(&total.leif, &pair.leif);
    _add_results(&total.gpui, &pair.gpui);
  }

  if (all)
    _print_comparison("All scenes", &total, SCENE_COUNT * options.frames);

  return 0;
}
