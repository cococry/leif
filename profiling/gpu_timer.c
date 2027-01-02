#define _GNU_SOURCE
#define GLFW_INCLUDE_NONE
#include <GL/gl.h>
#include <GL/glext.h>
#include <GLFW/glfw3.h>
#include <runara/opengl.h>

#include "gpu_timer.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct gpu_timer_t {
  bool                         enabled, vulkan, gl_active, valid;
  unsigned                     frames, frame;
  bool                        *recorded;
  GLuint                      *gl_queries;
  PFNGLBEGINQUERYPROC          gl_begin_query;
  PFNGLENDQUERYPROC            gl_end_query;
  PFNGLGETQUERYOBJECTUI64VPROC gl_get_query;
  PFNGLDELETEQUERIESPROC       gl_delete_queries;
  VkDevice                     device;
  VkQueryPool                  pool;
  VkCommandBuffer              command;
  double                       period;
  uint64_t                     mask;
};

static struct gpu_timer_t _timer;
static void(APIENTRY *_gl_clear_impl)(GLbitfield);
static rn_result_t (*_gl_present_impl)(void *, uint32_t, uint32_t,
                                       const struct rn_damage_t *);

static void APIENTRY _gl_clear(GLbitfield mask);
static rn_result_t   _gl_present(void *user, uint32_t width, uint32_t height,
                                 const struct rn_damage_t *damage);
static bool          _hardware(const char *name, bool cpu);
static bool          _gl_init(void);
static bool          _vk_init(struct rn_state_t *runara);
static bool          _vk_read(unsigned frame, double *elapsed);
static void          _vk_begin(VkCommandBuffer command);

static void APIENTRY _gl_clear(GLbitfield mask) {
  if (_timer.enabled && !_timer.recorded[_timer.frame] && !_timer.gl_active) {
    _timer.gl_begin_query(GL_TIME_ELAPSED, _timer.gl_queries[_timer.frame]);
    _timer.gl_active = true;
  }

  _gl_clear_impl(mask);
}

static rn_result_t _gl_present(void *user, uint32_t width, uint32_t height,
                               const struct rn_damage_t *damage) {
  gpu_gl_end_query();
  return _gl_present_impl(user, width, height, damage);
}

static bool _hardware(const char *name, bool cpu) {
  if (!name || !*name)
    return false;

  if (cpu || strcasestr(name, "llvmpipe") || strcasestr(name, "softpipe") ||
      strcasestr(name, "swrast") || strcasestr(name, "swiftshader") ||
      strcasestr(name, "software rasterizer")) {
    fprintf(stderr, "Leif selected software rendering on %s\n", name);
    return false;
  }

  return setenv("LEIF_BENCH_GPU", name, 1) == 0;
}

static bool _gl_init(void) {
  if (!_hardware((const char *)glGetString(GL_RENDERER), false))
    return false;

  PFNGLGETQUERYIVPROC query_bits =
      (PFNGLGETQUERYIVPROC)glfwGetProcAddress("glGetQueryiv");
  PFNGLGENQUERIESPROC gen_queries =
      (PFNGLGENQUERIESPROC)glfwGetProcAddress("glGenQueries");
  _timer.gl_begin_query =
      (PFNGLBEGINQUERYPROC)glfwGetProcAddress("glBeginQuery");
  _timer.gl_end_query = (PFNGLENDQUERYPROC)glfwGetProcAddress("glEndQuery");
  _timer.gl_get_query =
      (PFNGLGETQUERYOBJECTUI64VPROC)glfwGetProcAddress("glGetQueryObjectui64v");
  _timer.gl_delete_queries =
      (PFNGLDELETEQUERIESPROC)glfwGetProcAddress("glDeleteQueries");
  if (!query_bits || !gen_queries || !_timer.gl_begin_query ||
      !_timer.gl_end_query || !_timer.gl_get_query || !_timer.gl_delete_queries)
    return false;

  GLint bits = 0;
  query_bits(GL_TIME_ELAPSED, GL_QUERY_COUNTER_BITS, &bits);
  if (glGetError() != GL_NO_ERROR || !bits)
    return false;

  _timer.gl_queries = calloc(_timer.frames, sizeof(*_timer.gl_queries));
  if (!_timer.gl_queries)
    return false;

  gen_queries((GLsizei)_timer.frames, _timer.gl_queries);
  return glGetError() == GL_NO_ERROR;
}

