#ifndef LEIF_CONFIG_INCLUDED
#define LEIF_CONFIG_INCLUDED
#ifndef LEIF_RUNARA
#define LEIF_RUNARA 1
#endif
#endif

#ifndef LEIF_CONFIG_ONLY
#ifndef LEIF_H
#define LEIF_H

#include <assert.h>
#include <stdbool.h>
#include <stdint.h>

struct lf_state_t;
#if defined(LEIF_RUNARA) && LEIF_RUNARA
#define LEIF_RUNARA_ENABLED 1
struct rn_init_options_t;
struct rn_state_t;
#else
#define LEIF_RUNARA_ENABLED 0
#endif

struct lf_render_implementation_t {
  void (*begin_render)(void *ext_state);
  void (*render_text)(void *ext_state, float x, float y, const char *text,
                      void *font);
  void (*end_render)(void *ext_state);
  void *(*font_load)(void *ext_state, const char *path, uint32_t size_px,
                     uint32_t face_index);
  void (*resize_canvas)(void *ext_state, uint32_t width, uint32_t height);
};

struct lf_init_options_t {
  bool logfile;
  bool log_verbose;
  bool log_quiet;

  /* the callback table and its context are used in custom renderer mode. */
  struct lf_render_implementation_t render_impl;
  void                             *render_state;

#if LEIF_RUNARA_ENABLED
  /* leif owns the runara renderer and text state created from these options. */
  const struct rn_init_options_t *runara_options;
#endif
};

/* initialize the leif library */ 
struct lf_state_t *lf_state_init(struct lf_init_options_t *opts);
/* tear down the leif library */ 
void lf_state_fini(struct lf_state_t *state);

#if LEIF_RUNARA_ENABLED
/* get the leif owned runara state */
struct rn_state_t *lf_runara_state(struct lf_state_t *state);
#endif

/* the canvas dimensions are in pixels. */
void lf_resize_canvas(struct lf_state_t *state, uint32_t width,
                      uint32_t height);
/* loads a font face at the given pixel size. index zero is the default face.
 * runara font handles belong to the state and stay valid until teardown.
 */
void *lf_font_load(struct lf_state_t *state, const char *path, uint32_t size_px,
                  uint32_t face_index);
/* selects a font loaded by this state for subsequent text. */
void lf_use_font(struct lf_state_t *state, void *font);
/* begins the leif pass */
void lf_begin(struct lf_state_t *state);
/* renders a given text string */
void lf_text(struct lf_state_t *state, const char *text);
/* ends the leif pass */
void lf_end(struct lf_state_t *state);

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
#include <stdarg.h>
#include <stdio.h>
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
  lf_log_write(log, level, subsystem, __func__, __FILE__, __LINE__, __VA_ARGS__)
#define LF_TRACE(log, subsystem, ...)                                          \
  LF_LOG(log, LF_LL_TRACE, subsystem, __VA_ARGS__)
#define LF_INFO(log, subsystem, ...)                                           \
  LF_LOG(log, LF_LL_INFO, subsystem, __VA_ARGS__)
#define LF_WARN(log, subsystem, ...)                                           \
  LF_LOG(log, LF_LL_WARN, subsystem, __VA_ARGS__)
#define LF_ERROR(log, subsystem, ...)                                          \
  LF_LOG(log, LF_LL_ERROR, subsystem, __VA_ARGS__)
#define LF_FATAL(log, subsystem, ...)                                          \
  LF_LOG(log, LF_LL_FATAL, subsystem, __VA_ARGS__)
#endif

enum lf_log_level_t {
  LF_LL_TRACE,
  LF_LL_INFO,
  LF_LL_WARN,
  LF_LL_ERROR,
  LF_LL_FATAL,
};

struct lf_log_t {
  FILE *file;
  bool  verbose;
  bool  quiet;
};

#if LEIF_RUNARA_ENABLED
enum { LF_RUNARA_FONTS_PER_PAGE = 32 };

struct lf_runara_font_page_t {
  uint32_t              loaded;
  rn_text_font_handle_t handles[LF_RUNARA_FONTS_PER_PAGE];
};
#endif

struct lf_state_t {
  struct lf_log_t                   log;
  struct lf_render_implementation_t render_impl;
  void                             *render_state;
  void                             *current_font;

#if LEIF_RUNARA_ENABLED
  struct rn_state_t             *runara;
  struct rn_text_t              *runara_text;
  struct lf_runara_font_page_t **runara_font_pages;
  size_t                         runara_font_page_count;
  bool                           runara_frame_active;
#endif
};

