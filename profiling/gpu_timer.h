#pragma once

#include <runara/vulkan.h>

struct gpu_result_t {
  double   total_ns;
  unsigned samples;
  bool     available;
};

void *gpu_gl_load_proc(const char *name);
void  gpu_gl_end_query(void);
void  gpu_timer_init(struct rn_state_t *runara, bool vulkan, unsigned frames);
void  gpu_timer_begin(unsigned frame);
void  gpu_timer_end(void);
struct gpu_result_t gpu_timer_collect(unsigned rendered);
