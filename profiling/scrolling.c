#include "scrolling.h"

#include <stdlib.h>

#define ROWS 12

static struct scrolling_node_t _nodes[ROWS * 96 + 1];
static unsigned                _count, _scrolls;

static unsigned                 _wave(unsigned frame, unsigned amplitude);
static struct scrolling_node_t *_add(enum scrolling_kind_t kind, unsigned width,
                                     unsigned height, uint32_t color,
                                     const char *label);
static void                     _finish(struct scrolling_node_t *node);
static void                     _paragraph(unsigned width, unsigned start);
static void                     _actions(unsigned width, unsigned phase);
static void                     _card(unsigned frame, unsigned index);

static unsigned _wave(unsigned frame, unsigned amplitude) {
  unsigned t = frame % (2 * amplitude);
  return t < amplitude ? t : 2 * amplitude - t;
}

static struct scrolling_node_t *_add(enum scrolling_kind_t kind, unsigned width,
                                     unsigned height, uint32_t color,
                                     const char *label) {
  if (_count == sizeof(_nodes) / sizeof(*_nodes))
    abort();

  struct scrolling_node_t *node = &_nodes[_count++];
  *node = (struct scrolling_node_t){.kind = kind,
                                    .width = width,
                                    .height = height,
                                    .color = color,
                                    .label = label,
                                    .end = _count};
  if (kind == SCROLL_VIEW)
    node->scroll_id = ++_scrolls;

  return node;
}

static void _finish(struct scrolling_node_t *node) {
  if (node->kind == SCROLL_VIEW) {
    for (unsigned i = node->end; i < _count; i = _nodes[i].end)
      node->content_height += _nodes[i].height;
  }

  node->end = _count;
}

static void _paragraph(unsigned width, unsigned start) {
  static const char *const lines[] = {
      "Lorem ipsum dolor sit amet, consectetur adipiscing elit.",
      "Sed do eiusmod tempor incididunt ut labore et dolore magna",
      "aliqua. Ut enim ad minim veniam, quis nostrud exercitation",
      "ullamco laboris nisi ut aliquip ex ea commodo consequat.",
      "Duis aute irure dolor in reprehenderit in voluptate velit",
      "esse cillum dolore eu fugiat nulla pariatur. Excepteur sint",
      "occaecat cupidatat non proident, sunt in culpa qui officia",
      "deserunt mollit anim id est laborum.",
  };

  for (unsigned i = 0; i < 4; i++)
    _add(SCROLL_TEXT, width, 22, 0xc6d1deff, lines[(start + i) % 8]);
}

static void _actions(unsigned width, unsigned phase) {
  static const char *const labels[] = {"Cheese", "leif", "Apple", "runara"};
  struct scrolling_node_t *row = _add(SCROLL_ROW, width, 54, 0, NULL);
  for (unsigned i = 0; i < 4; i++) {
    unsigned pulse = _wave(phase + 24 * i, 48);
    _add(SCROLL_BUTTON, 92 + pulse / 2, 30 + pulse / 6,
         0x28549aff + pulse * 0x01020100u, labels[i]);
  }

  _finish(row);
}

static void _card(unsigned frame, unsigned index) {
  static const char *const titles[] = {"vortex runara", "still faith Apple",
                                       "Cheese Cat", "leif Egg Date"};
  unsigned                 phase = frame + index * 37;
  unsigned                 width = 568 + _wave(phase, 40);
  struct scrolling_node_t *card =
      _add(SCROLL_VIEW, width, 252 + _wave(phase, 48),
           index % 2 ? 0x202c40ff : 0x253246ff, NULL);
  card->offset = _wave(frame * (1 + index % 3), 130 + index);
  _add(SCROLL_TEXT, width, 38, 0x8ddbd4ff, titles[index % 4]);
  _paragraph(width, 0);
  _actions(width, phase);

  struct scrolling_node_t *row = _add(SCROLL_ROW, width, 156, 0, NULL);
  unsigned                 inner_width = width - 48;
  struct scrolling_node_t *inner = _add(
      SCROLL_VIEW, inner_width, 108 + _wave(phase * 2, 36), 0x131d2cff, NULL);
  inner->offset = _wave(frame * (2 + index % 4), 80);
  _paragraph(inner_width, 4);
  _actions(inner_width, phase + 12);
  _paragraph(inner_width, 0);
  _finish(inner);
  _finish(row);

  _paragraph(width, 4);
  _actions(width, phase + 36);
  _finish(card);
}

const struct scrolling_node_t *scrolling_layout(unsigned frame) {
  _count = _scrolls = 0;
  struct scrolling_node_t *root =
      _add(SCROLL_VIEW, 1280, 720, 0x181818ff, NULL);
  for (unsigned i = 0; i < ROWS; i++) {
    struct scrolling_node_t *row = _add(SCROLL_ROW, 1280, 316, 0, NULL);
    _card(frame, i * 2);
    _card(frame, i * 2 + 1);
    _finish(row);
  }

  _finish(root);
  root->offset = frame * 4 % (root->content_height - root->height + 1);
  return root;
}
