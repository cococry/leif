#define GL_GLEXT_PROTOTYPES
#include <EGL/egl.h>
#include <GL/gl.h>
#include <vulkan/vk_layer.h>

#include <dlfcn.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

static VkInstance                _instance;
static VkDevice                  _device;
static PFN_vkGetInstanceProcAddr _instance_proc;
static PFN_vkGetDeviceProcAddr   _device_proc;
static PFN_vkCmdPipelineBarrier  _barrier;
static PFN_vkCmdEndRenderPass    _end_pass;
static PFN_vkCmdResetQueryPool   _reset;
static PFN_vkCmdWriteTimestamp   _write;
static PFN_vkQueuePresentKHR     _present;
static VkQueryPool               _pool;
static float                     _period;
static uint64_t                  _mask;
static unsigned                  _capacity, _passes, _presents;
static VkImage                   _output;
static unsigned                  _starts, _ends;
static bool                      _invalid;
static EGLDisplay                _display;
static EGLContext                _context;
static EGLSurface                _surface;
static GLuint                   *_queries;

static void _draw_buffers(GLsizei count, const GLenum *buffers);
static void _flush(void);
static __eglMustCastToProperFunctionPointerType _gl_proc(const char *name);
static bool                                     _gl_begin(unsigned frames);
static unsigned _gl_collect(unsigned frames, double *ns);

static VkResult _create_instance(const VkInstanceCreateInfo  *info,
                                 const VkAllocationCallbacks *allocator,
                                 VkInstance                  *instance);
static VkResult _create_device(VkPhysicalDevice             physical,
                               const VkDeviceCreateInfo    *info,
                               const VkAllocationCallbacks *allocator,
                               VkDevice                    *device);
static void     _transition(VkCommandBuffer command, VkPipelineStageFlags src,
                            VkPipelineStageFlags dst, VkDependencyFlags flags,
                            uint32_t memory_count, const VkMemoryBarrier *memory,
                            uint32_t                     buffer_count,
                            const VkBufferMemoryBarrier *buffers,
                            uint32_t                     image_count,
                            const VkImageMemoryBarrier  *images);
static void     _end(VkCommandBuffer command);
static VkResult _submit(VkQueue queue, const VkPresentInfoKHR *info);
static PFN_vkVoidFunction _get_device(VkDevice device, const char *name);
static PFN_vkVoidFunction _get_instance(VkInstance instance, const char *name);

static void _draw_buffers(GLsizei count, const GLenum *buffers) {
  if (count == 1 && *buffers == GL_BACK) {
    glDrawBuffer(GL_BACK);
    if (_queries) {
      _presents++;
      if (_ends != _presents || _starts != _presents)
        _invalid = true;
    }

    return;
  }

  glDrawBuffers(count, buffers);
  if (!_queries || count != 1 || *buffers != GL_COLOR_ATTACHMENT0)
    return;

  if (_ends != _presents || _presents >= _capacity) {
    _invalid = true;
  } else if (_starts == _presents) {
    glBeginQuery(GL_TIME_ELAPSED, _queries[_starts++]);
  }
}

static void _flush(void) {
  if (_queries && _starts > _ends) {
    glEndQuery(GL_TIME_ELAPSED);
    _ends++;
  }

  glFlush();
}

static __eglMustCastToProperFunctionPointerType _gl_proc(const char *name) {
  if (!strcmp(name, "glDrawBuffers") && eglQueryAPI() == EGL_OPENGL_API) {
    _context = eglGetCurrentContext();
    _display = eglGetCurrentDisplay();
    _surface = eglGetCurrentSurface(EGL_DRAW);
    return (__eglMustCastToProperFunctionPointerType)_draw_buffers;
  }

  if (!strcmp(name, "glFlush"))
    return _flush;

  return eglGetProcAddress(name);
}

static bool _gl_begin(unsigned frames) {
  if (!_context || !eglMakeCurrent(_display, _surface, _surface, _context))
    return false;

  GLint bits = 0;
  glGetQueryiv(GL_TIME_ELAPSED, GL_QUERY_COUNTER_BITS, &bits);
  if (bits > 0) {
    _queries = calloc(frames, sizeof(*_queries));
    if (_queries)
      glGenQueries(frames, _queries);
  }

  bool ok = _queries && glGetError() == GL_NO_ERROR;
  return eglMakeCurrent(_display, EGL_NO_SURFACE, EGL_NO_SURFACE,
                        EGL_NO_CONTEXT) &&
         ok;
}

