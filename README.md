<img align="left" style="width:100px" src="https://github.com/cococry/leif/blob/main/branding/logo.png" width="100px">

**leif.h is a single-header, high-performance immediate-mode UI framework**

***TL;DR:*** leif is a single-header library that accumulates UI elements and input events and produces **packed draw commands** alongside **damaged regions**, [reducing frame-times by up to 50% and GPU times by up to 80%](https://github.com/cococry/leif/tree/main#captured-profiling-samples) compared with full composition.      

The library is designed to give embedding applications full control over their event loop, explicitly supporting **both blocking and polling loops**. Write intimidate-mode UI even in a blocking application just as you would in a polling one, and have fun with all that extra battery life. 

**Layout, animations, and a comprehensive styling system** all fit naturally together out of the box. All you need to bring is a renderer and, if your application is interactive, an input backend.

leif also comes with batteries included, if you like. [runara](https://github.com/cococry/runara), a high-performance Vulkan and OpenGL renderer, is fully integrated and enabled by default.    

---

## Features
- Single header C library with libc as its only dependency  
- Simple, immediate-mode API 
- Fast, modular layout system
- Built-in **damage tracking**
- Comprehensive **styling system**
- Highly **customizable animations** 
- Support for **both polling and blocking** event loops
- Optional, high-performance Vulkan and OpenGL renderer, enabled by default
- Slim, readable, **bloat-free codebase**

## Building 

For your own application, follow runara's [build and install instructions](https://github.com/cococry/runara)
and enable its text module. Define `LEIF_IMPLEMENTATION` once before including
`leif.h`, and link with `-lrunara` (plus its dependencies if linking statically).

### Examples 

The examples need a C compiler, Git, Meson, Ninja, pkg-config, and development
packages for GLFW, OpenGL/EGL, FreeType, HarfBuzz, and ICU.

From the repository root:

```sh
./scripts/build_examples.sh
./build/polling-glfw
./build/blocking-glfw
```

 > [!NOTE] 
> The `build_examples.sh` script clones [runara](https://github.com/cococry/runara), so you do not need to provide it beforehand.

## Performance 

If you want to profile leif on your own machine, use the shipped benchmark script that profiles the same scene(s) across different configurations of [Nuklear](https://github.com/Immediate-Mode-UI/Nuklear) and leif:

OpenGL backed renderer:
```console
./scripts/benchmark.sh -renderer gl --frames 10000 --warmup 0
``` 

Vulkan backed renderer:
```console
./scripts/benchmark.sh -renderer vk --frames 10000 --warmup 0
``` 

 > [!NOTE]
> Both nuklear and leif use [runara](https://github.com/cococry/runara) for rendering in the benchmark.

### Captured profiling samples

<img width="800px" src="https://github.com/cococry/leif/blob/main/branding/rx7900xtx-profiling.png">
This was captured on an AMD RX7900 XTX GPU along with a Ryzen 7 3700x CPU.
