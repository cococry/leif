#define GLFW_INCLUDE_VULKAN
#define GLFW_EXPOSE_NATIVE_EGL
#include <GLFW/glfw3.h>
#include <GLFW/glfw3native.h>

#include "aligned.h"
#include "gpu_timer.h"
#include "messy.h"
#include "runara/opengl.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define LEIF_IMPLEMENTATION
#include "leif.h"

/* the dedicated texture pipeline is used for rounded backgrounds. */
#define ROUNDED_FRAGMENT(pixel)                                                \
  "void main() {\n"                                                            \
  "  vec2 pixel = " pixel ";\n"                                                \
  "  float radius = v_uv.x;\n"                                                 \
  "  vec2 half_size = v_rect.zw * 0.5;\n"                                      \
  "  vec2 q = abs(pixel - v_rect.xy - half_size) - half_size + radius;\n"      \
  "  float coverage;\n"                                                        \
  "  if (min(q.x, q.y) <= 0.0) {\n"                                            \
  "    coverage = clamp(radius + 0.5 - max(q.x, q.y), 0.0, 1.0);\n"            \
  "  } else {\n"                                                               \
  "    float d2 = dot(q, q);\n"                                                \
  "    if (d2 >= v_uv.y + radius + 0.25) discard;\n"                           \
  "    coverage = radius >= 0.5 && d2 <= v_uv.y - radius + 0.25\n"             \
  "        ? 1.0 : clamp(radius + 0.5 - sqrt(d2), 0.0, 1.0);\n"                \
  "  }\n"                                                                      \
  "  out_color = vec4(v_color.rgb, v_color.a * coverage);\n"                   \
  "}\n"

static const char _rounded_gl[] =
    "#version 330 core\n"
    "in vec2 v_uv;\n"
    "in vec4 v_color;\n"
    "flat in vec4 v_rect;\n"
    "uniform vec2 u_screen_size;\n"
    "out vec4 out_color;\n" ROUNDED_FRAGMENT(
        "vec2(gl_FragCoord.x, u_screen_size.y - gl_FragCoord.y)");

static const char _rounded_vk[] =
    "#version 450\n"
    "layout(location = 0) in vec2 v_uv;\n"
    "layout(location = 1) in vec4 v_color;\n"
    "layout(location = 5) flat in vec4 v_rect;\n"
    "layout(location = 0) out vec4 out_color;\n" ROUNDED_FRAGMENT(
        "gl_FragCoord.xy");

#undef ROUNDED_FRAGMENT

struct options_t {
  bool     vulkan, aligned;
  unsigned frames, warmup;
};

struct results_t {
  unsigned            passes, rendered, partial;
  uint32_t            width, height;
  uint64_t            cpu_ns, pixels;
  double              wall_ms;
  struct gpu_result_t gpu;
};

enum benchmark_mode_t {
  LEIF_DAMAGED,
  LEIF_FULL,
  NUKLEAR_FULL,
  LEIF_ALIGNED,
};

static const char *const _mode_names[] = {
    [LEIF_DAMAGED] = "Leif damaged",
    [LEIF_FULL] = "Leif full redraw",
    [NUKLEAR_FULL] = "Nuklear full redraw",
    [LEIF_ALIGNED] = "Leif aligned",
};

struct scene_t {
  struct lf_state_t      *leif;
  struct messy_nuklear_t *nuklear;
  struct rn_state_t      *runara;
  GLFWwindow             *window;
  uint32_t                width, height;
  struct rn_image_t       rounded_marker;
  double                  animation_time;
  bool                    draw_failed, vulkan;
  bool                    hover_correct;
};

static bool _parse_count(const char *arg, unsigned minimum, unsigned *out);
static bool _parse_options(int argc, char **argv, struct options_t *out);
static void _glfw_error(int code, const char *description);
static GLFWwindow        *_create_window(bool vulkan);
static const char *const *_vk_extensions(void *user, uint32_t *count);
static VkResult           _vk_surface(void *user, VkInstance instance,
                                      VkSurfaceKHR *surface);
