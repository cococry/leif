#define _POSIX_C_SOURCE 200809L
#define NOB_IMPLEMENTATION
#include "../third_party/nob.h"

#include <ctype.h>
#include <unistd.h>

#define CACHE          ".cache"
#define RUNARA_VERSION "5.10.1"
#if defined(RUNARA_AUDIT)
#define BUILD  CACHE "/audit-release"
#define RUNARA CACHE "/runara-audit"
#elif defined(RUNARA_LOCAL)
#define BUILD  CACHE "/local-release"
#define RUNARA "../runara-" RUNARA_VERSION
#else
#define BUILD       CACHE "/upstream-release"
#define RUNARA_REPO "https://github.com/cococry/runara.git"
#define RUNARA      CACHE "/runara-" RUNARA_VERSION
#endif
#define RUNARA_BUILD BUILD "/runara-" RUNARA_VERSION

static bool _link_flags(Nob_Cmd *cmd);
#ifdef RUNARA_REPO
static bool _checkout(void);
#endif
static bool _build_runara(void);
static bool _build_benchmark(void);

static bool _link_flags(Nob_Cmd *cmd) {
  const char *path = BUILD "/pkg-flags";
  Nob_Cmd     pkg = {0};
  nob_cmd_append(&pkg, "pkg-config", "--libs", "glfw3", "gl", "egl", "vulkan",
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

#ifdef RUNARA_REPO
static bool _checkout(void) {
  if (nob_file_exists(RUNARA "/meson.build") == 1)
    return true;

  /* publish the checkout after git finishes so a failed clone can be retried.
   */
  char *staging = nob_temp_sprintf("%s.XXXXXX", RUNARA);
  if (!mkdtemp(staging)) {
    perror("Could not create a temporary dependency checkout");
    return false;
  }

  Nob_Cmd cmd = {0};
  nob_cmd_append(&cmd, "git", "clone", "--depth", "1", "--branch",
                 RUNARA_VERSION, "--recurse-submodules", RUNARA_REPO, staging);
  bool ok = nob_cmd_run(&cmd);
  if (ok && rename(staging, RUNARA) == 0) {
    nob_cmd_free(cmd);
    return true;
  }

  /* another benchmark may have published the same checkout first. */
  ok = nob_file_exists(RUNARA "/meson.build") == 1;
  nob_cmd_append(&cmd, "rm", "-rf", "--", staging);
  nob_cmd_run(&cmd);
  nob_cmd_free(cmd);
  if (!ok)
    nob_log(NOB_ERROR, "Could not check out %s at %s", RUNARA_REPO,
            RUNARA_VERSION);

  return ok;
}
#endif

static bool _build_runara(void) {
  const char *ninja = RUNARA_BUILD "/build.ninja";
  int         configure = nob_needs_rebuild1(ninja, "nob.c");
  if (configure < 0)
    return false;

  Nob_Cmd cmd = {0};
  if (configure) {
    nob_cmd_append(&cmd, "meson", "setup", RUNARA_BUILD, RUNARA,
                   "--buildtype=release", "--default-library=static",
                   "-Dbackends=all", "-Dmodules=text", "--wrap-mode=nodownload",
                   "-Db_ndebug=true");
#if defined(__x86_64__)
    nob_cmd_append(&cmd, "-Dc_args=-march=x86-64 -fno-fast-math");
#else
    nob_cmd_append(&cmd, "-Dc_args=-fno-fast-math");
#endif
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

static bool _build_benchmark(void) {
  const char *runara_lib = RUNARA_BUILD "/librunara.a";
#ifdef RUNARA_REPO
  if (!_checkout())
    return false;
#endif

  if (!_build_runara())
    return false;

  const char *sources[] = {"benchmark.c", "aligned.c", "scrolling.c",
                           "messy.c",     "scenes.c",  "gpu_timer.c"};
  const char *inputs[] = {
      "nob.c",
      "../third_party/nob.h",
      "benchmark.c",
      "aligned.c",
      "scenes.h",
      "scrolling.c",
      "scrolling.h",
      "messy.c",
      "scenes.c",
      "gpu_timer.c",
      "gpu_timer.h",
      "../leif.h",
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
  nob_cmd_append(&cmd, cc ? cc : "cc", "-std=c11", "-O3", "-DNDEBUG", "-Wall",
                 "-Wextra", "-D_POSIX_C_SOURCE=200809L", "-I..");
  nob_cmd_append(&cmd, "-I" RUNARA "/include",
                 "-DRUNARA_FONT_PATH=\"" RUNARA "/examples/"
                 "IosevkaNerdFont-Regular.ttf\"");

  for (size_t i = 0; i < NOB_ARRAY_LEN(sources); i++)
    nob_cmd_append(&cmd, sources[i]);

  nob_cmd_append(&cmd, "-Wl,--wrap=rn_damage_target_create",
                 "-Wl,--wrap=vkCmdBeginRenderPass",
                 "-Wl,--wrap=vkCmdPipelineBarrier",
                 "-Wl,--wrap=vkEndCommandBuffer", runara_lib);
  if (!_link_flags(&cmd))
    return false;

  nob_cmd_append(&cmd, "-ldl", "-lm", "-pthread", "-lstdc++", "-o", binary);
  bool ok = nob_cmd_run(&cmd);
  nob_cmd_free(cmd);
  return ok;
}

int main(void) {
  if (!nob_mkdir_if_not_exists(CACHE) || !nob_mkdir_if_not_exists(BUILD))
    return 1;

  return _build_benchmark() ? 0 : 1;
}
