# Phase 2 — the OBS engine on Android

Phase 1 built our own small renderer: an EGL context, a GLES shader translator, a test
pattern, and a JNI surface. It proved the device, the shader path and the surface
handling. It is *not* OBS.

Phase 2 swaps the engine: the same preview window becomes a `libobs` canvas, driven by
real OBS sources, scenes and encoders. The work is in two halves.

```
  Phase 1 (shipped)                Phase 2 (now)
  ┌───────────────────────┐        ┌───────────────────────────────┐
  │ MainActivity.kt       │        │ MainActivity.kt               │
  │   ↓ JNI               │        │   ↓ JNI                       │
  │ jni-bridge.cpp        │        │ jni-bridge.cpp                │
  │   ↓                   │        │   ↓ obs_* calls               │
  │ mobile-display.c      │        │ libobs 33.0.3                 │
  │   ↓ gfx/gles-renderer │        │   ↓ device-exports.h          │
  │ EGL window surface    │        │ libobs-gles  (new, ours)      │
  └───────────────────────┘        │   ↓ EGL + GLES3               │
                                   │ phone GPU                     │
                                   └───────────────────────────────┘
```

libobs does not link a graphics backend: `gs_create()` `dlopen()`s a module and resolves
about a hundred C symbols from `<graphics/device-exports.h>`. So `libobs-gles` is a shared
library that only includes libobs headers, exactly like `libobs-opengl` on desktop.

## Milestones

| # | Milestone | Proves | Status |
|---|-----------|--------|--------|
| 1 | Device loads, clears, reads back | libobs can `dlopen` our backend, create an EGL/GLES3 device, render into a texture and stage the pixels | **done, host-verified** |
| 2 | Textures + shaders + effects | an `.effect` file compiles to GLSL ES and a textured quad draws | **done, host-verified** |
| 3 | Vertex/index buffers + draw | the test pattern is drawn through `gs_draw`, not a hand-rolled renderer | |
| 4 | Native window swapchain | `obs_display` presents on an Android `Surface` and survives rotation | |
| 5 | Camera + audio capture | `android_camera` and `android_audio` sources feed frames | |
| 6 | MediaCodec H.264/HEVC encoder | `obs_encoder` writes an MP4 with `obs_output` | |
| 7 | Record and stream | the phone records a file and pushes RTMP | |

Each milestone is device-verifiable. Phase 2 ends when milestone 7 works on the Redmi Pad
SE. The Samsung J7 Prime is **deferred** (see
[`device-test-report.md`](device-test-report.md)); it stays in the support matrix as the
32-bit low-end reference but does not gate the phase, so an untested phone cannot hold the
release hostage.

## Milestone 1: what is verified

`tools/libobs-host/test-gles.c` links the real `libobs`, calls `gs_create()` on the built
module, creates a 64×64 RGBA render target, clears it twice with different colours, stages
it and reads the pixels back:

```
$ cmake -S tools/libobs-host -B build-libobs \
    -DSIMDe_INCLUDE_DIR=$PWD/third_party/simde \
    -DUthash_INCLUDE_DIR=$PWD/third_party/uthash/src
$ cmake --build build-libobs --target test-gles
$ ctest --test-dir build-libobs --output-on-failure

info: libobs-gles: EGL 1.5
info: libobs-gles: OpenGL ES 3.2 Mesa 26.3.1 | AMD Radeon Vega 8
device: OpenGL ES
driver: OpenGL ES 3.2 Mesa 26.3.1
libobs-gles: offscreen render + readback OK
```

That path is deliberately the same on desktop and phone: EGL 1.5 on the host, EGL from
the NDK on Android, pbuffer when the display offers one and FBO-only when it does not
(surfaceless Mesa).

### Implemented in `graphics/obs-gles/`

- EGL display/context (default display, surfaceless fallback), device lifecycle.
- Draw state: viewport, scissor, cull, blend (incl. separate + op), depth/stencil funcs,
  colour mask, ortho/frustum matrices and the projection stack.