static bool _vk_init(struct rn_state_t *runara) {
  struct rn_vk_native_handles_t handles;
  if (rn_vk_get_native_handles(runara, &handles) != RN_OK)
    return false;

  uint32_t count = 0;
  vkGetPhysicalDeviceQueueFamilyProperties(handles.physical_device, &count,
                                           NULL);
  VkQueueFamilyProperties *families = calloc(count, sizeof(*families));
  if (!families)
    return false;

  vkGetPhysicalDeviceQueueFamilyProperties(handles.physical_device, &count,
                                           families);
  uint32_t bits =
      handles.graphics_queue_family < count
          ? families[handles.graphics_queue_family].timestampValidBits
          : 0;
  free(families);
  if (!bits)
    return false;

  VkPhysicalDeviceProperties props;
  vkGetPhysicalDeviceProperties(handles.physical_device, &props);
  if (!_hardware(props.deviceName,
                 props.deviceType == VK_PHYSICAL_DEVICE_TYPE_CPU))
    return false;

  _timer.device = handles.device;
  _timer.period = props.limits.timestampPeriod;
  _timer.mask = bits < 64 ? (UINT64_C(1) << bits) - 1 : UINT64_MAX;
  const VkQueryPoolCreateInfo info = {
      .sType = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO,
      .queryType = VK_QUERY_TYPE_TIMESTAMP,
      .queryCount = 2 * _timer.frames,
  };
  return vkCreateQueryPool(_timer.device, &info, NULL, &_timer.pool) ==
         VK_SUCCESS;
}

static bool _vk_read(unsigned frame, double *elapsed) {
  uint64_t timestamps[2];
  VkResult result = vkGetQueryPoolResults(
      _timer.device, _timer.pool, 2 * frame, 2, sizeof(timestamps), timestamps,
      sizeof(timestamps[0]), VK_QUERY_RESULT_64_BIT);
  if (result != VK_SUCCESS)
    return false;

  *elapsed =
      (double)((timestamps[1] - timestamps[0]) & _timer.mask) * _timer.period;
  return true;
}

static void _vk_begin(VkCommandBuffer command) {
  if (!_timer.enabled || _timer.command)
    return;

  _timer.command = command;
  uint32_t first = 2 * _timer.frame;
  vkCmdResetQueryPool(command, _timer.pool, first, 2);
  /* the swapchain semaphore gates color output, so start at that stage. */
  vkCmdWriteTimestamp(command, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
                      _timer.pool, first);
}

void *gpu_gl_load_proc(const char *name) {
  union {
    GLFWglproc proc;
    void      *pointer;
  } address = {.proc = glfwGetProcAddress(name)};
  if (address.proc && strcmp(name, "glClear") == 0) {
    _gl_clear_impl = (void(APIENTRY *)(GLbitfield))address.proc;
    address.proc = (GLFWglproc)_gl_clear;
  }

  return address.pointer;
}

void gpu_gl_end_query(void) {
  if (_timer.gl_active) {
    _timer.gl_end_query(GL_TIME_ELAPSED);
    _timer.gl_active = false;
    _timer.recorded[_timer.frame] = true;
  }
}

bool gpu_timer_init(struct rn_state_t *runara, bool vulkan, unsigned frames) {
  _timer = (struct gpu_timer_t){.frames = frames, .vulkan = vulkan};
  _timer.recorded = calloc(frames, sizeof(*_timer.recorded));
  _timer.valid = _timer.recorded && (vulkan ? _vk_init(runara) : _gl_init());
  return _timer.valid;
}

void gpu_timer_begin(unsigned frame) {
  _timer.frame = frame;
  _timer.enabled = _timer.valid;
}

void gpu_timer_end(void) {
  gpu_gl_end_query();
  _timer.enabled = false;
}

