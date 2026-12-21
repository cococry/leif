#define _POSIX_C_SOURCE 200809L
#define NOB_IMPLEMENTATION
#include "../third_party/nob.h"

#include <ctype.h>
#include <unistd.h>

#define CACHE          ".cache"
#define BUILD          "../build"
#define RUNARA_VERSION "5.4.0"
#define RUNARA         CACHE "/runara-" RUNARA_VERSION
#define RUNARA_BUILD   CACHE "/runara-build-" RUNARA_VERSION
#define RUNARA_INSTALL CACHE "/runara-install-" RUNARA_VERSION
#define RUNARA_LIB     RUNARA_INSTALL "/lib/librunara.a"

static bool _install_runara(void);
static bool _pkg_flags(Nob_Cmd *cmd);
static bool _build_example(const char *source, const Nob_Cmd *flags,
                           const char *font);

static bool _install_runara(void) {
  Nob_Cmd cmd = {0};
  if (nob_file_exists(RUNARA "/meson.build") != 1) {
    char *staging = nob_temp_sprintf("%s.XXXXXX", RUNARA);
    if (!mkdtemp(staging)) {
      perror("Could not create a temporary runara checkout");
      return false;
    }

    nob_cmd_append(&cmd, "git", "clone", "--depth", "1", "--branch",
                   RUNARA_VERSION, "--recurse-submodules",
                   "https://github.com/cococry/runara.git", staging);
    if (!nob_cmd_run(&cmd) || rename(staging, RUNARA) != 0) {
      nob_log(NOB_ERROR, "Could not clone runara; checkout left in %s",
              staging);
      nob_cmd_free(cmd);
      return false;
    }
  }

  const char *directory = nob_get_current_dir_temp();
  if (!directory)
    return false;

  int configure = nob_needs_rebuild1(RUNARA_BUILD "/build.ninja", "nob.c");
  if (configure < 0)
    return false;

  if (configure) {
    nob_cmd_append(
        &cmd, "meson", "setup", RUNARA_BUILD, RUNARA, "--buildtype=release",
        "--default-library=static", "-Dbackends=opengl", "-Dmodules=text",
        "--wrap-mode=nodownload", "--libdir=lib",
        nob_temp_sprintf("--prefix=%s/%s", directory, RUNARA_INSTALL));
    if (nob_file_exists(RUNARA_BUILD "/build.ninja") == 1)
      nob_cmd_append(&cmd, "--reconfigure");

    if (!nob_cmd_run(&cmd)) {
      nob_cmd_free(cmd);
      return false;
    }
  }

  nob_cmd_append(&cmd, "meson", "compile", "-C", RUNARA_BUILD);
  if (!nob_cmd_run(&cmd)) {
    nob_cmd_free(cmd);
    return false;
  }

  nob_cmd_append(&cmd, "meson", "install", "-C", RUNARA_BUILD, "--no-rebuild",
                 "--only-changed");
  bool ok = nob_cmd_run(&cmd);
  nob_cmd_free(cmd);
  return ok;
}

static bool _pkg_flags(Nob_Cmd *cmd) {
  const char *path = CACHE "/pkg-flags";
  Nob_Cmd     pkg = {0};
  nob_cmd_append(&pkg, "pkg-config", "--cflags", "--libs", "glfw3", "gl",
                 "harfbuzz", "freetype2", "icu-uc", "icu-i18n");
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

static bool _build_example(const char *source, const Nob_Cmd *flags,
                           const char *font) {
  size_t      length = strlen(source) - 2;
  const char *binary = nob_temp_sprintf("%s/%.*s", BUILD, (int)length, source);
  const char *inputs[] = {
      source,
      "nob.c",
      "../third_party/nob.h",
      "../leif.h",
      RUNARA_LIB,
      RUNARA_INSTALL "/include/runara/runara.h",
      RUNARA_INSTALL "/include/runara/opengl.h",
      RUNARA_INSTALL "/include/runara/text.h",
      font,
  };
  int rebuild = nob_needs_rebuild(binary, inputs, NOB_ARRAY_LEN(inputs));
  if (rebuild < 0)
    return false;

  if (!rebuild) {
    nob_log(NOB_INFO, "Up to date: %s", binary);
    return true;
  }

  const char *cc = getenv("CC");
  Nob_Cmd     cmd = {0};
  nob_cmd_append(&cmd, cc ? cc : "cc", "-std=c11", "-O2", "-Wall", "-Wextra",
                 "-I" RUNARA_INSTALL "/include",
                 nob_temp_sprintf("-DRUNARA_FONT_PATH=\"%s\"", font), source,
                 RUNARA_LIB);
  nob_da_append_many(&cmd, flags->items, flags->count);
  nob_cmd_append(&cmd, "-ldl", "-lm", "-pthread", "-o", binary);
  bool ok = nob_cmd_run(&cmd);
  nob_cmd_free(cmd);
  if (ok)
    nob_log(NOB_INFO, "Built: %s", binary);

  return ok;
}

int main(int argc, char **argv) {
  NOB_GO_REBUILD_URSELF_PLUS(argc, argv, "../third_party/nob.h");
  if (!nob_mkdir_if_not_exists(CACHE) || !nob_mkdir_if_not_exists(BUILD) ||
      !_install_runara())
    return 1;

  Nob_Cmd flags = {0};
  if (!_pkg_flags(&flags))
    return 1;

  const char *directory = nob_get_current_dir_temp();
  if (!directory)
    return 1;

  const char *font = nob_temp_sprintf(
      "%s/%s/examples/IosevkaNerdFont-Regular.ttf", directory, RUNARA);
  Nob_File_Paths files = {0};
  bool           ok = nob_read_entire_dir(".", &files);
  for (size_t i = 0; ok && i < files.count; i++) {
    const char *source = files.items[i];
    if (strcmp(source, "nob.c") != 0 &&
        nob_sv_end_with(nob_sv_from_cstr(source), ".c") &&
        nob_get_file_type(source) == NOB_FILE_REGULAR)
      ok = _build_example(source, &flags, font);
  }

  nob_da_free(files);
  nob_cmd_free(flags);
  return ok ? 0 : 1;
}
