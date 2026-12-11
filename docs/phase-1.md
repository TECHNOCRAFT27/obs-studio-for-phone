# Phase 1 — Android core (renderer library + capture scaffold)

**Release:** `v0.3.0`, preview APK in `v0.3.1`
**Goal:** turn the Phase 0 proof into the reusable renderer and capture layer the
Android app boots on: an EGL/GLES3 renderer library, a desktop→GLSL ES shader
translator, a display pipeline that owns the native window, and the Camera2 /
AAudio sources behind the `obs_source_info` contract.

> **Build status:** the host half is built and tested in CI (`gfx/`, `core/`,
> `platform/common/`). The Android half now **compiles with NDK r27c for
> `arm64-v8a`** and a debug-signed preview APK is attached to `v0.3.1`; what is
> still missing is the **device run** (Phase 1 gate). Without libobs for the NDK
> ABI the build produces a preview-only `libobsphone.so`; Camera2, AAudio and
> `core/obs-mobile` need libobs and are Phase 2.

## What shipped

| Area | Artifact | Status |
|---|---|---|
| EGL context | `gfx/egl-context.{h,c}` | window + surfaceless/pbuffer, resize, surface re-attach |
| GLES renderer | `gfx/gles-renderer.{h,c}` | NV12 upload with padded strides, BT.709/601 × limited/full, FBO readback, FNV-1a |
| Shader path | `gfx/gles-shader.{h,c}` | desktop GLSL → `#version 300 es` (`varying`/`attribute`/`texture2D`/`gl_FragColor`) |
| Display pipeline | `core/mobile-display.{h,c}` | one object owning EGL + renderer + present/readback |
| YUV conversion | `platform/common/yuv.{h,c}` | Camera2 `YUV_420_888` (planar and semi-planar) → NV12 |
| Camera2 source | `platform/android/capture-camera.c` | `AImageReader` → NV12 → `obs_source_output_video2` |
| Mic source | `platform/android/audio-mic.c` | AAudio low-latency PCM → `obs_source_output_audio` |
| JNI bridge | `platform/android/jni-bridge.cpp` | lifecycle, surface attach/resize/detach, camera surface, pattern smoke test |
| Compose shell | `platform/android/app/` | `SurfaceView` preview + engine thread + permission requests |
| Tests | `tests/host/{gles_shader,renderer_golden,display_pipeline,yuv}.c` | 7/7 green on host |

## Architecture

```
platform/android (NDK only)          portable (host + device)
┌─────────────────────┐              ┌──────────────────────────────┐
│ capture-camera.c    │              │ core/mobile-display          │
│   AImageReader      │              │   ├── gfx/egl-context         │
│   YUV_420_888       │──yuv.c──────▶│   ├── gfx/gles-renderer       │
│ audio-mic.c (AAudio)│              │   │     NV12 → RGB shader    │
│ jni-bridge.cpp      │─────────────▶│   └── present / readback     │
└─────────────────────┘              └──────────────────────────────┘
```

The renderer is **not** a `graphics_t` implementation. libobs still uses its own
GL backend for scene composition; this layer owns the preview surface and the
capture → texture path. Phase 2 replaces it with `libobs-gles` behind the same
`mobile_display_*` calls, so the JNI bridge and Kotlin code do not change.

## Frame hash is a host measurement, not a portable assertion

Phase 0 fixed `0x53314465` for the 640×360 BT.709 limited frame on the development
host (AMD radeonsi). The renderer still produces that number there, and still uses
Phase 0's UV orientation for offscreen readback, so the refactor did not change the
bytes:

- the offscreen FBO keeps Phase 0's UV orientation (`v=0` at the bottom);
- window presentation flips V in the shader (`u_uv_scale.y = -1`), because a decoded
  frame is top-down while GL's framebuffer origin is bottom-left.

The hash is **not** asserted, because the last stage is a GPU YUV→RGB conversion plus
8-bit quantization: llvmpipe in CI produces `0x84450325` for the same frame. Instead
`renderer_golden` checks what every conformant GLES implementation must reproduce —
the eight bar colors within tolerance (which also pins U/V order and limited-range
expansion), BT.601/full-range changing the image, and consecutive frames differing as
the box marches. That is a stronger correctness test than one driver's bytes, and it
still prints the hash so drift on a given machine is visible.

This is why the renderer has two present entry points:
`mobile_renderer_present_offscreen()` and `mobile_renderer_present_surface()`.

## Shader translation scope