static void _framebuffer_size(void *user, uint32_t *width, uint32_t *height);
static void _swap_gl(void *user);
static rn_result_t _present_gl(void *user, uint32_t width, uint32_t height,
                               const struct rn_damage_t *damage);
static double      _animation_clock(void *user);
static void        _rounded_rect(void *user, float x, float y, float width,
                                 float height, float radius, uint32_t color);
static bool        _initialize_scene(struct scene_t *scene, GLFWwindow *window,
                                     bool vulkan, enum benchmark_mode_t mode);
static bool _submit_damage(struct lf_state_t *leif, struct rn_state_t *runara);
static bool _frame(struct scene_t *scene, unsigned frame,
                   enum benchmark_mode_t mode, bool *rendered);
static uint64_t _thread_cpu_ns(void);
static bool     _run_event(struct scene_t *scene, unsigned event,
                           enum benchmark_mode_t mode, struct results_t *results);
static bool _run(const struct options_t *options, enum benchmark_mode_t mode,
                 struct results_t *results);
static void _print_mode(enum benchmark_mode_t   mode,
                        const struct results_t *results, unsigned frames);
static void _print_delta(const char *name, double value, double reference);
static void _print_comparison(enum benchmark_mode_t   mode,
                              const struct results_t *value,
                              enum benchmark_mode_t   baseline,
                              const struct results_t *reference);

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

    const char *value = argv[i + 1];
    if (strcmp(argv[i], "-renderer") == 0) {
      if (strcmp(value, "gl") != 0 && strcmp(value, "vk") != 0)
        return false;

      out->vulkan = strcmp(value, "vk") == 0;
    } else if (strcmp(argv[i], "--scene") == 0) {
      if (strcmp(value, "messy") != 0 && strcmp(value, "aligned") != 0)
        return false;

      out->aligned = strcmp(value, "aligned") == 0;
    } else if (strcmp(argv[i], "--frames") == 0) {
      if (!_parse_count(value, 1, &out->frames))
        return false;
    } else if (strcmp(argv[i], "--warmup") == 0) {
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
    glfwSwapInterval(0);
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
  struct scene_t *scene = user;
  rn_result_t     result =
      messy_draw_rect(scene->runara, &scene->rounded_marker,
                      (struct rn_rect_t){x, y, width, height}, radius, color);
  if (result != RN_OK)
    scene->draw_failed = true;
}

