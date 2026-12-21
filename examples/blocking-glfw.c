#define _POSIX_C_SOURCE 200809L
#define GLFW_EXPOSE_NATIVE_EGL
#include <GLFW/glfw3.h>
#include <GLFW/glfw3native.h>
#include <math.h>
#include <runara/opengl.h>

#define LEIF_IMPLEMENTATION
#include "../leif.h"

#ifndef RUNARA_FONT_PATH
#define RUNARA_FONT_PATH                                                       \
  ".cache/runara-5.4.0/examples/IosevkaNerdFont-Regular.ttf"
#endif

static void       *_load_gl_proc(const char *name);
static rn_result_t _present(void *user, uint32_t width, uint32_t height,
                            const struct rn_damage_t *damage);
static void        _cursor_pos(GLFWwindow *window, double x, double y);
static void        _cursor_enter(GLFWwindow *window, int entered);
static void _mouse_button(GLFWwindow *window, int button, int action, int mods);
static void _scroll(GLFWwindow *window, double x, double y);
static void _focus(GLFWwindow *window, int focused);
static void _refresh(GLFWwindow *window);
static void _scene(struct lf_state_t *lf);

static void *_load_gl_proc(const char *name) {
  union {
    GLFWglproc proc;
    void      *pointer;
  } address = {.proc = glfwGetProcAddress(name)};

  return address.pointer;
}

static rn_result_t _present(void *user, uint32_t width, uint32_t height,
                            const struct rn_damage_t *damage) {
  (void)width;
  (void)height;
  (void)damage;
  glfwSwapBuffers(user);
  return RN_OK;
}

static void _cursor_pos(GLFWwindow *window, double x, double y) {
  int width, height, fb_width, fb_height;
  glfwGetWindowSize(window, &width, &height);
  glfwGetFramebufferSize(window, &fb_width, &fb_height);
  if (width > 0 && height > 0)
    lf_cursor_pos_event(glfwGetWindowUserPointer(window),
                        (float)(x * fb_width / width),
                        (float)(y * fb_height / height));
}

static void _cursor_enter(GLFWwindow *window, int entered) {
  if (!entered) {
    lf_cursor_pos_event(glfwGetWindowUserPointer(window), NAN, NAN);
    return;
  }

  double x, y;
  glfwGetCursorPos(window, &x, &y);
  _cursor_pos(window, x, y);
}

static void _mouse_button(GLFWwindow *window, int button, int action,
                          int mods) {
  (void)mods;
  if (button != GLFW_MOUSE_BUTTON_LEFT)
    return;

  double x, y;
  glfwGetCursorPos(window, &x, &y);
  _cursor_pos(window, x, y);
  lf_mouse_button_event(glfwGetWindowUserPointer(window), LF_MOUSE_BUTTON_LEFT,
                        action == GLFW_PRESS);
}

static void _scroll(GLFWwindow *window, double x, double y) {
  double cursor_x, cursor_y;
  glfwGetCursorPos(window, &cursor_x, &cursor_y);
  _cursor_pos(window, cursor_x, cursor_y);
  lf_scroll_event(glfwGetWindowUserPointer(window), (float)x, (float)y);
}

static void _focus(GLFWwindow *window, int focused) {
  if (!focused)
    lf_cancel_mouse_input(glfwGetWindowUserPointer(window));
}

static void _refresh(GLFWwindow *window) {
  lf_invalidate_frame(glfwGetWindowUserPointer(window));
}

static void _scene(struct lf_state_t *lf) {
  LF_STYLE(lf, direction, LF_LAYOUT_VERTICAL);
  LF_STYLE(lf, alignment, LF_ALIGNMENT_HORZ_CENTER);
  LF_STYLE(lf, padding, 24);
  lf_begin(lf);

  LF_STYLE(lf, text_color, LF_WHITE);
  LF_STYLE(lf, margin_bottom, 20);
  lf_text(lf, "Welcome to leif!");

  LF_STYLE(lf, fixed_width, 500);
  LF_STYLE(lf, fixed_height, 500);
  LF_STYLE(lf, direction, LF_LAYOUT_VERTICAL);
  LF_STYLE(lf, scrollable, true);
  LF_STYLE(lf, padding, 24);
  LF_STYLE(lf, margin_bottom, 20);
  LF_STYLE(lf, color, 0x242424ff);
  lf_div(lf);

  LF_STYLE(lf, text_color, LF_WHITE);
  lf_text(lf,
          "Lorem ipsum dolor sit amet, consectetur adipiscing elit, sed do "
          "eiusmod tempor incididunt ut labore et dolore magna aliqua. Ut "
          "enim ad minim veniam, quis nostrud exercitation ullamco laboris "
          "nisi ut aliquip ex ea commodo consequat. Duis aute irure dolor "
          "in reprehenderit in voluptate velit esse cillum dolore eu fugiat "
          "nulla pariatur. Excepteur sint occaecat cupidatat non proident, "
          "sunt in culpa qui officia deserunt mollit anim id est laborum. "
          "Sed ut perspiciatis unde omnis iste natus error sit voluptatem "
          "accusantium doloremque laudantium, totam rem aperiam, eaque ipsa "
          "quae ab illo inventore veritatis et quasi architecto beatae vitae "
          "dicta sunt explicabo. Nemo enim ipsam voluptatem quia voluptas "
          "sit aspernatur aut odit aut fugit, sed quia consequuntur magni "
          "dolores eos qui ratione voluptatem sequi nesciunt. Neque porro "
          "quisquam est, qui dolorem ipsum quia dolor sit amet, consectetur, "
          "adipisci velit, sed quia non numquam eius modi tempora incidunt "
          "ut labore et dolore magna.");
  lf_div_end(lf);

  LF_STYLE(lf, sizing, LF_SIZING_FIT_CONTENT);
  LF_STYLE(lf, direction, LF_LAYOUT_HORIZONTAL);
  LF_STYLE(lf, alignment, LF_ALIGNMENT_HORZ_CENTER);
  lf_div(lf);

  const char *labels[] = {"Click me!", "No, click me!", "Noo, me!"};
  for (size_t i = 0; i < sizeof(labels) / sizeof(*labels); i++) {
    LF_STYLE(lf, color, 0x3478f6ff);
    LF_STYLE(lf, text_color, LF_WHITE);
    LF_STYLE(lf, padding_x, 16);
    LF_STYLE(lf, padding_y, 12);
    LF_STYLE(lf, margin_right, i < 2 ? 12 : 0);
    if (lf_button(lf, labels[i]))
      puts(labels[i]);
  }

  lf_div_end(lf);
}