static bool lf_log_localtime(struct tm *local) {
  time_t now = time(NULL);
#ifdef _WIN32
  return localtime_s(local, &now) == 0;
#else
  return localtime_r(&now, local) != NULL;
#endif
}

static void lf_log_message(FILE *stream, enum lf_log_level_t level,
                           const char *subsystem, const char *function,
                           const char *file, int line, const char *format,
                           va_list args) {
  static const char *const names[] = {"TRACE", "INFO", "WARNING", "ERROR",
                                      "FATAL"};
  static const char *const colors[] = {"\033[1;32m", "\033[1;36m", "\033[1;33m",
                                       "\033[1;31m", "\033[1;31m"};

  struct tm local;
  char      timebuf[9] = "00:00:00";
  if (lf_log_localtime(&local))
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
static void lf_log_write(const struct lf_log_t *log, enum lf_log_level_t level,
                         const char *subsystem, const char *function,
                         const char *file, int line, const char *format, ...) {
  if ((!log->verbose && level < LF_LL_WARN) || (log->quiet && !log->file))
    return;

  int     saved_errno = errno;
  va_list args;
  va_start(args, format);

  if (log->file) {
    va_list copy;
    va_copy(copy, args);
    lf_log_message(log->file, level, subsystem, function, file, line, format,
                   copy);
    va_end(copy);
  }

  if (!log->quiet) {
    FILE *console = level >= LF_LL_ERROR ? stderr : stdout;
    lf_log_message(console, level, subsystem, function, file, line, format,
                   args);
  }

  va_end(args);
  errno = saved_errno;
}

static bool lf_log_mkdir(const lf_log_path_char_t *path) {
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

static bool lf_log_mkdirs(lf_log_path_char_t *path, lf_log_path_char_t *end) {
  if (lf_log_mkdir(path))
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
  bool ok = lf_log_mkdirs(path, parent);
  *parent = separator;
  return ok && lf_log_mkdir(path);
}

static bool lf_log_open_file(struct lf_log_t *log) {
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
  if (!lf_log_localtime(&local) ||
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
  bool created = lf_log_mkdirs(path, path + dir_len);
  path[dir_len] = separator;
  if (!created) {
    LF_ERROR(log, "LOG", "cannot create the log directory: %s",
             strerror(errno));
    return false;
  }

#ifdef _WIN32
  log->file = _wfopen(path, L"a");
#else
  log->file = fopen(path, "a");
#endif
  if (!log->file) {
    LF_ERROR(log, "LOG", "cannot open the log file: %s", strerror(errno));
    return false;
  }

  return true;
}

static void lf_log_close(struct lf_log_t *log) {
  if (!log->file)
    return;

  FILE *file = log->file;
  log->file = NULL;
  if (fclose(file) != 0)
    LF_ERROR(log, "LOG", "cannot close the log file: %s", strerror(errno));
}

#if LEIF_RUNARA_ENABLED
static void lf_runara_begin(void *ext_state) {
  struct lf_state_t *state = ext_state;
  rn_result_t        result = rn_begin(state->runara);
  if (result != RN_OK) {
    LF_ERROR(&state->log, "RUNARA", "cannot begin rendering: %s",
             rn_result_to_str(result));
    return;
  }

  state->runara_frame_active = true;
}

static void lf_runara_render_text(void *ext_state, float x, float y,
                                  const char *text, void *font) {
  struct lf_state_t *state = ext_state;
  if (!state->runara_frame_active)
    return;

  rn_result_t result = rn_text_render(state->runara_text, state->runara, x, y,
                                      text, *(rn_text_font_handle_t *)font);
  if (result != RN_OK)
    LF_ERROR(&state->log, "RUNARA", "cannot render text: %s",
             rn_result_to_str(result));
}

static void lf_runara_end(void *ext_state) {
  struct lf_state_t *state = ext_state;
  if (!state->runara_frame_active)
    return;

  state->runara_frame_active = false;
  rn_result_t result = rn_end(state->runara);
  if (result != RN_OK)
    LF_ERROR(&state->log, "RUNARA", "cannot end rendering: %s",
             rn_result_to_str(result));
}

static bool lf_runara_grow_font_pages(struct lf_state_t *state, size_t needed) {
  size_t count = state->runara_font_page_count * 2;
  if (count < needed)
    count = needed;

  struct lf_runara_font_page_t **pages =
      realloc(state->runara_font_pages, count * sizeof(*pages));
  if (!pages)
    return false;

  for (size_t i = state->runara_font_page_count; i < count; i++) {
    pages[i] = NULL;
  }

  state->runara_font_pages = pages;
  state->runara_font_page_count = count;
  return true;
}

static void *lf_runara_font_load(void *ext_state, const char *path,
                                 uint32_t size_px, uint32_t face_index) {
  struct lf_state_t    *state = ext_state;
  rn_text_font_handle_t font;
  if (rn_text_load_primary_font(state->runara_text, path, size_px, face_index,
                                &font) != RN_OK)
    return NULL;

  /* the page index follows runara's handle. allocated pages stay in place. */
  size_t page_index = font / LF_RUNARA_FONTS_PER_PAGE;
  size_t slot = font % LF_RUNARA_FONTS_PER_PAGE;
  uint32_t bit = UINT32_C(1) << slot;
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
        !lf_runara_grow_font_pages(state, page_index + 1))
      return NULL;

    page = calloc(1, sizeof(*page));
    if (!page)
      return NULL;

    state->runara_font_pages[page_index] = page;
  }

  page->handles[slot] = font;
  page->loaded |= bit;
  return &page->handles[slot];
}

static void lf_runara_resize_canvas(void *ext_state, uint32_t width,
                                     uint32_t height) {
  struct lf_state_t  *state = ext_state;
  struct rn_box_u32_t canvas = {.width = width, .height = height};
  rn_canvas_set_bounds(state->runara, &canvas);
}

static bool lf_runara_init(struct lf_state_t *state,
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
      .begin_render = lf_runara_begin,
      .render_text = lf_runara_render_text,
      .end_render = lf_runara_end,
      .font_load = lf_runara_font_load,
      .resize_canvas = lf_runara_resize_canvas,
  };
  state->render_state = state;
  return true;
}
#endif