- 2D textures: RGBA8, R8/A8, RGBA16F/32F render targets, map/unmap, FBO render targets.
- Stage surfaces: PBO readback, the path a screenshot or a recorder uses.
- Samplers, z-stencils, vertex/index buffers (interleaved, flush, direct flush).
- Honest refusals: BGRA/BGRX upload, cube/volume textures, GPU timers and
  dmabuf/pixmap import log what is missing instead of silently returning garbage.

## Milestone 2: what is verified

`tools/libobs-host/test-effect.c` builds a self-contained OBS effect (the same
`uniform texture2d` / `image.Sample` / `technique Draw` syntax shipped effects use),
uploads a 2×2 texture with four distinct corners, draws a full-target quad and stages the
result. `test-effects.c` then compiles the effects that actually ship inside libobs
(`default.effect`, `default_rect.effect`, `area.effect`, `bicubic_scale.effect`,
`bilinear_lowres_scale.effect`), which exercises includes, helper functions, sampler
states, `ddx`/`ddy`, `texture_rect` and multiple techniques per file:

```
$ cmake --build build-libobs --target test-effect test-effects
$ ctest --test-dir build-libobs --output-on-failure

1/3 Test #1: gles_offscreen ...................   Passed
2/3 Test #2: gles_effect ......................   Passed
3/3 Test #3: gles_effects .....................   Passed

$ ./build-libobs/test-effect ./build-libobs/obs-gles/libobs-gles.so
libobs-gles: effect compile + textured quad OK
$ ./build-libobs/test-effects ./build-libobs/obs-gles/libobs-gles.so \
    third_party/obs-studio/libobs/data
libobs-gles: shipped effects compile OK
```

The four corner checks are the point of the draw test: they fail if the parser drops an
attribute, the program fails to link, the uniform is not uploaded, the texture is not
bound, or the draw topology/order is wrong. The shipped-effects test catches parser
regressions on real syntax before a source needs it.

### Implemented in `graphics/obs-gles/`

- `gles-shaderparser.{h,c}`: port of `libobs-opengl/gl-shaderparser` emitting ESSL 3.00
  (`#version 300 es`, precision qualifiers, no `gl_PerVertex` block,
  `sampler2DRect` → `sampler2D`).
- `gles-shader.c`: shader compile/link, parameter and attribute discovery, sampler
  binding, a linked-program cache keyed by the current vertex/pixel shader pair, and
  uniform upload (including textures through `device_load_texture`).
- `device_draw` in `gles-device.c`: view-projection from the matrix stack and the
  projection stack, program lookup/create, interleaved-VBO attribute pointers with
  offsets derived from the buffer layout, topology mapping, `glDrawArrays` /
  `glDrawElements`.

### Deliberately not implemented yet

Cube and volume textures, GPU timers and dmabuf/pixmap import still log a refusal.
Camera capture, encoders and the Android swapchain are milestones 4–6.

## Host build notes

The `libobs` CMakeLists is written to be a subdirectory of obs-studio, so
`tools/libobs-host/` supplies the parent context it expects (version, destinations,
platform flags, core-module list) and nothing else — no UI, no plugins, no ECM.
Two small find modules in `tools/libobs-host/cmake/` provide `X11_XCB` and `XCB` from
pkg-config, because distros ship the libraries but not the CMake packages OBS' bundle
provides.

Dependencies used from the system: FFmpeg 8+, jansson, zlib. Vendored:
`third_party/simde` and `third_party/uthash`. The obs-studio checkout is pinned by
`.gitmodules`.

## Exit gate

Phase 2 is done when, on both target phones:

1. the preview is a `libobs` display with a scene and a camera source,
2. a 30 s recording plays back with correct picture and sound,
3. an RTMP stream reaches a local server with no dropped frames over 5 minutes,
4. rotation, backgrounding and returning do not crash or leak the GL context.