struct gpu_result_t gpu_timer_collect(unsigned rendered) {
  struct gpu_result_t result = {0};
  bool                valid = _timer.valid;
  if (_timer.pool)
    valid = vkDeviceWaitIdle(_timer.device) == VK_SUCCESS && valid;

  for (unsigned i = 0; valid && i < _timer.frames; i++) {
    if (!_timer.recorded[i])
      continue;

    double elapsed;
    if (_timer.vulkan) {
      valid = _vk_read(i, &elapsed);
      if (!valid)
        break;
    } else {
      GLuint64 ns = 0;
      _timer.gl_get_query(_timer.gl_queries[i], GL_QUERY_RESULT, &ns);
      elapsed = (double)ns;
    }

    result.total_ns += elapsed;
    result.samples++;
  }

  if (_timer.gl_queries) {
    valid = glGetError() == GL_NO_ERROR && valid;
    _timer.gl_delete_queries((GLsizei)_timer.frames, _timer.gl_queries);
  }

  if (_timer.pool)
    vkDestroyQueryPool(_timer.device, _timer.pool, NULL);

  free(_timer.gl_queries);
  free(_timer.recorded);
  _timer = (struct gpu_timer_t){0};
  result.available = valid && result.samples == rendered;
  return result;
}

rn_result_t
__real_rn_gl_surface_create(struct rn_state_t                 *state,
                            const struct rn_gl_surface_impl_t *present,
                            struct rn_surface_t              **out);
rn_result_t
__wrap_rn_gl_surface_create(struct rn_state_t                 *state,
                            const struct rn_gl_surface_impl_t *present,
                            struct rn_surface_t              **out) {
  if (!present || !present->present)
    return __real_rn_gl_surface_create(state, present, out);

  _gl_present_impl = present->present;
  struct rn_gl_surface_impl_t timed = *present;
  timed.present = _gl_present;
  return __real_rn_gl_surface_create(state, &timed, out);
}

VKAPI_ATTR void VKAPI_CALL __real_vkCmdBeginRenderPass(
    VkCommandBuffer command, const VkRenderPassBeginInfo *begin,
    VkSubpassContents contents);
VKAPI_ATTR void VKAPI_CALL __real_vkCmdPipelineBarrier(
    VkCommandBuffer command, VkPipelineStageFlags src, VkPipelineStageFlags dst,
    VkDependencyFlags flags, uint32_t memory_count, const VkMemoryBarrier *memory,
    uint32_t buffer_count, const VkBufferMemoryBarrier *buffers,
    uint32_t image_count, const VkImageMemoryBarrier *images);
VKAPI_ATTR VkResult VKAPI_CALL __real_vkEndCommandBuffer(VkCommandBuffer command);

VKAPI_ATTR void VKAPI_CALL __wrap_vkCmdPipelineBarrier(
    VkCommandBuffer command, VkPipelineStageFlags src, VkPipelineStageFlags dst,
    VkDependencyFlags flags, uint32_t memory_count, const VkMemoryBarrier *memory,
    uint32_t buffer_count, const VkBufferMemoryBarrier *buffers,
    uint32_t image_count, const VkImageMemoryBarrier *images) {
  if (image_count == 1 &&
      images[0].newLayout == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL)
    _vk_begin(command);

  __real_vkCmdPipelineBarrier(command, src, dst, flags, memory_count, memory,
                              buffer_count, buffers, image_count, images);
}

VKAPI_ATTR void VKAPI_CALL __wrap_vkCmdBeginRenderPass(
    VkCommandBuffer command, const VkRenderPassBeginInfo *begin,
    VkSubpassContents contents) {
  _vk_begin(command);
  __real_vkCmdBeginRenderPass(command, begin, contents);
}

VKAPI_ATTR VkResult VKAPI_CALL __wrap_vkEndCommandBuffer(VkCommandBuffer command) {
  if (_timer.enabled && command == _timer.command) {
    vkCmdWriteTimestamp(command, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,
                        _timer.pool, 2 * _timer.frame + 1);
    _timer.recorded[_timer.frame] = true;
    _timer.command = VK_NULL_HANDLE;
  }

  return __real_vkEndCommandBuffer(command);
}