static unsigned _gl_collect(unsigned frames, double *ns) {
  if (!eglMakeCurrent(_display, _surface, _surface, _context))
    return 0;

  bool ok = !_invalid && _presents == frames && _ends == frames;
  for (unsigned i = 0; ok && i < frames; i++) {
    GLuint64 elapsed = 0;
    glGetQueryObjectui64v(_queries[i], GL_QUERY_RESULT, &elapsed);
    *ns += elapsed;
  }

  glDeleteQueries(frames, _queries);
  free(_queries);
  _queries = NULL;
  ok = ok && glGetError() == GL_NO_ERROR;
  if (!eglMakeCurrent(_display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT))
    return 0;

  return ok ? frames : 0;
}

static VkResult _create_instance(const VkInstanceCreateInfo  *info,
                                 const VkAllocationCallbacks *allocator,
                                 VkInstance                  *instance) {
  const VkLayerInstanceCreateInfo *chain = info->pNext;
  while (chain &&
         (chain->sType != VK_STRUCTURE_TYPE_LOADER_INSTANCE_CREATE_INFO ||
          chain->function != VK_LAYER_LINK_INFO))
    chain = chain->pNext;

  if (!chain)
    return VK_ERROR_INITIALIZATION_FAILED;

  VkLayerInstanceLink *link = chain->u.pLayerInfo;
  _instance_proc = link->pfnNextGetInstanceProcAddr;
  ((VkLayerInstanceCreateInfo *)chain)->u.pLayerInfo = link->pNext;
  PFN_vkCreateInstance create =
      (PFN_vkCreateInstance)_instance_proc(NULL, "vkCreateInstance");
  VkResult result = create(info, allocator, instance);
  if (result == VK_SUCCESS)
    _instance = *instance;

  return result;
}

#define DEVICE_PROC(name) ((PFN_vk##name)_device_proc(_device, "vk" #name))

static VkResult _create_device(VkPhysicalDevice             physical,
                               const VkDeviceCreateInfo    *info,
                               const VkAllocationCallbacks *allocator,
                               VkDevice                    *device) {
  const VkLayerDeviceCreateInfo *chain = info->pNext;
  while (chain &&
         (chain->sType != VK_STRUCTURE_TYPE_LOADER_DEVICE_CREATE_INFO ||
          chain->function != VK_LAYER_LINK_INFO))
    chain = chain->pNext;

  if (!chain)
    return VK_ERROR_INITIALIZATION_FAILED;

  VkLayerDeviceLink *link = chain->u.pLayerInfo;
  PFN_vkCreateDevice create =
      (PFN_vkCreateDevice)link->pfnNextGetInstanceProcAddr(_instance,
                                                           "vkCreateDevice");
  _device_proc = link->pfnNextGetDeviceProcAddr;
  ((VkLayerDeviceCreateInfo *)chain)->u.pLayerInfo = link->pNext;
  VkResult result = create(physical, info, allocator, device);
  if (result != VK_SUCCESS)
    return result;

  _device = *device;
  _barrier = DEVICE_PROC(CmdPipelineBarrier);
  _end_pass = DEVICE_PROC(CmdEndRenderPass);
  _reset = DEVICE_PROC(CmdResetQueryPool);
  _write = DEVICE_PROC(CmdWriteTimestamp);
  _present = DEVICE_PROC(QueuePresentKHR);

  VkPhysicalDeviceProperties        props;
  PFN_vkGetPhysicalDeviceProperties properties =
      (PFN_vkGetPhysicalDeviceProperties)_instance_proc(
          _instance, "vkGetPhysicalDeviceProperties");
  properties(physical, &props);
  _period = props.limits.timestampPeriod;

  PFN_vkGetPhysicalDeviceQueueFamilyProperties families =
      (PFN_vkGetPhysicalDeviceQueueFamilyProperties)_instance_proc(
          _instance, "vkGetPhysicalDeviceQueueFamilyProperties");
  uint32_t count;
  families(physical, &count, NULL);
  VkQueueFamilyProperties *queues = calloc(count, sizeof(*queues));
  if (queues) {
    families(physical, &count, queues);
    unsigned bits =
        queues[info->pQueueCreateInfos[0].queueFamilyIndex].timestampValidBits;
    _mask = bits < 64 ? (UINT64_C(1) << bits) - 1 : UINT64_MAX;
    free(queues);
  }

  return result;
}

