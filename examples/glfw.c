#define _POSIX_C_SOURCE 200809L
#include <GLFW/glfw3.h>

#define LEIF_IMPLEMENTATION
#include "../leif.h"

static void *load_gl_proc(const char *name) {
  union {
    GLFWglproc proc;
    void      *pointer;
  } address = {.proc = glfwGetProcAddress(name)};
  return address.pointer;
}

static void cursor_pos(GLFWwindow *window, double x, double y) {
  int width, height, fb_width, fb_height;
  glfwGetWindowSize(window, &width, &height);
  glfwGetFramebufferSize(window, &fb_width, &fb_height);
  if (width > 0 && height > 0)
    lf_cursor_pos_event(glfwGetWindowUserPointer(window),
                        (float)(x * fb_width / width),
                        (float)(y * fb_height / height));
}

static void mouse_button(GLFWwindow *window, int button, int action, int mods) {
  (void)mods;
  if (button == GLFW_MOUSE_BUTTON_LEFT) {
    double x, y;
    glfwGetCursorPos(window, &x, &y);
    cursor_pos(window, x, y);
    lf_mouse_button_event(glfwGetWindowUserPointer(window),
                          LF_MOUSE_BUTTON_LEFT, action == GLFW_PRESS);
  }
}

int main(void) {
  if (!glfwInit())
    return 1;

  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
  glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);

  GLFWwindow *window = glfwCreateWindow(640, 480, "Leif", NULL, NULL);
  if (!window) {
    glfwTerminate();
    return 1;
  }

  glfwMakeContextCurrent(window);
  glfwSwapInterval(1);

  /* Initialize runara with OpenGL */
  struct rn_init_options_t runara = {
      .render_backend = RN_RENDER_BACKEND_OPENGL,
      .gl_load_proc = load_gl_proc,
  };
  /* Pass our Initialized runara context to leif */
  struct lf_state_t *lf = lf_state_init(&(struct lf_init_options_t){
      .runara_options = &runara,
      .disable_damage = true,
  });

  if (!lf) {
    glfwDestroyWindow(window);
    glfwTerminate();
    return 1;
  }

  /* Load the inter font */
  void *font =
      lf_font_load(lf, "/usr/share/fonts/TTF/inter/Inter-Regular.ttf", 24, 0);
  if (!font) {
    lf_state_fini(lf);
    glfwDestroyWindow(window);
    glfwTerminate();
    return 1;
  }
  /* Use it as the font for all subsequent text */
  lf_use_font(lf, font);

  lf_set_clear_color(lf, 0x181818ff);

  glfwSetWindowUserPointer(window, lf);
  glfwSetCursorPosCallback(window, cursor_pos);
  glfwSetMouseButtonCallback(window, mouse_button);

  while (!glfwWindowShouldClose(window)) {
    glfwPollEvents();

    int width, height;
    glfwGetFramebufferSize(window, &width, &height);
    if (width == 0 || height == 0) {
      lf_cancel_mouse_input(lf);
      glfwWaitEvents();
      continue;
    }
    lf_resize_canvas(lf, (uint32_t)width, (uint32_t)height);

    LF_STYLE(lf, direction, LF_LAYOUT_VERTICAL);
    LF_STYLE(lf, padding, 24);
    lf_begin(lf);

    LF_STYLE(lf, text_color, LF_WHITE);
    LF_STYLE(lf, margin_bottom, 16);
    lf_text(lf, "Welcome to Leif");

    LF_STYLE(lf, color, 0x3478f6ff);
    LF_STYLE(lf, text_color, LF_WHITE);
    LF_STYLE(lf, padding_x, 20);
    LF_STYLE(lf, padding_y, 10);
    if (lf_button(lf, "Got it"))
      glfwSetWindowShouldClose(window, GLFW_TRUE);

    lf_end(lf);
    glfwSwapBuffers(window);
  }

  lf_state_fini(lf);
  glfwDestroyWindow(window);
  glfwTerminate();
  return 0;
}