`mobile_glsl_to_es()` is a token-aware rewriter, not a compiler. It:

- replaces or inserts `#version 300 es` (idempotent);
- adds `precision highp float/int` unless the source already declares precision;
- maps `attribute` → `in`, `varying` → `in`/`out` by stage, `texture2D` →
  `texture`, and `gl_FragColor` → a declared `out vec4 frag_color`;
- leaves comments untouched.

It does **not** handle OBS `.effect` files, which are HLSL-like (no `#version`,
`sampler2D`/`technique`/`pass` blocks). Those go through
`libobs-gles`'s effect parser in Phase 2; this translator exists for the small
hand-written shaders the mobile preview and future overlays use.

## How to run

```sh
cmake -S . -B build -DOBS_MOBILE_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure

./build/mobile-egl-preview --frames 60
./build/mobile-egl-preview --frames 1 --out build/frame.ppm
```

Tests that need an EGL display exit `77` (CTest "skipped") on machines without
one; every other failure is real.

### On a device

```sh
export ANDROID_NDK_HOME=$HOME/Android/Sdk/ndk/27.2.12479018
# libobs for arm64-v8a must be discoverable first (see docs/obs-internals.md).
cd platform/android
gradle :app:assembleDebug        # or open platform/android in Android Studio
adb install -r app/build/outputs/apk/debug/app-debug.apk
```

The app requests camera/mic permission, attaches a `SurfaceView`, and the
"Test pattern" button renders the deterministic NV12 frame through the same
renderer the host tests exercise.

## Measurements

Development host (x86-64, AMD Radeon Vega 8, Mesa 26.3.1):

| Metric | Result |
|---|---|
| `ctest` | 7/7 passed (`pattern_golden`, `yuv_convert`, `gles_shader`, `renderer_golden`, `display_pipeline`, `egl_preview`, `source_registration`) |
| 640×360, 60 frames end to end | 0.629 s ≈ **10.5 ms/frame** |
| Frame 0 readback hash (radeonsi) | `0x53314465` (host measurement; llvmpipe/CI gives `0x84450325`) |
| Renderer assertions | bar colors ±tolerance, BT.601/full-range change, frame-to-frame motion |
| EGL | 1.5, surfaceless, OpenGL ES 3.2 |
| Shader compile/link | real ES 3.0 shaders compiled and linked in `gles_shader` |
| Android sources | compile for `arm64-v8a` with NDK 27.2.12479018 / API 29, warning-free (`libobsphone.so`, 10 JNI exports) |
| Preview APK | `gradle :app:assembleDebug` → 9.6 MB debug-signed APK, `compileSdk 35`, `minSdk 23`, `arm64-v8a` + `armeabi-v7a` |
| Device run | **Redmi Pad SE, build 0.3.4: bars, moving box and GPU line correct** — see [`device-test-report.md`](device-test-report.md) |

Device numbers (720p30 capture→preview latency, RSS, thermal, camera→packet)
are still owed; they are the first task of the device bring-up.

## What Phase 1 deliberately does **not** do

- `libobs-gles` (`graphics_t` vtable): Phase 2.
- MediaCodec H.264 / HEVC encode, MP4 muxing, RTMP: Phase 2.
- Sensor-orientation rotation, torch, zoom, focus UI: Phase 2.
- iOS/Metal: Phase 3.
- The preview APK is **seen** rendering the right picture (bars, motion, GPU line) on a
  Redmi Pad SE, not measured: colour accuracy is an eye check, not a pixel comparison
  against the reference frame; frame timing, memory and thermal behaviour are uncaptured.
  Rotation broke the picture until 0.3.5 and that fix is not yet device-confirmed.

## Exit gate → Phase 2

1. Host `ctest` green on the tagged commit.
2. `renderer_golden` passes its bar-colour, colour-space and motion assertions on
   both the dev GPU and CI's llvmpipe.
3. `gles_shader` compiles and links on a real GLES driver (host Mesa here,
   device driver on first device build).
4. Android debug APK builds with the NDK and shows the test pattern on screen.
   **Passed** on a Redmi Pad SE with build 0.3.1 (`docs/device-test-report.md`).
5. Camera2 and AAudio sources register and deliver frames/audio on a device.
6. `docs/phase-1.md`, `README.md`, `CHANGELOG.md` and the release notes agree.

Item 4 passed on real hardware on 2026-12-11. Item 5 moved to Phase 2 with the rest of
the engine work, because Camera2 and AAudio are compiled out until libobs for Android
exists.