static bool _initialize_scene(struct scene_t *scene, GLFWwindow *window,
                              bool vulkan, enum benchmark_mode_t mode) {
  bool damaged = mode != LEIF_FULL && mode != NUKLEAR_FULL;
  scene->window = window;
  scene->vulkan = vulkan;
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
      .enable_damage = damaged,
      .gl_load_proc = vulkan ? NULL : gpu_gl_load_proc,
      .vk_options = vulkan ? &vk : NULL,
      .shader_fragment_dedicated_src = vulkan ? _rounded_vk : _rounded_gl,
  };
  if (mode == NUKLEAR_FULL) {
    scene->runara = rn_state_init(&runara);
    scene->nuklear = messy_nuklear_init(RUNARA_FONT_PATH);
    if (!scene->runara || !scene->nuklear)
      return false;
  } else {
    struct lf_init_options_t leif_options = {
        .runara_options = &runara,
        .render_impl = {.render_rounded_rect = _rounded_rect},
        .render_state = scene,
        .present = !vulkan && !damaged ? _swap_gl : NULL,
        .present_user_data = window,
        .animation_clock = _animation_clock,
        .animation_clock_user_data = scene,
    };
    scene->leif = lf_state_init(&leif_options);
    if (!scene->leif)
      return false;

    scene->runara = lf_runara_state(scene->leif);
  }

  struct rn_state_t         *rn = scene->runara;
  struct rn_damage_target_t *target = NULL;
  rn_result_t                result = RN_OK;
  if (vulkan) {
    const struct rn_vk_surface_impl_t impl = {
        .user = window,
        .create_vk_surface = _vk_surface,
        .framebuffer_size = _framebuffer_size,
        .disable_vsync = true,
        .allow_vsync_fallback = true,
    };
    struct rn_vk_managed_surface_t *surface;
    result = rn_vk_surface_create(rn, &impl, &surface);
    if (result == RN_OK && damaged)
      result = rn_damage_target_create(rn, NULL, &target);
  } else if (damaged) {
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

  if (result == RN_OK && damaged)
    result = rn_damage_target_set(rn, target);

  if (result == RN_OK) {
    const uint8_t white[] = {255, 255, 255, 255};
    result = rn_image_dedicated(rn, 1, 1, white, sizeof(white),
                                &scene->rounded_marker);
  }

  if (result != RN_OK) {
    fprintf(stderr, "Renderer initialization failed: %s\n",
            rn_result_to_str(result));
    return false;
  }

  if (mode == NUKLEAR_FULL) {
    const struct rn_box_u32_t canvas = {.width = scene->width,
                                        .height = scene->height};
    rn_canvas_set_bounds(rn, &canvas);
    return true;
  }

  lf_resize_canvas(scene->leif, scene->width, scene->height);
  void *font = lf_font_load(scene->leif, RUNARA_FONT_PATH, 16, 0);
  if (!font) {
    fprintf(stderr, "Could not load %s\n", RUNARA_FONT_PATH);
    return false;
  }

  lf_use_font(scene->leif, font);
  lf_set_clear_color(scene->leif, MESSY_CLEAR_COLOR);
  return true;
}

static bool _submit_damage(struct lf_state_t *leif, struct rn_state_t *runara) {
  const struct lf_damage_t *damage = lf_get_damage_rects(leif);
  struct rn_damage_rect_t   rects[LF_MAX_DAMAGE_RECTS];
  struct rn_damage_t        frame_damage = {.rects = rects};
  if (damage) {
    frame_damage.count = damage->count;
    for (size_t i = 0; i < damage->count; i++) {
      const struct lf_damage_rect_t *rect = &damage->rects[i];
      rects[i] = (struct rn_damage_rect_t){rect->x, rect->y, rect->width,
                                           rect->height};
    }
  }

  return rn_set_frame_damage(runara, damage ? &frame_damage : NULL) == RN_OK;
}

static bool _frame(struct scene_t *scene, unsigned frame,
                   enum benchmark_mode_t mode, bool *rendered) {
  struct rn_state_t *rn = scene->runara;
  if (mode == NUKLEAR_FULL) {
    *rendered = messy_nuklear_draw(scene->nuklear, rn, &scene->rounded_marker,
                                   scene->width, scene->height, frame);
    if (*rendered && !scene->vulkan)
      _swap_gl(scene->window);

    return *rendered;
  }

  bool               damaged = mode != LEIF_FULL;
  struct lf_state_t *leif = scene->leif;
  scene->animation_time = (double)frame / 60.0;
  if (mode == LEIF_ALIGNED)
    scene->hover_correct = aligned_scene(leif, frame);
  else
    messy_scene(leif, frame);

  if (!damaged)
    lf_invalidate_frame(leif);

  if (mode == LEIF_DAMAGED && !_submit_damage(leif, rn))
    return false;

  *rendered = lf_end(leif);
  if (scene->draw_failed || leif->draw_cmds_failed ||
      (*rendered && !leif->frame_valid))
    return false;

  if (damaged) {
    if (*rendered && rn_frame_skipped(rn)) {
      lf_invalidate_frame(leif);
      *rendered = false;
    }

    return rn_set_frame_damage(rn, NULL) == RN_OK;
  }

  return *rendered;
}