static void _transition(VkCommandBuffer command, VkPipelineStageFlags src,
                        VkPipelineStageFlags dst, VkDependencyFlags flags,
                        uint32_t memory_count, const VkMemoryBarrier *memory,
                        uint32_t                     buffer_count,
                        const VkBufferMemoryBarrier *buffers,
                        uint32_t                     image_count,
                        const VkImageMemoryBarrier  *images) {
  bool finish = false;
  if (_pool && _presents < _capacity) {
    for (uint32_t i = 0; i < image_count; i++) {
      const VkImageMemoryBarrier *image = &images[i];
      if (image->newLayout == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL) {
        if (_starts != _presents) {
          _invalid = true;
          continue;
        }

        _output = image->image;
        _starts++;
        _reset(command, _pool, 2 * _presents, 2);
        _write(command, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, _pool,
               2 * _presents);
      } else if (image->oldLayout == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL &&
                 image->newLayout == VK_IMAGE_LAYOUT_PRESENT_SRC_KHR) {
        if (_ends != _presents || _output != image->image) {
          _invalid = true;
          continue;
        }

        _ends++;
        finish = true;
      }
    }
  }

  _barrier(command, src, dst, flags, memory_count, memory, buffer_count,
           buffers, image_count, images);
  if (finish)
    _write(command, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, _pool,
           2 * _presents + 1);
}

static void _end(VkCommandBuffer command) {
  _end_pass(command);
  if (_capacity)
    _passes++;
}

static VkResult _submit(VkQueue queue, const VkPresentInfoKHR *info) {
  VkResult result = _present(queue, info);
  if (_capacity) {
    _presents++;
    if (_starts != _presents || _ends != _presents || _passes != _presents ||
        (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR))
      _invalid = true;
  }

  return result;
}

static PFN_vkVoidFunction _get_device(VkDevice device, const char *name) {
  if (!strcmp(name, "vkCmdPipelineBarrier"))
    return (PFN_vkVoidFunction)_transition;

  if (!strcmp(name, "vkCmdEndRenderPass"))
    return (PFN_vkVoidFunction)_end;

  if (!strcmp(name, "vkQueuePresentKHR"))
    return (PFN_vkVoidFunction)_submit;

  return _device_proc(device, name);
}

static PFN_vkVoidFunction _get_instance(VkInstance instance, const char *name) {
  if (!strcmp(name, "vkCreateInstance"))
    return (PFN_vkVoidFunction)_create_instance;

  if (!strcmp(name, "vkCreateDevice"))
    return (PFN_vkVoidFunction)_create_device;

  if (!strcmp(name, "vkGetDeviceProcAddr"))
    return (PFN_vkVoidFunction)_get_device;

  return _instance_proc ? _instance_proc(instance, name) : NULL;
}

VKAPI_ATTR VkResult VKAPI_CALL
vkNegotiateLoaderLayerInterfaceVersion(VkNegotiateLayerInterface *v) {
  if (v->loaderLayerInterfaceVersion < 2)
    return VK_ERROR_INITIALIZATION_FAILED;

  v->loaderLayerInterfaceVersion = 2;
  v->pfnGetInstanceProcAddr = _get_instance;
  v->pfnGetDeviceProcAddr = _get_device;
  v->pfnGetPhysicalDeviceProcAddr = NULL;
  return VK_SUCCESS;
}

void *__wrap_dlsym(void *handle, const char *name) {
  if (!strcmp(name, "eglGetProcAddress") && getenv("LEIF_GPUI_GL"))
    return (void *)_gl_proc;

  return dlsym(handle, name);
}

bool gpui_timer_start(unsigned frames) {
  _capacity = frames;
  if (getenv("LEIF_GPUI_GL"))
    return _gl_begin(frames);

  VkQueryPoolCreateInfo info = {.sType =
                                    VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO,
                                .queryType = VK_QUERY_TYPE_TIMESTAMP,
                                .queryCount = frames * 2};
  return _device && _mask &&
         DEVICE_PROC(CreateQueryPool)(_device, &info, NULL, &_pool) ==
             VK_SUCCESS;
}

unsigned gpui_timer_collect(double *ns) {
  unsigned frames = _capacity;
  _capacity = 0;
  if (_queries)
    return _gl_collect(frames, ns);

  bool presented = _presents == frames;
  bool ok = DEVICE_PROC(DeviceWaitIdle)(_device) == VK_SUCCESS && !_invalid &&
            presented;
  size_t    bytes = frames * 2 * sizeof(uint64_t);
  uint64_t *ticks = malloc(bytes);
  if (ok && ticks &&
      DEVICE_PROC(GetQueryPoolResults)(_device, _pool, 0, frames * 2, bytes,
                                       ticks, sizeof(*ticks),
                                       VK_QUERY_RESULT_64_BIT) == VK_SUCCESS) {
    for (unsigned i = 0; i < frames; i++)
      *ns += (double)((ticks[2 * i + 1] - ticks[2 * i]) & _mask) * _period;
  } else {
    frames = 0;
  }

  free(ticks);
  DEVICE_PROC(DestroyQueryPool)(_device, _pool, NULL);
  _pool = NULL;
  return presented ? frames : UINT32_MAX;
}
