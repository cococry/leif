#include "scenes.h"
#include <stdlib.h>
#include <string.h>

const char *const scene_names[SCENE_COUNT] = {
    [MESSY] = "messy",       [ALIGNED] = "aligned", [SCROLLING] = "scrolling",
    [WRAPPING] = "wrapping", [ZOOM] = "zoom",       [TYPING] = "typing",
    [CLIPPING] = "clipping", [SPARSE] = "sparse",   [COLORS] = "colors",
};

static struct scene_node _nodes[512];
static unsigned          _stack[16], _depth, _count;

static unsigned _wave(unsigned frame, unsigned amplitude);
static void     _add(struct scene_node node);
static void     _wrapping(unsigned frame);
static void     _zoom(unsigned frame);
static void     _typing(unsigned frame);
static void     _clipping(unsigned frame);
static void     _grid(unsigned frame, unsigned changes);

static unsigned _wave(unsigned frame, unsigned amplitude) {
  unsigned t = frame % (2 * amplitude);
  return t < amplitude ? t : 2 * amplitude - t;
}

static void _add(struct scene_node node) {
  if (_count == sizeof(_nodes) / sizeof(*_nodes))
    abort();

  node.end = _count + 1;
  _nodes[_count++] = node;
}

static void _wrapping(unsigned frame) {
  static const char paragraph[] =
      "Cat Egg Date Apple Cheese vortex runara leif still faith "
      "vortex runara leif still faith Cat Egg Date Apple Cheese "
      "Date Apple Cheese vortex runara leif still faith Cat Egg "
      "still faith Cat Egg Date Apple Cheese vortex runara leif "
      "Cheese vortex runara leif still faith Cat Egg Date Apple "
      "leif still faith Cat Egg Date Apple Cheese vortex runara "
      "Apple Cheese vortex runara leif still faith";
  unsigned left = 400 + 4 * _wave(frame, 112);
  scene_push((struct scene_node){.padding_top = 16, .padding_left = 16});
  for (unsigned i = 0; i < 2; i++) {
    unsigned width = i ? 1248 - left : left;
    scene_push((struct scene_node){.width = width,
                                   .height = 688,
                                   .column = 1,
                                   .clip = 1,
                                   .padding_left = 12,
                                   .padding_right = 12,
                                   .color = i ? 0x202c40ff : 0x253246ff});
    for (unsigned j = 0; j < 3; j++)
      scene_text(
          paragraph,
          (struct scene_node){.width = width - 24,
                              .wrap = 1,
                              .margin_top = 12,
                              .text_color = j == 1 ? 0x8ddbd4ff : 0xf0f5ffff});

    scene_pop();
  }

  scene_pop();
}

static void _zoom(unsigned frame) {
  unsigned size = ZOOM_MIN + _wave(frame, ZOOM_MAX - ZOOM_MIN);
  scene_push((struct scene_node){.column = 1, .center = 1});
  for (unsigned i = 0; i < 10; i++)
    scene_text(
        i % 2 ? "Cat Egg Date Apple Cheese vortex faith"
              : "vortex runara leif still faith Cat Egg Apple",
        (struct scene_node){.width = 1240,
                            .height = 68,
                            .center = 1,
                            .font_size = size,
                            .text_color = i % 2 ? 0x8ddbd4ff : 0xf0f5ffff});

  scene_pop();
}

static void _typing(unsigned frame) {
  static const char line[] =
      "Date Apple Cheese vortex runara leif still faith Cat";
  static char prefixes[sizeof(line)][sizeof(line)];
  if (!prefixes[1][0]) {
    for (unsigned i = 1; i < sizeof(line); i++)
      memcpy(prefixes[i], line, i);
  }

  unsigned length = 1 + _wave(frame, sizeof(line) - 2);
  unsigned active = frame / (2 * (sizeof(line) - 2)) % 24;
  scene_push(
      (struct scene_node){.column = 1, .padding_left = 24, .padding_top = 24});
  for (unsigned i = 0; i < 24; i++)
    scene_text(i == active ? prefixes[length] : line,
               (struct scene_node){.height = 28,
                                   .width = 1200,
                                   .text_color =
                                       i == active ? 0x8ddbd4ff : 0xb5c4d6ff});

  scene_pop();
}

