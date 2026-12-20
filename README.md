[![LFX Active Contributors](https://insights.linuxfoundation.org/api/badge/active-contributors?project=thorvg&repos=https://github.com/thorvg/thorvg)](https://insights.linuxfoundation.org/project/thorvg/repository/thorvg_thorvg)
[![CodeFactor](https://www.codefactor.io/repository/github/thorvg/thorvg/badge)](https://www.codefactor.io/repository/github/thorvg/thorvg)
![BinarySize](https://img.shields.io/badge/Size->170kb-black)
[![License](https://img.shields.io/badge/licence-MIT-green.svg?style=flat)](LICENSE)
[![Wikipedia](https://img.shields.io/badge/Wikipedia-000000?style=flat&logo=wikipedia&logoColor=white)](https://en.wikipedia.org/wiki/Thor_Vector_Graphics)
[![DeepWiki](https://img.shields.io/badge/DeepWiki-Doc-blue)](https://deepwiki.com/thorvg/thorvg)
[![Discord](https://img.shields.io/badge/Community-5865f2?style=flat&logo=discord&logoColor=white)](https://discord.gg/n25xj6J6HM)
[![OpenCollective](https://img.shields.io/badge/OpenCollective-84B5FC?style=flat&logo=opencollective&logoColor=white)](https://opencollective.com/thorvg)
<br>
[![Build Ubuntu](https://github.com/thorvg/thorvg/actions/workflows/build_ubuntu.yml/badge.svg?branch=main&event=push)](https://github.com/thorvg/thorvg/actions/workflows/build_ubuntu.yml)
[![Build Windows](https://github.com/thorvg/thorvg/actions/workflows/build_windows.yml/badge.svg?branch=main&event=push)](https://github.com/thorvg/thorvg/actions/workflows/build_windows.yml)
[![Build macOS](https://github.com/thorvg/thorvg/actions/workflows/build_macos.yml/badge.svg?branch=main&event=push)](https://github.com/thorvg/thorvg/actions/workflows/build_macos.yml)
[![Build iOS](https://github.com/thorvg/thorvg/actions/workflows/build_ios.yml/badge.svg?branch=main&event=push)](https://github.com/thorvg/thorvg/actions/workflows/build_ios.yml)
[![Build Android](https://github.com/thorvg/thorvg/actions/workflows/build_android.yml/badge.svg?branch=main&event=push)](https://github.com/thorvg/thorvg/actions/workflows/build_android.yml)
<br>
[![Latest](https://img.shields.io/github/v/release/thorvg/thorvg?color=orange)](https://github.com/thorvg/thorvg/releases/latest)
[![vcpkg](https://img.shields.io/vcpkg/v/thorvg?color=orange)](https://vcpkg.link/ports/thorvg)
[![ArchLinux](https://img.shields.io/aur/version/thorvg?color=orange)](https://aur.archlinux.org/packages/thorvg)
[![Conan](https://img.shields.io/conan/v/thorvg)](https://conan.io/center/recipes/thorvg)
[![Fedora](https://img.shields.io/fedora/v/thorvg?color=orange)](https://src.fedoraproject.org/rpms/thorvg)
[![MSYS2](https://img.shields.io/badge/msys2-Latest-orange)](https://packages.msys2.org/packages/mingw-w64-x86_64-thorvg?repo=mingw64)
[![Nimble](https://img.shields.io/badge/nimble-Latest-FFE953?color=orange)](https://nimble.directory/pkg/thorvg)
[![DUB](https://img.shields.io/dub/v/bindbc-thorvg?color=orange)](https://code.dlang.org/packages/bindbc-thorvg)
[![Homebrew](https://img.shields.io/homebrew/v/thorvg?color=orange)](https://formulae.brew.sh/formula/thorvg)
[![npm](https://img.shields.io/npm/v/@thorvg/webcanvas?color=orange)](https://www.npmjs.com/package/@thorvg/webcanvas)
[![PyPI version](https://img.shields.io/pypi/v/thorvg-python?color=orange)](https://pypi.org/project/thorvg-python/)
[![Crates.io](https://img.shields.io/crates/v/thorvg?color=orange)](https://crates.io/crates/thorvg)
[![Debian](https://img.shields.io/debian/v/libthorvg-dev/forky?color=orange)](https://packages.debian.org/forky/libthorvg-dev)
[![Packagist](https://img.shields.io/badge/packagist-lastest-F28D1A?color=orange)](https://packagist.org/packages/php-io-extensions/thorvg)
<br>

# ThorVG

<p align="center">
  <img width="550" height="auto" src="https://github.com/thorvg/thorvg.site/blob/main/readme/logo/animated_brand.svg">
</p>

**Thor Vector Graphics** is a **production-ready** vector graphics engine designed for creating **interactive apps** and **creative tools**. It combines **high performance** with **lightweight efficiency**, as Thor embodies a dual meaning—symbolizing both immense strength and lightning-fast agility. Embracing the philosophy of simplicity leads to reliability, the ThorVG project provides easy, **user-friendly interfaces** while maintaining a **compact footprint** and **minimal overhead**. <br />
<br />
The following primitives are supported by ThorVG: <br />
 
- **Lines & Shapes**: rectangles, circles, paths, and arbitrary vector geometry
- **Filling**: solid colors / linear, radial, and conic gradients
- **Stroking**: stroke width, joins, caps, dash patterns, and trimming
- **Scene Management**: retained-mode scene graph and hierarchical transformations
- **Composition**: W3C compositing and blending modes, masking, clipping, and nested scenes
- **Text**: unicode, scalable TTF/OTF fonts, and multi-line text layout
- **Images**: SVG, PNG, JPEG, WebP, and raw bitmaps
- **Effects**: Gaussian & motion blur, drop shadow, tint, tritone, color replacement, and fill effects
- **Animations**: Lottie and GIF playback and rendering

<p align="center">
  <img width="700" height="auto" src="https://github.com/thorvg/thorvg.site/blob/main/readme/example_primitives.png">
</p>

### Lightweight Design
​ThorVG is designed for a wide range of programs, offering adaptability for integration and use in various applications and systems. It achieves this through a single binary with selectively buildable, modular components in a building block style. This ensures both optimal size and easy maintenance. <br />

<p align="center">
  <img width="750" height="auto" src="https://github.com/thorvg/thorvg.site/blob/main/readme/example_structure.png">
</p>

The ThorVG core library can be built with a binary size as small as approximately **170KB**. This is significantly smaller compared to graphics engines designed primarily for desktop environments and offers the following advantages.<br />

- **Memory Efficiency**: Thanks to its low runtime memory usage, ThorVG operates stably even on low-spec systems.
- **Fast Boot**: The library loads and initializes quickly, improving the overall startup speed of applications.
- **Low Size Deployment:** With its small code and resource footprint, ThorVG is well-suited for embedded systems, IoT devices, and network-constrained environments.

### Broad Portability
ThorVG is based on the **C++** standard and provides consistent functionality across various platforms through an abstraction layer that minimizes dependence on specific operating systems or hardware. <br />

- **Extensive Platform Support**: ThorVG supports web platforms, desktop operating systems such as Windows, macOS, and Linux, mobile platforms including Android and iOS, as well as embedded systems like Tizen and RTOS-based environments.
- **Microcontroller Support**: ThorVG has been shown to run on microcontrollers like the ESP32, demonstrating its efficiency even within environments with highly limited memory and storage.
- **Headless Rendering Support**: ThorVG can perform rendering without a display server, enabling use cases such as server-side graphics processing or offline rendering tools.

If your program includes the main renderer, you can seamlessly utilize ThorVG APIs by transitioning drawing contexts between the main renderer and ThorVG. Throughout these API calls, ThorVG effectively serializes drawing commands among volatile paint nodes. Subsequently, it undertakes synchronous or asynchronous rendering via its render-backend engines. Additionally, ThorVG is adept at handling vector images, including formats like SVG and Lottie, and it remains adaptable for accommodating additional popular formats as needed. In the rendering process, the library may generate intermediate frame buffers for scene compositing, though only when essential. The accompanying diagram provides a concise overview of how to effectively incorporate ThorVG within your system.<br />

<p align="center">
  <img width="900" height="auto" src="https://github.com/thorvg/thorvg.site/blob/main/readme/example_flow.png">
</p>

### CPU Rasterization
ThorVG is optimized for CPU-based rasterization, with a strong focus on vector rendering in environments where GPU resources are limited, unavailable, or intentionally avoided. In representative CPU benchmarks, ThorVG delivers **2.09× the performance** of Skia (geometric mean) across common vector rendering workloads. The advantage is particularly pronounced in geometry-heavy scenarios involving rectangles, strokes, transformations, and circles, with performance gains of up to 6.59×.

#### SIMD Acceleration

ThorVG provides native SIMD acceleration through **AVX2 (x86/x64)** and **NEON (ARM)**, further enhancing CPU rasterization performance across supported architectures. These optimizations accelerate key rendering operations, delivering an average performance improvement of approximately **30%** across a diverse set of rendering benchmarks. SIMD acceleration is integrated directly into ThorVG's software rendering pipeline, with scalar fallbacks ensuring compatibility across platforms without SIMD support.

#### Performance Overview
<p align="center">
  <img width="1900" height="auto" alt="image" src="https://github.com/thorvg/thorvg.site/blob/main/readme/example_performance.png">
</p>

#### Test Conditions
- Tested with 5k semi-transparent primitives, including shapes, strokes, and images, using alpha blending.
- Image filtering was performed using bilinear interpolation.
- Test Platform: Apple M2 Pro (macOS 26)
- Render size: 2560 × 1440 (2K) for each test case
- Versions: ThorVG v1.2, Skia v148

<p align="center">
  <img width="800" height="auto" src="https://github.com/thorvg/thorvg.site/blob/main/readme/example_stress.png">
</p>

### Threading
ThorVG incorporates a threading mechanism designed to seamlessly retrieve upcoming scenes without unnecessary delays. It utilizes a finely-tuned task scheduler based on thread pools to handle a variety of tasks, including encoding, decoding, updating, and rendering. This architecture ensures efficient use of multi-core processing.<br />
<br />
The task scheduler is carefully designed to abstract complexity, simplify integration, and enhance user convenience. Its use is optional, allowing users to adopt it based on their specific needs.<br />

<p align="center">
  <img width="900" height="auto" src="https://github.com/thorvg/thorvg.site/blob/main/readme/example_thread.png">
</p>

### Smart Rendering
ThorVG supports smart partial rendering, which enables more efficient rendering workflows by updating only the portions of a vector scene that have changed. By internally tracking modified regions, it minimizes unnecessary redraws and optimizes overall performance. This feature provides significant benefits in scenarios such as UI rendering, design tools, or applications where large parts of the scene remain static and only small elements update between frames. In such cases, avoiding full-scene rendering can greatly reduce computational workload and improve energy efficiency—making it particularly valuable on mobile and embedded systems.<br/>
<br/>
The following figure illustrates the geometry changes and highlights the minimal redraw region (outlined in red) that needs to be updated. Only the modified area between the previous and current frames is selectively redrawn, significantly improving performance.</br>

<p align="center">
  <img width="700" height="auto" src="https://github.com/thorvg/thorvg.site/blob/main/readme/example_partial.png">
</p>

Please note that in highly dynamic content—such as fast-paced games or full-screen animations where nearly all objects change every frame—partial rendering provides little to no benefit and may even introduce minor overhead. In these scenarios, full-scene rendering is typically the better choice. For a practical showcase, visit [this page](https://thorvg.github.io/thorvg.demo.partial-render/) demonstrating a performance comparison of partial rendering using ThorVG's software renderer.<br />

### Render Backends
Today, ThorVG provides its own implementation of multiple rendering backends, allowing you to choose the one that best suits your application and target platform.
<br/>

- CPU/SIMD (Software)
- OpenGL/ES
- WebGL
- WebGPU

#### High-Performance GPU Rendering

ThorVG is optimized for GPU-accelerated vector rendering through its OpenGL backend, with a strong focus on efficient rendering across diverse graphics workloads. In representative OpenGL benchmarks, ThorVG delivers 1.68× the performance of Skia (geometric mean) across common vector rendering workloads. The advantage is particularly pronounced in rectangle rendering, gradient fills, strokes, and image rendering, with **speedups of up to 1.58×**.

<p align="center">
  <img width="1900" height="auto" alt="image" src="https://github.com/thorvg/thorvg.site/blob/main/readme/example_gpu_performance.png">
</p>

> [!NOTE]
> Benchmark results were obtained using [ThorVG's benchmark application](https://github.com/thorvg/thorvg.benchmark) on Apple M2. Actual performance may vary depending on the hardware, operating system, graphics driver, and rendering workload.

#### Next-Generation WebGPU Rendering

ThorVG is particularly ahead of the curve in the web ecosystem. WebGPU introduces a next-generation graphics API comparable to Vulkan, providing low-overhead GPU access and modern graphics capabilities. This enables more aggressive optimization strategies while preserving feature parity with other ThorVG backends. All vector rendering features are fully supported on the WebGPU backend, ensuring a consistent rendering experience across platforms.

By abstracting native graphics APIs such as Metal, Vulkan, and DirectX through WebGPU, ThorVG provides a single rendering interface that seamlessly scales across desktop, mobile, and web environments. This architecture allows applications to benefit from modern GPU capabilities without requiring platform-specific rendering code.

<p align="center">
  <img width="700" height="auto" src="https://github.com/thorvg/thorvg.site/blob/main/readme/example_webgpu.png">
</p>

### Supported Platforms
ThorVG is designed to be portable across a wide range of devices, including small IoT devices, embedded systems, mobile platforms, game consoles, desktop environments, and the web. It is actively under development, with continuous efforts to expand support for essential platforms as needed. Currently, the major supported platforms include:<br />

<p align="center">
  <img width="650" height="auto" src="https://github.com/thorvg/thorvg.site/blob/main/readme/example_platforms.png">
</p>

</br>

## Contents
- [ThorVG](#thorvg)
  - [Installation](#installation)
    - [Build and Install](#build-and-install)
    - [Build Options](#build-options)
    - [Build Optimization](#build-optimization)
    - [Build with Visual Studio](#build-with-visual-studio)
    - [Build with Xcode](#build-with-xcode)
  - [Quick Start](#quick-start)
  - [SVG](#svg)
  - [Lottie](#lottie)
  - [In Practice](#in-practice)
  - [ThorVG Demo](#thorvg-demo)
  - [Examples](#examples)
    - [C++ Examples](#c-examples)
    - [Playground](#playground)
  - [Tools](#tools)
    - [ThorVG View](#thorvg-view)
    - [VS Code LiveView](#vs-code-liveview)
    - [CLI Tools](#cli-tools)
  - [Related Projects](#related-projects)
  - [API Bindings](#api-bindings)
  - [Documentation](#documentation)
  - [Dependencies](#dependencies)
  - [Contributors](#contributors)
  - [Partners](#partners)
  - [Sponsors](#sponsors)
  - [Communication](#communication)

[](#contents)

<br />

## Installation
If your system already provides a suitable ThorVG package, you can skip the manual build.

### Build and Install
Install [Meson](https://mesonbuild.com/Getting-meson.html) and [Ninja](https://ninja-build.org/), then run these commands from the ThorVG root directory.

```sh
meson setup builddir
ninja -C builddir
```

The library is built in `builddir/src`. To install the library and headers, run `ninja -C builddir install`.

### Build Options
Pass `-Doption=value` to `meson setup`. For an existing build, use `meson configure builddir -Doption=value` and rebuild with `ninja -C builddir`. Run `meson configure builddir` to inspect the current settings.

List options accept comma-separated values. Each list replaces the default selection. For example, `-Dloaders=svg,lottie,ttf,png` adds PNG to the default loaders.

| ThorVG option | Default | Description |
| --- | --- | --- |
| `engines` | `cpu` | Select the CPU rasterizer (`cpu`), OpenGL (`gl`), WebGPU (`wg`), or `all`. |
| `loaders` | `svg,lottie,ttf` | Select `svg`, `png`, `jpg`, `lottie`, `ttf`, `otf`, `webp`, `gif`, or `all`. |
| `savers` | None | Enable `gif`, `png`, or `all` for image export. |
| `bindings` | None | Set `capi` to build the C API. |
| `partial` | `true` | Enable partial rendering to redraw changed regions. |
| `threads` | `true` | Build the task scheduler. Set the worker count at runtime with `tvg::Initializer::init()`. |
| `simd` | `true` | Enable CPU vectorization where supported, including AVX2 on x86 and NEON on ARM. |
| `extra` | `openmp` | Select `openmp`, `lottie_exp` for [Lottie expressions](#expressions), or `all` for both. Add `opengl_es` explicitly to use OpenGL ES with `gl`. |
| `file` | `true` | Enable file I/O. Disable it when loading assets from memory only. |
| `static` | `false` | Use bundled implementations for the selected PNG, JPEG, and WebP loaders. |
| `allocator` | `false` | Route global memory allocation through the [ThorVG allocator](src/common/tvgAllocator.h). Leave disabled if the host defines its own operators. |
| `log` | `false` | Enable diagnostic logging. |
| `tests` | `false` | Build the unit tests. Run them with `meson test -C builddir`. |

See [Dependencies](#dependencies) for the libraries required by each feature. To build without OpenMP, use `-Dextra=` or list only the other features you need.

### Build Optimization
Use [Meson’s built-in options](https://mesonbuild.com/Builtin-options.html) to tune the build for your application.

| Meson option | Default | How to tune it |
| --- | --- | --- |
| `buildtype` | `debugoptimized` | Use `--buildtype=release` for an optimized build without debug information. |
| `b_lto` | `false` | Use `-Db_lto=true` to enable link-time optimization (LTO) across source files. This can reduce binary size and improve performance, but increases link time. |
| `debug` | `true` | Use `-Ddebug=false` to omit debug information while choosing the optimization level separately. |
| `strip` | `false` | Use `-Dstrip=true` to strip symbols from installed binaries. |

### Build with Visual Studio
If you want to create Visual Studio project files, use the command `--backend=vs`. The resulting solution file `thorvg.sln` will be located in the build folder.
```
meson setup builddir --backend=vs
```

### Build with Xcode
If you want to create Xcode project files, use the command `--backend=xcode`. The resulting solution file `thorvg.xcodeproj` will be located in the build folder.
```
meson setup builddir --backend=xcode
```

<br />

## Quick Start
ThorVG renders vector shapes to a given canvas buffer. The following is a quick start to show you how to use the essential APIs.

First, you should initialize the ThorVG engine:

```cpp
tvg::Initializer::init(4);   //4 threads
```

Then it would be best if you prepared an empty canvas for drawing on it:

```cpp
static uint32_t buffer[WIDTH * HEIGHT];                                   //canvas target buffer

auto canvas = tvg::SwCanvas::gen();                                       //generate a canvas
canvas->target(buffer, WIDTH, WIDTH, HEIGHT, tvg::ColorSpace::ARGB8888);  //buffer, stride, w, h, Colorspace
```

Next you can draw multiple shapes on the canvas:

```cpp
auto rect = tvg::Shape::gen();               //generate a shape
rect->appendRect(50, 50, 200, 200, 20, 20);  //define it as a rounded rectangle (x, y, w, h, rx, ry)
rect->fill(100, 100, 100);                   //set its color (r, g, b)
canvas->add(rect);                           //add the rectangle to the canvas

auto circle = tvg::Shape::gen();             //generate a shape
circle->appendCircle(400, 400, 100, 100);    //define it as a circle (cx, cy, rx, ry)

auto fill = tvg::RadialGradient::gen();      //generate a radial gradient
fill->radial(400, 400, 150, 400, 400, 0);    //set the radial gradient geometry info (cx, cy, radius, fx, fy, fr)

tvg::Fill::ColorStop colorStops[2];          //gradient colors
colorStops[0] = {0.0, 255, 255, 255, 255};   //1st color values (offset, r, g, b, a)
colorStops[1] = {1.0, 0, 0, 0, 255};         //2nd color values (offset, r, g, b, a)
fill->colorStops(colorStops, 2);             //set the gradient colors info

circle->fill(fill);                          //set the circle fill
canvas->add(circle);                         //add the circle to the canvas

```

This code generates the following result:

<p align="center">
  <img width="416" height="auto" src="https://github.com/thorvg/thorvg.site/blob/main/readme/example_shapes.png">
</p>

You can also draw you own shapes and use dashed stroking:

```cpp
auto path = tvg::Shape::gen();               //generate a path
path->moveTo(199, 34);                       //set sequential path coordinates
path->lineTo(253, 143);
path->lineTo(374, 160);
path->lineTo(287, 244);
path->lineTo(307, 365);
path->lineTo(199, 309);
path->lineTo(97, 365);
path->lineTo(112, 245);
path->lineTo(26, 161);
path->lineTo(146, 143);
path->close();

path->fill(150, 150, 255);                   //path color

path->strokeWidth(3);                        //stroke width
path->strokeFill(0, 0, 255);                 //stroke color
path->strokeJoin(tvg::StrokeJoin::Round);    //stroke join style
path->strokeCap(tvg::StrokeCap::Round);      //stroke cap style

float pattern[2] = {10, 10};                 //stroke dash pattern (line, gap)
path->strokeDash(pattern, 2);                //set the stroke pattern

canvas->add(path);                           //add the path to the canvas

```

The code generates the following result:

<p align="center">
  <img width="300" height="auto" src="https://github.com/thorvg/thorvg.site/blob/main/readme/example_path.png">
</p>

Now begin rendering & finish it at a particular time:

```cpp
canvas->draw();
canvas->sync();
```

Then you can acquire the rendered image from the buffer memory.

Lastly, terminate the engine after its usage:

```cpp
tvg::Initializer::term();
```

<br />

## SVG

ThorVG facilitates [SVG Tiny Specification](https://www.w3.org/TR/SVGTiny12/) rendering via its dedicated SVG interpreter. Adhering to the SVG Tiny Specification, the implementation maintains a lightweight profile, rendering it particularly advantageous for embedded systems. While ThorVG comprehensively adheres to [most of the SVG Tiny specs](https://github.com/thorvg/thorvg/wiki/SVG-Support), certain features remain unsupported within the current framework. These include:</br>

 - Animation 
 - Interactivity
 - Multimedia

The figure below highlights ThorVG's SVG rendering capabilities:

<p align="center">
  <img width="780" height="auto" src="https://github.com/thorvg/thorvg.site/blob/main/readme/example_svg.jpg">
</p>

The following code snippet shows how to draw SVG image using ThorVG:

```cpp
auto picture = tvg::Picture::gen();         //generate a picture
picture->load("tiger.svg");                 //load a SVG file
canvas->add(picture);                       //add the picture to the canvas
```

The result is:

<p align="center">
  <img width="300" height="auto" src="https://github.com/thorvg/thorvg.site/blob/main/readme/example_tiger.png">
</p>

<br />

## Lottie

ThorVG supports a wide range of [Lottie animation features](https://github.com/thorvg/thorvg/wiki/Lottie-Support). Lottie is an industry-standard, JSON-based vector animation format that enables animations to be distributed seamlessly across platforms, much like static assets. Lottie files are compact, compatible with a wide range of devices, and can be scaled without pixelation. The format also makes it easy to create, edit, test, collaborate on, and distribute animations. For more information, visit the [Lottie Animation Community](https://lottie.github.io/) website.

<p align="center">
  <img width="600" height="auto" src="https://github.com/thorvg/thorvg.site/blob/main/readme/example_lottie.gif">
</p>

Please check out the [ThorVG Test](https://thorvg-perf-test.vercel.app/) to explore the performance of various Lottie animations powered by ThorVG. For frontend developement, you can also install [ThorVG Lottie Player npm package](https://www.npmjs.com/package/@thorvg/lottie-player).

### Basic Usage
Lottie is enabled by default. For a compact player, select only the Lottie loader and add any image or font [loaders](#build-options) your animations require.

```sh
meson setup builddir -Dloaders=lottie
```

Use `all` to include every standard loader.

```sh
meson setup builddir -Dloaders=all
```

The following example demonstrates how to play a Lottie animation with ThorVG:

```cpp
auto animation = tvg::Animation::gen();     //generate an animation
auto picture = animation->picture();        //acquire a picture which associated with the animation.
picture->load("lottie.json");               //load a Lottie file
auto duration = animation->duration();      //figure out the animation duration time in seconds.
canvas->add(picture);                       //add the picture to the canvas
```
First, create an animation and retrieve its associated picture. Load the Lottie file (lottie.json) into the picture, and then add the picture to the canvas. Use the animation object to control the frames during playback. You can also retrieve the animation duration when implementing the playback loop.
```cpp
animation->frame(animation->totalFrame() * progress);  //Set a current animation frame to display
```
The progress variable represents the animation position, ranging from 0 to 1 over its total duration. Adjust it to display the animation at the desired position, and then update the canvas to redraw the corresponding frame.

### Expressions

ThorVG supports Lottie Expressions, enabling small JavaScript snippets to dynamically control animated properties. This unlocks advanced capabilities such as interactivity, dynamic theming, and context-aware animation behavior. However, expressions are not currently part of the official Lottie specification and may increase binary size or affect performance, especially on resource-constrained devices. To enable expressions while keeping OpenMP, include both in the `extra` option.

```sh
meson setup builddir -Dloaders=lottie -Dextra=openmp,lottie_exp
```

<p align="center">
  <img width="700" height="auto" src="https://github.com/thorvg/thorvg.site/blob/main/readme/example_expressions.gif">
</p>

<br />

## In Practice

### Blender
[Blender](https://www.blender.org/) is an open-source 3D creation suite that integrates ThorVG to import and render SVG assets in its user interface.

<p align="center">
  <img width="700" height="auto" src="https://github.com/thorvg/thorvg.site/blob/main/readme/example_blender.png">
</p>

### Camtasia
[Camtasia](https://www.techsmith.com/camtasia/) adopted ThorVG for Lottie rendering, enabling customizable animations and dynamic color adjustments.

<p align="center">
  <img width="700" height="auto" src="https://github.com/thorvg/thorvg.site/blob/main/readme/example_camtasia.png">
</p>

### Canva iOS
[Canva](https://www.canva.com) adopted ThorVG for Lottie rendering on iOS, delivering up to 80% faster rendering and 70% lower peak memory usage.

<p align="center">
  <img width="700" height="auto" src="https://github.com/thorvg/thorvg.site/blob/main/readme/example_canvaios.png">
</p>

### Espressif
[Espressif Systems](https://www.espressif.com/en) provides ThorVG as an official ESP-IDF component for ESP32 and ESP32-P4 vector graphics.

<p align="center">
  <img width="700" height="auto" src="https://github.com/thorvg/thorvg.site/blob/main/readme/example_espressif.png">
</p>

### Godot
[Godot](https://www.godotengine.org) integrates ThorVG to enable high-quality vector-based UI and assets in its open-source game engine.

<p align="center">
  <img width="700" height="auto" src="https://github.com/thorvg/thorvg.site/blob/main/readme/example_godot.png">
</p>

### Lottie Creator
[Lottie Creator](https://creator.lottiefiles.com/) leverages ThorVG to power its Canvas engine with fast, scalable vector rendering for interactive animations.

<p align="center">
  <img width="700" height="auto" src="https://github.com/thorvg/thorvg.site/blob/main/readme/example_creator.png">
</p>

### LVGL
[LVGL](https://lvgl.io/) is an open-source graphics library leveraging ThorVG as its vector drawing primitives library for embedded systems.

<p align="center">
  <img width="700" height="auto" src="https://github.com/thorvg/thorvg.site/blob/main/readme/example_lvgl.png">
</p>

### Tizen
[Tizen](https://www.tizen.org), an open-source platform integrating ThorVG as its vector graphics backend for rendering primitives, SVG, and Lottie animations.

<p align="center">
  <img width="700" height="auto" src="https://github.com/thorvg/thorvg.site/blob/main/readme/example_tizen.png">
</p>

Discover more projects in our [Showcase](https://www.thorvg.org/showcase). Using ThorVG in your project? Feel free to contact us at thorvg@thorvg.org to get featured!

<br />

## ThorVG Demo
### Thor Janitor
[Thor Janitor](https://github.com/thorvg/thorvg.janitor), an interactive demo game fully rendered using ThorVG. It renders tens of thousands of objects in real-time with effects like DropShadow and Blur, running stably at 120+ FPS! [Give it a try!](https://thorvg-janitor.vercel.app/)

<p align="center">
  <img width="700" height="auto" src="https://github.com/user-attachments/assets/8a4bd16a-bb72-4b41-b007-eadc2220d1eb"/>
</p>

### Thor Note
[Thor Note](https://github.com/thorvg/thorvg.note) is is a native text editor powered by ThorVG. It puts ThorVG’s text rendering to work in an everyday editing workflow, keeping text crisp and readable as you type. See it in action with live Markdown styling, animated emoji, and instant layout and theme switching. [Give it a try!](https://thorvg.github.io/thorvg.note/)

<p align="center">
  <img width="700" height="auto" alt="thorvg-demo-smooth" src="https://github.com/thorvg/thorvg.site/blob/main/readme/example_thornote.gif" />
</p>

### Thor Pirates
Check out [Thor Pirates](https://github.com/thorvg/thorvg.demo.pirates). Every visual is rendered as real-time vector graphics, featuring physics-based cannon battles, dynamic water, ship debris, and interactive environmental effects. The entire game was built with AI-generated code using [Codex](https://chatgpt.com/codex/?utm_source=google&utm_medium=paid_search&c_id=24184441561&c_agid=203310201807&c_crid=822144559839&c_kwid=kwd-111182835&c_ims=&c_pms=9197166&c_nw=g&c_dvc=c&gad_source=1&gad_campaignid=24184441561&gbraid=0AAAAA-I0E5f01DRDjTP8rQ_p9rY5vklen&gclid=Cj0KCQjw5bjVBhCiARIsAJzMVnQf5XBIme-UebEIZUoYXOpv0NfPBbLdpAymExeO3H3gMSpog_nohNYaAl4sEALw_wcB), showcasing how naturally ThorVG’s retained structural APIs work with AI. [Give it a try!](https://thorvg-pirates.vercel.app/)

<p align="center">
  <img width="700" height="auto" alt="thorvg" src="https://github.com/user-attachments/assets/cda8e26e-acbc-44fb-9b16-4c50b3b991f6" />
</p>

### Thor UI
A lightweight UI toolkit tech demo powered entirely by ThorVG, featuring scalable UI components, GPU-accelerated rendering, and smooth animations. Thor UI demonstrates responsive, high-performance interfaces for embedded, desktop, and web applications with minimal overhead. [Give it a try!](https://thorvg.github.io/thorvg.demo.ui/)

<p align="center">
  <img width="700" height="auto" alt="thorvg-demo-smooth" src="https://github.com/user-attachments/assets/f2fdc242-4c4b-4301-a3bc-3157a51cafc8" />
</p>

### Thor FX
Check out [Thor FX](https://github.com/thorvg/thorvg.demo.fx). A collection of real-time visual effects powered entirely by ThorVG. Thor FX uses 2D vector shapes and procedural animation to bring flames, fireworks, lightning, and flowing water to life, with blur and glow adding depth to the scenes.

<p align="center">
  <img width="700" alt="Thor VFX real-time vector effects demo" src="https://raw.githubusercontent.com/thorvg/thorvg.site/main/readme/example_vfx.gif" />
</p>

<br />

## Examples

### C++ Examples
A wide range of native sample codes is available in the [thorvg.example](https://github.com/thorvg/thorvg.example) repository to help you understand and work with the ThorVG C++ APIs.

### Playground
The [ThorVG Playground](https://www.thorvg.org/playground) is an interactive web-based environment where you can explore various graphic features and instantly see the results in real time.

<br />

## Tools
### ThorVG View

[ThorVG view](https://thorvg.github.io/thorvg.view/) is an interactive web tool for testing and validating vector and motion graphics assets with ThorVG. It provides a quick way to verify how standard formats such as SVG and Lottie are parsed, rendered, and animated by the engine. <br />
<br />
Powered by ThorVG WebAssembly, assets are rendered directly in the browser with no server-side processing, making it useful for compatibility testing, visual inspection, debugging, and experimenting with asset behavior in real time.
</br>

<p align="center">
  <img width="1000" height="auto" src="https://github.com/thorvg/thorvg.site/blob/main/readme/example_thorvgview.gif"/>
</p>

### VS Code LiveView
A [Visual Studio Code extension](https://marketplace.visualstudio.com/items?itemName=thorvg.thorvg-liveview) that integrates ThorVG View for previewing Lottie animations and SVG files directly inside the editor.
</br>

<p align="center">
  <img width="1000" height="auto" src="https://github.com/thorvg/thorvg.site/blob/main/readme/example_vscode.gif"/>
</p>

### CLI Tools
[CLI Tools](https://github.com/thorvg/thorvg.cli-tools/) provides lightweight command-line tools, including **svg2png** for converting SVG files to PNG images and **lottie2gif** for converting Lottie animations to animated GIFs.

<br />

## Related Projects
ThorVG is designed to be portable and extensible across various platforms. The following projects integrate ThorVG into specific environments or tools: </br >

* [ThorVG Android](https://github.com/thorvg/thorvg.android) – Kotlin-based ThorVG support for Android.
* [ThorVG Flutter](https://github.com/thorvg/thorvg.flutter) - A Flutter plugin for using ThorVG on Android and iOS.
* [ThorVG Swift](https://github.com/thorvg/thorvg.swift) - Swift bindings for rendering vector graphics with ThorVG.
* [ThorVG Toolkit](https://github.com/thorvg/thorvg.toolkit) - A lightweight toolkit for ThorVG app development.
* [ThorVG Unity](https://github.com/thorvg/thorvg.unity) – ThorVG integration for Unity using C#.
* [ThorVG Web](https://github.com/thorvg/thorvg.web) - WebAssembly-based integration of ThorVG for web apps.

<br />

## API Bindings
Our main development APIs are written in C++, but ThorVG also provides API bindings for C.

To enable CAPI binding, you need to activate this feature in the build options:
```
meson setup builddir -Dbindings="capi"
```

<br />

## Documentation
The ThorVG API documentation is available at [thorvg.org/apis](https://www.thorvg.org/apis), and can also be found directly in this repository via the [C++ API](https://github.com/thorvg/thorvg/blob/main/inc/thorvg.h) and [C API](https://github.com/thorvg/thorvg/blob/main/src/bindings/capi/thorvg_capi.h). 

For comprehensive and well-structured technical information, please visit the [DeepWiki](https://deepwiki.com/thorvg/thorvg), which offers in-depth guidance on ThorVG's architecture, features, and usage.

<br />

## Dependencies
ThorVG provides flexible image loading capabilities, supporting both static and external loaders. This design ensures that even in environments lacking external libraries, users can rely on built-in static loaders for core functionality. At its core, the ThorVG library is fully self-contained and operates without mandatory external dependencies. However, several optional feature extensions are available, each with its own set of dependencies.

The following outlines the dependencies for these optional features:

* **CPU**: [OpenMP 2.0](https://www.openmp.org/) (optional)
* **GL/WebGL**: [OpenGL 3.3](https://www.khronos.org/opengl/), [OpenGL ES 3.0](https://www.khronos.org/opengles/), or a browser with [WebGL2](https://www.khronos.org/webgl/) support.
* **WebGPU**: [wgpu-native v29.0.1.1](https://github.com/gfx-rs/wgpu-native) or a browser with [WebGPU](https://www.w3.org/TR/webgpu/) support.
* **PNG** (external): [libpng](https://github.com/pnggroup/libpng)
* **JPEG** (external): [libjpeg-turbo](https://github.com/libjpeg-turbo/libjpeg-turbo)
* **WebP** (external): [libwebp](https://developers.google.com/speed/webp/download)

<br />

## Contributors
ThorVG stands as a purely open-source initiative. We are grateful to the individuals, organizations, and companies that have contributed to the development of the ThorVG project. The dedicated efforts of the individuals and entities listed below have enabled ThorVG to reach its current state.

* [Individuals](https://github.com/thorvg/thorvg/blob/main/CONTRIBUTORS.md)
* [Canva Pty Ltd](https://www.canva.com/)
* [Godot](https://godotengine.org/)
* [LVGL](https://lvgl.io/)

<br />

## Partners
Corporate partners collaborate with ThorVG through development, integration, and strategic initiatives that help advance the project.
<br />
<p align="center", href="https://www.lottiefiles.com">
  <a href="https://www.lottiefiles.com">
  <img width="250" height="auto" src="https://github.com/thorvg/thorvg.site/blob/main/readme/partner_lottiefiles.jpg"  alt="LottieFiles">
  </a>
</p>
We also recognize previous partners whose contributions have played an important role in ThorVG’s growth.
<br />
<br />
<p align="center", href="https://wwww.samsung.com">
  <a href="https://www.samsung.com">
  <img width="180" height="auto" src="https://github.com/thorvg/thorvg.site/blob/main/readme/partner_samsung.jpg"  alt="Samsung">
  </a>
</p>

Interested in partnering with ThorVG? We welcome opportunities for commercial integration, technical collaboration, and custom development. For technical assistance or business inquiries, feel free to reach out at **thorvg@thorvg.org**.

<br />

## Sponsors
We sincerely thank all organizations that have supported ThorVG throughout its journey. Their generous contributions have played an important role in shaping ThorVG into a high-performance, accessible graphics engine built for real-world production.
<br/>
<br/>
<p align="center">
  <a href="https://www.lottiefiles.com"><img width="225" height="auto" src="https://github.com/thorvg/thorvg.site/blob/main/readme/partner_lottiefiles.jpg"  alt="LottieFiles"></a>
  <a href="https://paragraphic.design/"><img width="225" height="auto" src="https://github.com/thorvg/thorvg.site/blob/main/readme/sponsor_paragraphic.png"  alt="Paragraphic"></a>
</p>
<br/>
ThorVG is committed to remaining open, accessible, and community-driven. Sponsorship plays a vital role in sustaining its long-term development, accelerating technical innovation, and expanding its ecosystem. All sponsorship funds are managed transparently and dedicated to advancing the project. Your support is always welcome and greatly appreciated through any of the following channels:
<br/>
<br/>

* [GitHub Sponsors](https://github.com/sponsors/thorvg)
* [Open Collective](https://opencollective.com/thorvg)
* [Contact us](https://www.thorvg.org/contact-us)

<br />

## Communication
For real-time conversations and discussions, join us on [Discord](https://discord.gg/n25xj6J6HM)
