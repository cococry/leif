#pragma once

#include <stdint.h>

enum scrolling_kind_t { SCROLL_VIEW, SCROLL_ROW, SCROLL_TEXT, SCROLL_BUTTON };

struct scrolling_node_t {
  const char *label;
  uint32_t    kind, width, height, color, end;
  uint32_t    scroll_id, offset, content_height;
};

const struct scrolling_node_t *scrolling_layout(unsigned frame);