static uint64_t _thread_cpu_ns(void) {
  struct timespec time;
  if (clock_gettime(CLOCK_THREAD_CPUTIME_ID, &time) != 0) {
    perror("CLOCK_THREAD_CPUTIME_ID");
    exit(EXIT_FAILURE);
  }

  return (uint64_t)time.tv_sec * UINT64_C(1000000000) + (uint64_t)time.tv_nsec;
}

/* each input can require one follow-up to correct hover after layout */
#define ALIGNED_MAX_PASSES 2

static bool _run_event(struct scene_t *scene, unsigned event,
                       enum benchmark_mode_t mode, struct results_t *results) {
  bool aligned = mode == LEIF_ALIGNED;
  for (unsigned pass = 0; pass < ALIGNED_MAX_PASSES; pass++) {
    bool rendered;
    if (!results) {
      if (!_frame(scene, event, mode, &rendered))
        return false;
    } else {
      gpu_timer_begin(results->passes);
      double   wall_start = glfwGetTime();
      uint64_t cpu_start = _thread_cpu_ns();
      bool     ok = _frame(scene, event, mode, &rendered);
      results->cpu_ns += _thread_cpu_ns() - cpu_start;
      results->wall_ms += 1000.0 * (glfwGetTime() - wall_start);
      gpu_timer_end();
      if (!ok)
        return false;

      results->passes++;
      if (rendered) {
        results->rendered++;
        uint64_t area = (uint64_t)scene->width * scene->height;
        uint64_t pixels = area;
        if (aligned || mode == LEIF_DAMAGED) {
          pixels = 0;
          struct rn_damage_rect_t rect;
          for (size_t j = 0; rn_get_frame_damage_rect(scene->runara, j, &rect);
               j++)
            pixels += (uint64_t)rect.width * rect.height;
        }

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

static bool _run(const struct options_t *options, enum benchmark_mode_t mode,
                 struct results_t *results) {
  const char *name = _mode_names[mode];
  fprintf(stderr, "%s run (%u warmup, %u measured)\n", name, options->warmup,
          options->frames);
  GLFWwindow *window = _create_window(options->vulkan);
  if (!window)
    return false;

  struct scene_t scene = {0};
  bool           ok = _initialize_scene(&scene, window, options->vulkan, mode);
  if (ok) {
    results->width = scene.width;
    results->height = scene.height;
    if (options->aligned)
      lf_cursor_pos_event(scene.leif, scene.width * 0.5f, scene.height * 0.5f);

    unsigned passes = options->aligned ? ALIGNED_MAX_PASSES : 1;
    gpu_timer_init(scene.runara, options->vulkan, options->frames * passes);

    for (unsigned i = 0; i < options->warmup + options->frames; i++) {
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

      ok = _run_event(&scene, i, mode, i < options->warmup ? NULL : results);
      if (!ok)
        break;
    }

    results->gpu = gpu_timer_collect(results->rendered);
  }

  if (!ok)
    fprintf(stderr, "%s benchmark run failed\n", name);

  if (mode == NUKLEAR_FULL) {
    messy_nuklear_fini(scene.nuklear);
    if (scene.runara)
      rn_state_fini(scene.runara);
  } else {
    lf_state_fini(scene.leif);
  }

  glfwDestroyWindow(window);
  return ok;
}

static void _print_mode(enum benchmark_mode_t   mode,
                        const struct results_t *results, unsigned frames) {
  bool        aligned = mode == LEIF_ALIGNED;
  const char *unit = aligned ? "event" : "frame";
  double      cpu_ms = (double)results->cpu_ns / 1e6;
  double      area = (double)results->width * results->height * frames;
  printf("\n%s\n", _mode_names[mode]);
  if (aligned)
    printf("  UI passes      %u total, %u follow-ups, %.3f passes/event\n",
           results->passes, results->passes - frames,
           (double)results->passes / frames);

  printf("  CPU thread     %10.3f ms total  %9.3f ms/%s\n"
         "  %s wall     %10.3f ms total  %9.3f ms/%s\n",
         cpu_ms, cpu_ms / frames, unit, aligned ? "Event" : "Frame",
         results->wall_ms, results->wall_ms / frames, unit);
  if (results->gpu.available) {
    double gpu_ms = results->gpu.total_ns / 1e6;
    printf("  GPU render     %10.3f ms total  %9.3f ms/%s (%u frames timed)\n",
           gpu_ms, gpu_ms / frames, unit, results->gpu.samples);
  } else {
    puts("  GPU render      unavailable (incomplete or unsupported timer "
         "queries)");
  }

  printf("  Redraws        %u full, %u partial, %u skipped\n"
         "  Redrawn area   %5.1f%% of framebuffer pixels across all %ss\n",
         results->rendered - results->partial, results->partial,
         results->passes - results->rendered,
         100.0 * (double)results->pixels / area, unit);
}

static void _print_delta(const char *name, double value, double reference) {
  printf("  %-12s  %+10.3f ms", name, value - reference);
  if (reference > 0)
    printf("  (%+.1f%%)", 100.0 * (value / reference - 1.0));

  putchar('\n');
}

static void _print_comparison(enum benchmark_mode_t   mode,
                              const struct results_t *value,
                              enum benchmark_mode_t   baseline,
                              const struct results_t *reference) {
  printf("\n%s minus %s (negative means lower time)\n", _mode_names[mode],
         _mode_names[baseline]);
  _print_delta("CPU thread", (double)value->cpu_ns / 1e6,
               (double)reference->cpu_ns / 1e6);
  _print_delta("Frame wall", value->wall_ms, reference->wall_ms);
  if (value->gpu.available && reference->gpu.available)
    _print_delta("GPU render", value->gpu.total_ns / 1e6,
                 reference->gpu.total_ns / 1e6);
  else
    puts("  GPU render    unavailable");
}

int main(int argc, char **argv) {
  struct options_t options;
  if (!_parse_options(argc, argv, &options)) {
    fprintf(stderr,
            "Usage: %s [--scene messy|aligned] [-renderer gl|vk] [--frames "
            "1-10000] "
            "[--warmup 0-10000]\n",
            argv[0]);
    return 2;
  }

  glfwSetErrorCallback(_glfw_error);
  if (!glfwInit())
    return 1;

  if (options.aligned) {
    struct results_t aligned = {0};
    bool             ok = _run(&options, LEIF_ALIGNED, &aligned);
    glfwTerminate();
    if (!ok)
      return 1;

    printf("Aligned scene (%s, %ux%u, %u measured events)\n",
           options.vulkan ? "Vulkan" : "OpenGL", aligned.width, aligned.height,
           options.frames);
    _print_mode(LEIF_ALIGNED, &aligned, options.frames);
    return 0;
  }

  struct results_t damaged = {0}, full = {0}, nuklear = {0};
  bool             ok = _run(&options, LEIF_DAMAGED, &damaged) &&
            _run(&options, LEIF_FULL, &full) &&
            _run(&options, NUKLEAR_FULL, &nuklear);
  glfwTerminate();
  if (!ok)
    return 1;

  if (damaged.width != full.width || damaged.height != full.height ||
      nuklear.width != full.width || nuklear.height != full.height) {
    fputs("Framebuffer dimensions differed between benchmark runs\n", stderr);
    return 1;
  }

  printf("Messy scene (%s, %ux%u, %u measured frames per mode)\n",
         options.vulkan ? "Vulkan" : "OpenGL", full.width, full.height,
         options.frames);
  _print_mode(LEIF_DAMAGED, &damaged, options.frames);
  _print_mode(LEIF_FULL, &full, options.frames);
  _print_mode(NUKLEAR_FULL, &nuklear, options.frames);
  _print_comparison(LEIF_DAMAGED, &damaged, LEIF_FULL, &full);
  _print_comparison(NUKLEAR_FULL, &nuklear, LEIF_FULL, &full);
  _print_comparison(NUKLEAR_FULL, &nuklear, LEIF_DAMAGED, &damaged);

  return 0;
}
