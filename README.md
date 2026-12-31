<img align="left" style="width:100px" src="https://github.com/cococry/leif/blob/main/branding/logo.png" width="100px">

**leif.h is a single-header, high-performance immediate-mode UI framework**

***TL;DR:*** leif is a single-header library that accumulates UI elements and input events and produces **packed draw commands** alongside **damaged regions**, [reducing CPU times by up to 89% and GPU times by up to 99%](https://github.com/cococry/leif/tree/main#performance) compared with [GPUI](https://github.com/zed-industries/gpui).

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

### **TL;DR:**
Across all tested platforms and workloads, leif with [runara](https://github.com/cococry/runara) used **71.1% less CPU time and 63.2% less GPU rendering time** than 
[GPUI](https://github.com/zed-industries/gpui) on average. leif achieves these results in just **3.1k lines of code**, or **16.3k including runara**. GPUI spans 
approximately **153k lines of code** across all supported platforms.

---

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

### Captured profiling samples (ThinkPad X220)

The ThinkPad X220 only supports OpenGL 3.3 and does not have hardware Vulkan support, so only OpenGL profiling was performed. GPUI was forced to use OpenGL 3.3 through webgpu. 

#### Average time per input event

All times are in microseconds (µs). Lower is better.

| Renderer | UI thread CPU | Process CPU | GPU rendering |
|---|---:|---:|---:|
| leif + runara (OpenGL) | 1279.05 | 1432.71 | 904.35 |
| GPUI (wgpu) | 6490.78 | 6645.11 | 3343.93 |

#### Time per input event by scene

CPU and GPU reductions are relative to GPUI.

| Scene | leif CPU | GPUI CPU | leif GPU | GPUI GPU | CPU reduction | GPU reduction |
|---|---:|---:|---:|---:|---:|---:|
| Animated layouts | 794.745 | 6001.986 | 117.184 | 3694.521 | 86.8% | 96.8% |
| Aligned buttons | 1043.429 | 6153.471 | 105.015 | 2158.960 | 83.0% | 95.1% |
| Nested scrolling | 3129.592 | 11773.285 | 2048.941 | 3225.809 | 73.4% | 36.5% |
| Text wrapping | 1691.700 | 4996.203 | 1685.881 | 2990.170 | 66.1% | 43.6% |
| Text zoom | 1210.717 | 4188.824 | 798.260 | 1858.065 | 71.1% | 57.0% |
| Typing | 752.641 | 4325.886 | 29.715 | 2274.108 | 82.6% | 98.7% |
| Nested clipping | 1586.798 | 4216.636 | 1914.506 | 2762.192 | 62.4% | 30.7% |
| Sparse updates | 948.058 | 9152.126 | 21.034 | 5572.427 | 89.6% | 99.6% |
| Color changes | 1736.680 | 8997.553 | 1418.642 | 5559.132 | 80.7% | 74.5% |
| All scenes | 1432.707 | 6645.108 | 904.353 | 3343.932 | 78.4% | 73.0% |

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


### Captured profiling samples (RX 7900 XTX, Ryzen 7 5700X)

#### Average time per input event

All times are in microseconds (µs). Lower is better.

| Renderer | UI thread CPU | Process CPU | GPU rendering |
|---|---:|---:|---:|
| leif + runara (OpenGL) | 184.92 | 238.46 | 13.94 |
| GPUI (wgpu, OpenGL) | 1071.90 | 1185.58 | 17.61 |
| leif + runara (Vulkan) | 189.22 | 255.16 | 15.01 |
| GPUI (wgpu, Vulkan) | 1029.17 | 1127.85 | 30.51 |

#### Time per input event by scene

CPU and GPU reductions are relative to GPUI on the same backend. CPU times
include all threads in the process. GPU times exclude presentation.
A negative reduction means leif took longer than GPUI.

##### OpenGL

| Scene | leif CPU | GPUI CPU | leif GPU | GPUI GPU | CPU reduction | GPU reduction |
|---|---:|---:|---:|---:|---:|---:|
| Animated layouts | 147.434 | 895.840 | 6.424 | 16.593 | 83.5% | 61.3% |
| Aligned buttons | 205.006 | 855.740 | 9.642 | 15.183 | 76.0% | 36.5% |
| Nested scrolling | 483.534 | 3606.486 | 21.619 | 19.485 | 86.6% | -10.9% |
| Text wrapping | 269.108 | 772.189 | 19.058 | 17.563 | 65.1% | -8.5% |
| Text zoom | 198.975 | 661.629 | 12.640 | 14.665 | 69.9% | 13.8% |
| Typing | 152.587 | 654.392 | 8.129 | 14.869 | 76.7% | 45.3% |
| Nested clipping | 225.284 | 637.524 | 22.633 | 19.864 | 64.7% | -13.9% |
| Sparse updates | 191.591 | 1298.487 | 7.832 | 20.203 | 85.2% | 61.2% |
| Color changes | 272.603 | 1287.915 | 17.511 | 20.081 | 78.8% | 12.8% |
| All scenes | 238.458 | 1185.578 | 13.943 | 17.612 | 79.9% | 20.8% |

##### Vulkan

| Scene | leif CPU | GPUI CPU | leif GPU | GPUI GPU | CPU reduction | GPU reduction |
|---|---:|---:|---:|---:|---:|---:|
| Animated layouts | 154.612 | 828.872 | 6.580 | 29.640 | 81.3% | 77.8% |
| Aligned buttons | 216.230 | 776.387 | 9.669 | 28.292 | 72.1% | 65.8% |
| Nested scrolling | 501.788 | 3560.874 | 18.573 | 31.976 | 85.9% | 41.9% |
| Text wrapping | 286.741 | 709.144 | 19.585 | 29.928 | 59.6% | 34.6% |
| Text zoom | 225.345 | 627.588 | 18.312 | 27.807 | 64.1% | 34.1% |
| Typing | 169.171 | 652.960 | 7.788 | 27.839 | 74.1% | 72.0% |
| Nested clipping | 252.931 | 536.101 | 31.351 | 32.960 | 52.8% | 4.9% |
| Sparse updates | 203.405 | 1235.352 | 7.622 | 33.051 | 83.5% | 76.9% |
| Color changes | 286.173 | 1223.376 | 15.567 | 33.094 | 76.6% | 53.0% |
| All scenes | 255.155 | 1127.851 | 15.005 | 30.510 | 77.4% | 50.8% |

#### Framebuffer redraws

Across 5,400 input events per backend, leif recorded the following passes.
The average percentage of the framebuffer redrawn per event includes follow-up
passes and counts skipped passes as zero pixels.

| Renderer | Passes | Follow-ups | Full | Partial | Skipped | Pixels redrawn per event |
|---|---:|---:|---:|---:|---:|---:|
| OpenGL | 5,550 | 150 | 600 | 4,669 | 281 | 36.7% |
| Vulkan | 5,550 | 150 | 600 | 4,669 | 281 | 37.3% |

Nested scrolling required a full framebuffer redraw on every event.
On OpenGL, leif used 86.6% less process CPU time and 10.9% more GPU rendering
time than GPUI. On Vulkan, leif used 85.9% less process CPU time and
41.9% less GPU rendering time.

#### Benchmark environment

|  |  |
|---|---|
| CPU | AMD Ryzen 7 5700X |
| GPU | AMD Radeon RX 7900 XTX |
| Driver | Mesa 26.2.8 |
| OS | Void Linux, X11 |
| Resolution | 1280 × 720 |
| leif | c62d317 |
| runara | 5.10.2 |
| GPUI | 0.3.0 (wgpu, floating benchmark window) |
| Build configuration | Optimized release builds |
| Warmup | 120 events per scene |
| Measurements | 600 events per scene |

### Captured profiling samples (ThinkPad X270)

#### Average time per input event

All times are in microseconds (µs). Lower is better.

| Renderer | UI thread CPU | Process CPU | GPU rendering |
|---|---:|---:|---:|
| leif + runara (OpenGL) | 1772.99 | 2032.52 | 636.70 |
| GPUI (wgpu, OpenGL) | 6635.28 | 7038.91 | 1146.24 |
| leif + runara (Vulkan) | 2013.75 | 2623.04 | 594.70 |
| GPUI (wgpu, Vulkan) | 6071.55 | 6778.46 | 1344.77 |

#### Time per input event by scene

CPU and GPU reductions are relative to GPUI. CPU times cover the entire
process. Negative reductions indicate that leif took longer than GPUI.

##### OpenGL

| Scene | leif CPU | GPUI CPU | leif GPU | GPUI GPU | CPU reduction | GPU reduction |
|---|---:|---:|---:|---:|---:|---:|
| Animated layouts | 1213.532 | 6609.688 | 113.398 | 1016.298 | 81.6% | 88.8% |
| Aligned buttons | 1522.700 | 5392.230 | 120.393 | 976.000 | 71.8% | 87.7% |
| Nested scrolling | 4085.140 | 13868.275 | 1033.001 | 1127.738 | 70.5% | 8.4% |
| Text wrapping | 2496.759 | 5905.335 | 1185.100 | 1069.480 | 57.7% | -10.8% |
| Text zoom | 1714.079 | 5128.009 | 477.957 | 823.063 | 66.6% | 41.9% |
| Typing | 1114.414 | 5225.185 | 57.090 | 973.237 | 78.7% | 94.1% |
| Nested clipping | 2191.926 | 4950.004 | 1276.825 | 1227.246 | 55.7% | -4.0% |
| Sparse updates | 1452.828 | 8210.894 | 34.483 | 1551.287 | 82.3% | 97.8% |
| Color changes | 2501.291 | 8060.596 | 1432.012 | 1551.811 | 69.0% | 7.7% |
| All scenes | 2032.519 | 7038.913 | 636.695 | 1146.240 | 71.1% | 44.5% |

##### Vulkan

| Scene | leif CPU | GPUI CPU | leif GPU | GPUI GPU | CPU reduction | GPU reduction |
|---|---:|---:|---:|---:|---:|---:|
| Animated layouts | 1555.937 | 6085.628 | 118.216 | 1258.014 | 74.4% | 90.6% |
| Aligned buttons | 2115.926 | 4896.785 | 180.928 | 1195.093 | 56.8% | 84.9% |
| Nested scrolling | 4902.481 | 13190.658 | 1041.991 | 1295.432 | 62.8% | 19.6% |
| Text wrapping | 3048.974 | 5866.269 | 1346.156 | 1196.037 | 48.0% | -12.6% |
| Text zoom | 2361.154 | 4917.404 | 460.662 | 935.587 | 52.0% | 50.8% |
| Typing | 1609.048 | 5111.053 | 61.475 | 977.290 | 68.5% | 93.7% |
| Nested clipping | 2901.347 | 4945.625 | 1187.236 | 1408.810 | 41.3% | 15.7% |
| Sparse updates | 2003.743 | 7975.383 | 59.552 | 1919.716 | 74.9% | 96.9% |
| Color changes | 3108.763 | 8017.326 | 896.112 | 1916.955 | 61.2% | 53.3% |
| All scenes | 2623.041 | 6778.459 | 594.703 | 1344.771 | 61.3% | 55.8% |

This benchmark environment was used for the sample:

|  |  |
|---|---|
| CPU | Intel(R) Core(TM) i5-6300U CPU @ 2.40GHz |
| GPU | Intel HD Graphics 520 |
| Driver | Mesa 26.2.5 |
| OS | Void Linux, X11 |
| Resolution | 1280 × 720 |
| leif | 0692e7c |
| runara | 5.10.2 |
| GPUI | 0.3.0 (wgpu) |
| Build configuration | Optimized release builds |
| Warmup | 120 events per scene |
| Measurements | 600 events per scene |