struct lf_state_t *lf_state_init(struct lf_init_options_t *opts) {
  struct lf_log_t log = {0};
  if (opts) {
    log.verbose = opts->log_verbose;
    log.quiet = opts->log_quiet;
    if (opts->logfile && !lf_log_open_file(&log))
      return NULL;
  }

  struct lf_state_t *state = calloc(1, sizeof(*state));
  if (!state) {
    int saved_errno = errno;
    LF_ERROR(&log, "STATE", "cannot allocate Leif state");
    lf_log_close(&log);
    errno = saved_errno;
    return NULL;
  }

  state->log = log;
  LF_INFO(&state->log, "STATE", "allocated Leif state");

#if LEIF_RUNARA_ENABLED
  if (!lf_runara_init(state, opts ? opts->runara_options : NULL)) {
    lf_state_fini(state);
    return NULL;
  }
#else
  if (!opts || !opts->render_impl.begin_render ||
      !opts->render_impl.end_render || !opts->render_impl.render_text ||
      !opts->render_impl.font_load) {
    LF_ERROR(&state->log, "STATE",
             "custom renderer requires begin, end, text, and font callbacks");
    lf_state_fini(state);
    return NULL;
  }

  state->render_impl = opts->render_impl;
  state->render_state = opts->render_state;
#endif

  return state;
}

void lf_state_fini(struct lf_state_t *state) {
  if (!state)
    return;

#if LEIF_RUNARA_ENABLED
  for (size_t i = 0; i < state->runara_font_page_count; i++) {
    free(state->runara_font_pages[i]);
  }

  free(state->runara_font_pages);
  rn_text_fini(state->runara_text);
  if (state->runara)
    rn_state_fini(state->runara);
#endif

  LF_INFO(&state->log, "STATE", "freeing Leif state");
  lf_log_close(&state->log);
  free(state);
}

#if LEIF_RUNARA_ENABLED
struct rn_state_t *lf_runara_state(struct lf_state_t *state) {
  assert(state);
  return state->runara;
}
#endif

void lf_resize_canvas(struct lf_state_t *state, uint32_t width,
                      uint32_t height) {
  assert(state);

  if (state->render_impl.resize_canvas)
    state->render_impl.resize_canvas(state->render_state, width, height);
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

void lf_begin(struct lf_state_t *state) {
  assert(state);

  state->render_impl.begin_render(state->render_state);
}

void lf_text(struct lf_state_t *state, const char *text) {
  assert(state);

  if (!state->current_font) {
    LF_ERROR(&state->log, "UI",
             "trying to render text without a currently selected font");
    return;
  }

  state->render_impl.render_text(state->render_state, 0, 0, text,
                                state->current_font);
}

void lf_end(struct lf_state_t *state) {
  assert(state);

  state->render_impl.end_render(state->render_state);
}

#ifdef LEIF_UNDEF_INTERNAL
#undef LEIF_UNDEF_INTERNAL
#undef LEIF_INTERNAL
#undef LF_LOG
#undef LF_TRACE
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

#endif
#endif

