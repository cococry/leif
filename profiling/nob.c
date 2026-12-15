#define _POSIX_C_SOURCE 200809L
#define NOB_IMPLEMENTATION
#include "nob.h"

#include <ctype.h>

#define FAITH        "../.."
#define RUNARA       FAITH "/vendor/runara"
#define RENDERER     FAITH "/src/ui/renderer"
#define SHADERS      FAITH "/src/ui/shaders"
#define GENERATOR    FAITH "/tools/make_vk_shaders.py"
#define BUILD        ".cache/release"
#define RUNARA_BUILD BUILD "/runara"

static bool _link_flags(Nob_Cmd *cmd);
static bool _build_runara(void);
static bool _build_shaders(const char *header);
static bool _build_benchmark(void);

static bool _link_flags(Nob_Cmd *cmd) {
  const char *path = BUILD "/pkg-flags";
  Nob_Cmd     pkg = {0};
  nob_cmd_append(&pkg, "pkg-config", "--libs", "glfw3", "gl", "vulkan",
                 "shaderc", "harfbuzz", "freetype2", "icu-uc", "icu-i18n");

  bool ok = nob_cmd_run(&pkg, .stdout_path = path);
  nob_cmd_free(pkg);
  if (!ok)
    return false;

  Nob_String_Builder output = {0};
  ok = nob_read_entire_file(path, &output);
  if (ok) {
    Nob_String_View rest = nob_sv_trim(nob_sb_to_sv(output));
    while (rest.count) {
      size_t length = 0;
      while (length < rest.count && !isspace((unsigned char)rest.data[length]))
        length++;

      Nob_String_View word = nob_sv_chop_left(&rest, length);
      nob_cmd_append(cmd, nob_temp_sv_to_cstr(word));
      rest = nob_sv_trim_left(rest);
    }
  }

  nob_sb_free(output);
  return ok;
}

static bool _build_runara(void) {
  const char *ninja = RUNARA_BUILD "/build.ninja";
  int         configure = nob_needs_rebuild1(ninja, "nob.c");
  if (configure < 0)
    return false;

  Nob_Cmd cmd = {0};
  if (configure) {
    nob_cmd_append(&cmd, "meson", "setup", RUNARA_BUILD, RUNARA,
                   "--buildtype=release", "-Dbackends=all", "-Dmodules=text",
                   "--wrap-mode=nodownload");
    if (nob_file_exists(ninja) == 1)
      nob_cmd_append(&cmd, "--reconfigure");

    if (!nob_cmd_run(&cmd))
      return false;
  }

  nob_cmd_append(&cmd, "meson", "compile", "-C", RUNARA_BUILD);
  bool ok = nob_cmd_run(&cmd);
  nob_cmd_free(cmd);
  return ok;
}

static bool _build_shaders(const char *header) {
  const char *inputs[] = {
      GENERATOR,
      SHADERS "/rounded-gl.frag",
      SHADERS "/rounded-vk.frag",
      SHADERS "/rounded.glsl",
      SHADERS "/sample_texture.glsl",
  };
  int rebuild = nob_needs_rebuild(header, inputs, NOB_ARRAY_LEN(inputs));
  if (rebuild <= 0)
    return rebuild == 0;

  Nob_Cmd cmd = {0};
  nob_cmd_append(&cmd, "python3", GENERATOR, "glslangValidator", header);
  bool ok = nob_cmd_run(&cmd);
  nob_cmd_free(cmd);
  return ok;
}

static bool _build_benchmark(void) {
  const char *runara_lib = RUNARA_BUILD "/librunara.a";
  const char *shaders = BUILD "/faith_ui_shaders.h";
  if (!_build_runara() || !_build_shaders(shaders))
    return false;

  const char *sources[] = {"benchmark.c", "messy.c", "gpu_timer.c",
                           RENDERER ".c"};
  const char *inputs[] = {
      "nob.c",
      "benchmark.c",
      "messy.c",
      "messy.h",
      "gpu_timer.c",
      "gpu_timer.h",
      "../leif.h",
      RENDERER ".c",
      RENDERER ".h",
      shaders,
      runara_lib,
      RUNARA "/include/runara/runara.h",
      RUNARA "/include/runara/vulkan.h",
      RUNARA "/include/runara/opengl.h",
      RUNARA "/include/runara/text.h",
  };
  const char *binary = BUILD "/benchmark";
  int rebuild = nob_needs_rebuild(binary, inputs, NOB_ARRAY_LEN(inputs));
  if (rebuild <= 0)
    return rebuild == 0;

  const char *cc = getenv("CC");
  Nob_Cmd     cmd = {0};
  nob_cmd_append(&cmd, cc ? cc : "cc", "-std=c11", "-O3", "-g", "-DNDEBUG",
                 "-Wall", "-Wextra", "-D_POSIX_C_SOURCE=200809L", "-I..");
  nob_cmd_append(&cmd, "-I" RUNARA "/include", "-I" BUILD);

  for (size_t i = 0; i < NOB_ARRAY_LEN(sources); i++)
    nob_cmd_append(&cmd, sources[i]);

  nob_cmd_append(&cmd, "-Wl,--wrap=rn_damage_target_create",
                 "-Wl,--wrap=vkCmdBeginRenderPass",
                 "-Wl,--wrap=vkCmdEndRenderPass", runara_lib);
  if (!_link_flags(&cmd))
    return false;

  nob_cmd_append(&cmd, "-ldl", "-lm", "-pthread", "-lstdc++", "-o", binary);
  bool ok = nob_cmd_run(&cmd);
  nob_cmd_free(cmd);
  return ok;
}

int main(void) {
  if (nob_file_exists(RUNARA "/meson.build") != 1) {
    nob_log(ERROR, "Build Faith UI first to populate %s", RUNARA);
    return 1;
  }

  return nob_mkdir_if_not_exists(BUILD) && _build_benchmark() ? 0 : 1;
}