static void _clipping(unsigned frame) {
  scene_push((struct scene_node){.column = 1, .center = 1});
  for (unsigned row = 0; row < 5; row++) {
    scene_push((struct scene_node){.width = 1200, .height = 132, .center = 1});
    for (unsigned col = 0; col < 4; col++) {
      unsigned phase = frame + 19 * row + 37 * col;
      scene_push((struct scene_node){.width = 280,
                                     .height = 116,
                                     .clip = 1,
                                     .margin_right = 10,
                                     .color = 0x253246ff});
      scene_push((struct scene_node){.width = 240,
                                     .height = 92,
                                     .clip = 1,
                                     .margin_left = _wave(phase * 2, 140),
                                     .margin_top = 12,
                                     .color = 0x358bf6a0});
      scene_text("Apple Cheese vortex runara leif Cat",
                 (struct scene_node){.width = 320,
                                     .height = 52,
                                     .radius = 10,
                                     .margin_top = _wave(phase, 72),
                                     .margin_left = 12,
                                     .color = 0x121a29b0,
                                     .text_color = 0xffffffff});
      scene_pop();
      scene_pop();
    }

    scene_pop();
  }

  scene_pop();
}

static void _grid(unsigned frame, unsigned changes) {
  scene_push((struct scene_node){.column = 1, .center = 1});
  for (unsigned row = 0; row < 12; row++) {
    scene_push((struct scene_node){.width = 1224, .height = 56, .center = 1});
    for (unsigned col = 0; col < 18; col++) {
      unsigned id = row * 18 + col;
      unsigned pulse = (id * 17 + frame) % 216;
      uint32_t color = (id * 71) % 216 < changes
                           ? 0x235292ff + _wave(pulse, 108) * 0x01010000u
                           : 0x253246ff;
      scene_text(col % 2 ? "Date" : "leif",
                 (struct scene_node){.width = 62,
                                     .height = 50,
                                     .margin_right = 6,
                                     .button_id = id + 1,
                                     .center = 1,
                                     .radius = 8,
                                     .color = color,
                                     .text_color = 0xffffffff});
    }

    scene_pop();
  }

  scene_pop();
}

int scene_index(const char *name) {
  for (int i = 0; i < SCENE_COUNT; i++) {
    if (!strcmp(scene_names[i], name))
      return i;
  }

  return -1;
}

const struct scene_node *scene_layout(unsigned kind, unsigned frame) {
  _count = _depth = 0;
  switch (kind) {
  case MESSY:
    messy_scene(frame);
    break;
  case ALIGNED:
    aligned_scene(frame);
    break;
  case WRAPPING:
    _wrapping(frame);
    break;
  case ZOOM:
    _zoom(frame);
    break;
  case TYPING:
    _typing(frame);
    break;
  case CLIPPING:
    _clipping(frame);
    break;
  case SPARSE:
    _grid(frame, 1);
    break;
  case COLORS:
    _grid(frame, 48);
    break;
  default:
    abort();
  }

  if (_depth || !_count || _nodes[0].end != _count)
    abort();

  return _nodes;
}

void scene_push(struct scene_node node) {
  if (_depth == sizeof(_stack) / sizeof(*_stack))
    abort();

  _stack[_depth++] = _count;
  _add(node);
}

void scene_pop(void) {
  if (!_depth)
    abort();

  _depth--;
  _nodes[_stack[_depth]].end = _count;
}

void scene_text(const char *label, struct scene_node style) {
  style.label = label;
  _add(style);
}
