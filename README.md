<img align="left" style="width:100px" src="https://github.com/cococry/leif/blob/leif-2.0/branding/logo.png" width="100px">

**leif.h is a single-header, high-performance immediate-mode UI framework**

***TL;DR:*** leif is a single-header library that accumulates UI elements along with input events and produces **packed draw commands** alongside **damaged regions**, [reducing frame-times by up to 50% and GPU times by up to 80%](https://github.com/cococry/leif/tree/leif-2.0#captured-profiling-samples) compared with full composition.      

The library is designed to give embedding applications full control over their event loop, explicitly supporting **both blocking and polling loops**. Write intimidate-mode UI even in a blocking application just as you would in a polling one, and have fun with all that extra battery life. 

**Layout, animations, and a comprehensive styling system** all fit naturally together out of the box. All you need to bring is a renderer and, if your application is interactive, an input backend.

leif also comes with batteries included, if you like. [runara](https://github.com/cococry/runara), a high-performance Vulkan and OpenGL renderer, is fully integrated and enabled by default.    

---

## Features
- Single header C library with libc as its only dependency  
- Simple, immediate-mode API 
- Fast, modular layout system
- Built-in **damage tracking**
- Comprehensive **styling system**
- Highly **customizable animations** 
- Support for **both polling and blocking** event loops
- Optional, high-performance Vulkan and OpenGL renderer, enabled by default
- Slim, readable, **bloat-free codebase**

## Example using GLFW

```c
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
```

## Building 

Assuming you want to use the builtin renderer, follow the [build and install instructions for runara](https://github.com/cococry/runara). Leif expects a globally installed runara, so make sure you install it. 

To build your application, simply build it as you normally would and make sure you're defining `LEIF_IMPLEMENTATION` once before including `leif.h`. 
If you are using leif with runara, link with `-lrunara` when building. 

## Performance 

If you want to profile leif on your own machine, use the shipped benchmark script that profiles the same scene(s) across different configurations of [Nuklear](https://github.com/Immediate-Mode-UI/Nuklear) and leif:

OpenGL backed renderer:
```console
./profiling/benchmark.sh -renderer gl --frames 10000 --warmup 0
``` 

Vulkan backed renderer:
```console
./profiling/benchmark.sh -renderer vk --frames 10000 --warmup 0
``` 

 > [!NOTE]
> Both nuklear and leif use [runara]((https://github.com/cococry/runara)) for rendering in the benchmark.

### Captured profiling samples

<img width="800px" src="https://github.com/cococry/leif/blob/leif-2.0/branding/rx7900xtx-profiling.png">
This was captured on an AMD RX7900 XTX GPU along with a Ryzen 7 3700x CPU.