int main(void) {
  if (!glfwInit())
    return 1;

  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
  glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
  glfwWindowHint(GLFW_STENCIL_BITS, 8);
  glfwWindowHint(GLFW_CONTEXT_CREATION_API, GLFW_EGL_CONTEXT_API);

  GLFWwindow *window =
      glfwCreateWindow(800, 760, "Leif - blocking", NULL, NULL);
  if (!window) {
    glfwWindowHint(GLFW_CONTEXT_CREATION_API, GLFW_NATIVE_CONTEXT_API);
    window = glfwCreateWindow(800, 760, "Leif - blocking", NULL, NULL);
  }

  if (!window) {
    glfwTerminate();
    return 1;
  }

  glfwMakeContextCurrent(window);
  glfwSwapInterval(1);

  /* Leif will initialize its runara state from our options. You can, for
   * example, initialize runara with Vulkan options if you want leif to render
   * through Vulkan. */
  const struct rn_init_options_t runara = {
      .render_backend = RN_RENDER_BACKEND_OPENGL,
      .enable_damage = true,
      .gl_load_proc = _load_gl_proc,
  };
  struct lf_state_t *lf = lf_state_init(&(struct lf_init_options_t){
      .runara_options = &runara,
  });
  if (!lf) {
    glfwDestroyWindow(window);
    glfwTerminate();
    return 1;
  }

  /* Runara plubming to create a damage target for our window. */
  struct rn_state_t         *rn = lf_runara_state(lf);
  struct rn_damage_target_t *target = NULL;
  rn_result_t                result = RN_ERROR_BACKEND;
  if (glfwGetWindowAttrib(window, GLFW_CONTEXT_CREATION_API) ==
      GLFW_EGL_CONTEXT_API)
    result = rn_gl_egl_damage_target_create(rn, glfwGetEGLDisplay(),
                                            glfwGetEGLSurface(window), &target);

  if (result != RN_OK) {
    const struct rn_present_impl_t present = {
        .user = window,
        .present = _present,
    };
    result = rn_damage_target_create(rn, &present, &target);
  }

  int status = 1;
  if (result == RN_OK)
    result = rn_damage_target_set(rn, target);

  if (result != RN_OK) {
    fprintf(stderr, "Cannot set up damage tracking: %s\n",
            rn_result_to_str(result));
    goto cleanup;
  }

  void *font = lf_font_load(lf, RUNARA_FONT_PATH, 24, 0);
  if (!font)
    goto cleanup;

  lf_use_font(lf, font);
  lf_set_clear_color(lf, 0x181818ff);
  glfwSetWindowUserPointer(window, lf);
  glfwSetCursorPosCallback(window, _cursor_pos);
  glfwSetCursorEnterCallback(window, _cursor_enter);
  glfwSetMouseButtonCallback(window, _mouse_button);
  glfwSetScrollCallback(window, _scroll);
  glfwSetWindowFocusCallback(window, _focus);
  glfwSetWindowRefreshCallback(window, _refresh);
  _cursor_enter(window, glfwGetWindowAttrib(window, GLFW_HOVERED));

  while (!glfwWindowShouldClose(window)) {
    int width, height;
    glfwGetFramebufferSize(window, &width, &height);
    if (width == 0 || height == 0 ||
        glfwGetWindowAttrib(window, GLFW_ICONIFIED)) {
      lf_cancel_mouse_input(lf);
      glfwWaitEvents();
      continue;
    }

    /* Provide our canvas size to leif */
    lf_resize_canvas(lf, (uint32_t)width, (uint32_t)height);

    /* Draw once before waiting, so the window is ready right away. */
    _scene(lf);

    /* lf_end draws and presents only when something changed. */
    lf_end(lf);

    /* leif may need another pass for things like animations, so poll in this
     * case. lf_take_update_request() will return true every time an animation or 
     * anything else that needs per-frame updating is still active. */
    if (lf_take_update_request(lf)) {
      glfwPollEvents();
    } else {
      /* otherwise sleep until GLFW receives an event. */
      glfwWaitEvents();
    }
  }

  status = 0;
cleanup:
  if (target)
    rn_damage_target_destroy(rn, target);

  lf_state_fini(lf);
  glfwDestroyWindow(window);
  glfwTerminate();
  return status;
}
