<img align="left" style="width:100px" src="https://github.com/cococry/leif/blob/main/branding/logo.png" width="100px">

**leif.h is a single-header, high-performance immediate-mode UI framework**

***TL;DR:*** leif is a single-header library that accumulates UI elements and input events and produces **packed draw commands** alongside **damaged regions**, [reducing CPU times by up to 83% and GPU times by up to 78%](https://github.com/cococry/leif/tree/main#captured-profiling-samples) compared with [GPUI](https://github.com/zed-industries/gpui).

The library is designed to give embedding applications full control over their event loop, explicitly supporting **both blocking and polling loops**. Write immediate-mode UI even in a blocking application just as you would in a polling one, and have fun with all that extra battery life. 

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

If you want to profile leif on your own machine, use the shipped benchmark script that compares performance between leif and [GPUI](https://github.com/zed-industries/gpui). It profiles several different scenes and prints a performance overview of every scene for you to see. 

OpenGL backed renderer:
```console
./scripts/benchmark.sh --scene all --renderer gl
``` 

Vulkan backed renderer:
```console
./scripts/benchmark.sh --scene all --renderer vk
``` 

To benchmark an individual scene:

```console
./scripts/benchmark.sh --scene scrolling --renderer vk --frames 1000
``` 

Run ./scripts/benchmark.sh --help for all available options.

### Captured profiling samples (RX7900XTX, Ryzen 7 5700x)

#### Average time per input event

All times are in microseconds (µs). Lower is better.

| Renderer | UI thread CPU | Process CPU | GPU rendering |
|---|---:|---:|---:|
| leif + runara (OpenGL) | 228.71 | 286.81 | 13.89 |
| GPUI (wgpu) | 1113.30 | 1180.76 | 30.45 |
| leif + runara (Vulkan) | 253.33 | 317.04 | 17.72 |
| GPUI (wgpu) | 1127.78 | 1195.85 | 30.42 |

Percentage difference in process CPU time and GPU rendering time relative
to GPUI. Negative values favor leif.

| Scene | OpenGL CPU | OpenGL GPU | Vulkan CPU | Vulkan GPU |
|---|---:|---:|---:|---:|
| Animated layouts | -80.8% | -78.4% | -78.9% | -70.5% |
| Aligned buttons | -73.5% | -66.1% | -71.3% | -56.5% |
| Nested scrolling | -83.7% | -32.7% | -83.3% | -38.1% |
| Text wrapping | -41.2% | -36.8% | -38.0% | -37.0% |
| Text zoom | -59.7% | -54.7% | -53.5% | -21.8% |
| Typing | -72.8% | -70.6% | -70.5% | -63.5% |
| Nested clipping | -58.2% | -31.9% | -44.6% | +10.1% |
| Sparse updates | -84.4% | -75.8% | -82.1% | -69.8% |
| Color changes | -75.8% | -46.9% | -74.5% | -33.6% |
| All scenes | -75.7% | -54.4% | -73.5% | -41.8% |

On average, leif redrew 36.7% of the framebuffer with OpenGL and
37.3% with Vulkan.

Even in the nested scrolling benchmark, where every event required a
full framebuffer redraw, leif used over 83% less CPU time and 32–38%
less GPU rendering time than GPUI.

This benchmark environment was used for the sample:  
|  |  |
|---|---|
| CPU | AMD Ryzen 7 5700X |
| GPU | AMD Radeon RX 7900 XTX |
| Driver | Mesa 26.2.8 |
| OS | Void Linux, X11 |
| Resolution | 1280 × 720 |
| leif | a05eced |
| runara | 5.10.0 |
| GPUI | 0.3.0 (wgpu) |
| Build configuration | Optimized release builds |
| Warmup | 120 events per scene |
| Measurements | 600 events per scene |


### Captured profiling samples (ThinkPad X220)

The ThinkPad X220 only support OpenGL 3.3 and does not have hardware Vulkan support, so only OpenGL profiling was performed. GPUI was forced to use OpenGL 3.3 through webgpu. 

#### Average time per input event

All times are in microseconds (µs). Lower is better.

| Scene | leif UI thread CPU | GPUI UI thread CPU | leif process CPU | GPUI process CPU | leif GPU | GPUI GPU |
|---|---:|---:|---:|---:|---:|---:|
| Animated layouts | 676.623 | 5845.183 | 794.745 | 6001.986 | 117.184 | 3694.521 |
| Aligned buttons | 900.945 | 5984.166 | 1043.429 | 6153.471 | 105.015 | 2158.960 |
| Nested scrolling | 2951.252 | 11659.273 | 3129.592 | 11773.285 | 2048.941 | 3225.809 |
| Text wrapping | 1525.825 | 4834.926 | 1691.700 | 4996.203 | 1685.881 | 2990.170 |
| Text zoom | 1056.201 | 4031.461 | 1210.717 | 4188.824 | 798.260 | 1858.065 |
| Typing | 606.907 | 4163.911 | 752.641 | 4325.886 | 29.715 | 2274.108 |
| Nested clipping | 1424.365 | 4057.858 | 1586.798 | 4216.636 | 1914.506 | 2762.192 |
| Sparse updates | 807.079 | 8994.317 | 948.058 | 9152.126 | 21.034 | 5572.427 |
| Color changes | 1562.218 | 8845.946 | 1736.680 | 8997.553 | 1418.642 | 5559.132 |
| All scenes | 1279.046 | 6490.782 | 1432.707 | 6645.108 | 904.353 | 3343.932 |

Percentage difference in process CPU time and GPU rendering time relative
to GPUI. Negative values favor leif.

| Scene | OpenGL CPU | OpenGL GPU |
|---|---:|---:|
| Animated layouts | -86.8% | -96.8% |
| Aligned buttons | -83.0% | -95.1% |
| Nested scrolling | -73.4% | -36.5% |
| Text wrapping | -66.1% | -43.6% |
| Text zoom | -71.1% | -57.0% |
| Typing | -82.6% | -98.7% |
| Nested clipping | -62.4% | -30.7% |
| Sparse updates | -89.6% | -99.6% |
| Color changes | -80.7% | -74.5% |
| All scenes | -78.4% | -73.0% |

This benchmark environment was used for the sample:

|  |  |
|---|---|
| CPU | Intel(R) Core(TM) i5-2540M CPU @ 2.60GHz |
| GPU | Intel HD Graphics 3000 |
| Driver | Mesa 26.2.8 |
| OS | Void Linux, X11 |
| Resolution | 1280 × 720 |
| leif | 69e23f1 |
| runara | 5.10.2 |
| GPUI | 0.3.0 (wgpu) |
| Build configuration | Optimized release builds |
| Warmup | 120 events per scene |
| Measurements | 600 events per scene |
