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
| 3 | NV12 frame through `gs_draw` | `format_conversion.effect` turns the shared test pattern into RGB, and the read-back pixels match the bars and the moving box | **done, host-verified** |
| 4 | Native window swapchain | `obs_display` presents on an Android `Surface` and survives rotation | **done, host-verified; device report pending** |
| 5 | Camera + audio capture | `android_camera` and `android_mic` sources feed frames, upright after rotation | **done, host-verified; device report pending** |
| 6 | MediaCodec H.264 encoder + MP4 recording | `obs_encoder` writes an MP4 with `obs_output` | **done, build-verified; device report pending** |
| 7 | Record and stream | the phone records a file and pushes RTMP | **done, build-verified; device report pending** |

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
- Honest refusals: cube/volume textures, GPU timers and dmabuf/pixmap import log what is
  missing instead of silently returning garbage.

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

## Milestone 3: what is verified

`tools/libobs-host/test-nv12.c` renders the shared NV12 test pattern exactly the way
`obs-source.c` renders an async video frame. It fills the luma and chroma planes with
`mobile_test_pattern_nv12()` (640×360, BT.709 limited range), uploads them as `GS_R8` and
`GS_R8G8` textures, and draws them through `format_conversion.effect`'s `NV12_Reverse`
technique:

```
gs_texture_create(…, GS_R8,  …)      // Y plane, full height
gs_texture_create(…, GS_R8G8, …)     // interleaved UV plane, half size
gs_load_vertexbuffer(NULL);          // the vertex shader builds the triangle
gs_load_indexbuffer(NULL);           //   from gl_VertexID, so no buffers
gs_draw(GS_TRIS, 0, 3);              // one oversized triangle covers the target
```

The uniforms are the ones libobs sets in `update_async_texrender`: `image`/`image1`, the
frame size, and the colour matrix from `video_format_get_parameters(VIDEO_CS_709,
VIDEO_RANGE_PARTIAL)`. The render target is staged and every pixel is asserted:

- all eight SMPTE bars at two heights (top and bottom of the frame),
- the black box at the vertical centre, and its 16-pixel move between frame 0 and frame 1,
- the white bar above the box, unchanged between frames.

Those checks cannot pass with a wrong UV plane, swapped channels, a missing matrix
uniform, a broken sampler binding or the wrong draw topology. The first run of the test
is also what caught the two shader-parser gaps below, so the test has already earned its
keep.

```
$ ctest --test-dir build-libobs --output-on-failure

1/4 Test #1: gles_offscreen ...................   Passed
2/4 Test #2: gles_effect ......................   Passed
3/4 Test #3: gles_effects .....................   Passed
4/4 Test #4: gles_nv12 ........................   Passed

100% tests passed, 0 tests failed out of 4
```

`test-effects.c` now also compiles `format_conversion.effect`, the largest effect libobs
ships: 22 techniques, an include of `color.effect`, and every YUV and HDR format OBS can
decode (UYVY, I420, NV12, P010, I010, P216, P416, I412, including the PQ and HLG paths).
If that file compiles, the parser is no longer only handling the easy effects.

### Added for milestone 3

- `GS_R8G8` textures in `gles-texture.c` (`GL_RG8`), the format OBS uses for the
  interleaved NV12 chroma plane.
- `device_draw` accepts a draw with no vertex buffer, which is how OBS' conversion
  shaders work: the geometry comes from `gl_VertexID`. Stale attribute arrays from a
  previous draw are cleared first.
- The ESSL emitter gained `obs_sample_2d`/`obs_sample_3d`, because `texture()` in GLSL ES
  3.00 has no LOD-bias parameter and shipped effects call `Sample(sampler, uv, 0)`.
- Integer literals that are operands of float arithmetic are emitted as floats
  (`65535. / 4095` → `65535. / 4095.0`): desktop GLSL converts implicitly, GLSL ES 3.00
  does not. Integer contexts (`int3(…, 0)`, texture indices, bit masks, `u` literals) are
  left untouched.
- A failed shader compile now logs the exact GLSL ES source at debug level, so a driver
  line number can be traced back to what the emitter produced.

### Still not device-verified

Everything above runs on the host's Mesa EGL/GLES. Milestone 4 links the backend into the
Android app and hands it the preview surface; until a phone report exists, milestone 4's
own section states exactly what is and is not claimed.

## Milestone 4: the engine renders through `obs_display`

The engine is no longer a test harness. `mobile_startup()` starts libobs, registers the
async test source and sets up video; the JNI bridge hands the app's `ANativeWindow` to
`obs_display`, and libobs' own video thread renders the source every tick.

```
Kotlin SurfaceView ──surfaceCreated──▶ jni-bridge ──▶ mobile_engine_attach_display
                                                        │ ANativeWindow
                                                        ▼
                                             obs_display_create (gs_init_data.window)
                                                        │
libobs video thread ── render_displays ──▶ gs_load_swapchain ──▶ eglCreateWindowSurface
                                                        │          (context reused)
                                                        ▼
                                              gs_draw conversion ──▶ eglSwapBuffers
```

The important design choice is that the EGL context and config are created once, in
`device_create`, and only the *surface* changes when the phone rotates or the app is
backgrounded. A rotation therefore does not recompile any effect or recreate the device.

### What the `gles_engine` host test proves

`tools/libobs-host/test-engine.c` runs the whole engine: `obs_startup()`,
`obs_add_data_path()`, `obs_reset_video()` with `libobs-gles` (which compiles every core
effect), `obs_source_create()` on the async NV12 source, `obs_display_create()`, then five
frames from the video thread's display loop. There is no camera or window on the host, so
the display gets a pbuffer swapchain; everything around the surface is the code an
Android surface uses.

```
$ ctest --test-dir build-libobs --output-on-failure
1/5 Test #1: gles_offscreen ...................   Passed
2/5 Test #2: gles_effect ......................   Passed
3/5 Test #3: gles_effects .....................   Passed
4/5 Test #4: gles_nv12 ........................   Passed
5/5 Test #5: gles_engine ......................   Passed
```

The first run failed, and the failures were real backend gaps rather than test noise:

- **Effect parameters changed after `gs_technique_begin_pass()` were never uploaded.**
  `obs-source.c` sets the colour matrices *after* beginning the pass, and relies on
  `device_draw()` calling `gs_effect_update_params()` (the GL backend does). Ours did
  not, so the conversion effect received empty uniforms — the log was full of
  `Parameter 'color_vec0' set to invalid size 0`. Fixed in `device_draw`.
- **`device_leave_context()` released the context with `EGL_NO_DISPLAY`.** Mesa rejects
  that with `EGL_BAD_DISPLAY` and leaves the context current on the main thread, so the
  video thread's first `gs_enter_context()` failed with `EGL_BAD_ACCESS` and every GL
  call after it failed. It now releases against the device's display.
- **`GS_BGRA` textures were refused.** `obs_init_textures()` uses a `GS_BGRA` render
  target and stage surfaces for the CPU-conversion path. GLES3 has no BGRA upload format,
  so BGRA/BGRX are now stored as RGBA8 with a CPU red/blue swap on upload and read-back.

### Android wiring

- `tools/libobs-android/` builds `libobs` for Android from the pinned obs-studio
  checkout: no `OS_LINUX`, only `helpers_common`, `-Wl,-z,undefs` (libobs symbols resolve
  at `dlopen` time), a minimal platform layer (`platform-nix.c`, `threading-posix.c`,
  `pipe-posix.c`, null audio monitoring), a `compat/uuid` shim for Bionic, and
  `obs-android.c` for the module extension and data-file lookup.
- `core/mobile-context.c` owns startup order and the display: it registers the data
  directory before `obs_reset_video()`, attaches/resizes/detaches the display, and the
  draw callback renders the test source with `obs_source_video_render()`.
- `platform/android/jni-bridge.cpp` retires the Phase 1 preview when the engine is
  present: `surfaceCreated` attaches, `surfaceChanged` resizes, `surfaceDestroyed`
  detaches (which keeps libobs and the GPU objects alive), and `nativeGlInfo` reports the
  engine's own driver strings.
- `MainActivity.kt` extracts the effect files from `assets/` into `filesDir/libobs-data`
  on first start, because libobs reads them from disk during `obs_reset_video()`.
- `minSdk` is **29** (Android 10) for engine builds: `timespec_get()` only exists in
  Bionic from API 29. The deferred Galaxy J7 Prime (API 27) is unaffected by design.

### Limitations of milestone 4

- **No device report yet.** No phone was attached while this was built, so nothing here
  claims the engine starts on hardware. `adb` was empty; the APK is waiting for a report.
- The preview stretches the 640×360 test frame to the display size instead of preserving
  aspect ratio.
- No camera, microphone, encoding or streaming yet (milestones 5–7 below add them).
  The source is the deterministic NV12 test pattern.
- The display uses the same single-source draw callback; there is no scene collection or
  scene editor yet.
- Cube/volume textures, GPU timers and dmabuf import are still refused.

## Milestone 5: camera and microphone feed the engine

The Phase 1 capture sources (`android_camera` via Camera2 + AImageReader,
`android_mic` via AAudio) are now owned by the core context and swapped onto
the preview display in place of the test pattern:

```
MainActivity ──permission granted──▶ ensureEngine + attach display
             └─ CameraController.start() (engine thread)
                  ├─ nativeStartCapture(w, h, 30, rotation)
                  │    └─ mobile_engine_start_camera / start_mic
                  ├─ nativeCameraSurface() ─▶ AImageReader Surface
                  └─ Camera2 session ─▶ frames ─▶ video_tick drain ─▶ display
```

- `CameraController.kt` picks the back camera, chooses the closest size to
  1280×720 (even dimensions, ≤1920 wide), and computes the clockwise turn
  that makes sensor frames upright (sensor orientation − display rotation).
- `mobile_nv12_rotate()` (host-tested in `tests/host/yuv.c`) turns NV12 by
  0/90/180/270 on the CPU; the camera source applies it per frame and
  reports the rotated dimensions, so rotation costs a settings update, not
  a session restart.
- `mobile_engine_start_camera/stop_capture` swap the display source live;
  stopping (including backgrounding via `onPause`) falls back to the test
  pattern. The status line always names what is on screen.

Two latent bugs fixed on the way, both of which would have broken milestone
4 on a real device: `OBS_MOBILE_FAKE_SOURCES` was never turned into a
compile definition (the fake camera never registered), and
`obs_reset_video()`'s success code `0` was treated as failure in
`configure_video()`, so engine startup always bailed after a good reset.

The `gles_capture` host test drives the same core API (fake source stands
in for the camera): attach → start camera → rotate → stop → fallback →
reattach rotation → clean shutdown, plus record/stream reporting
unavailable without MediaCodec encoders present.

## Milestone 6: MediaCodec encoders and MP4 recording

`platform/android/encoder-mediacodec.c` provides two `obs_encoder_info`s:

- `mobile_mediacodec_h264`: AMediaCodec `video/avc`, CBR, NV12 input copied
  row-wise honouring the codec's stride/slice-height (semi-planar, with a
  planar de-interleave fallback). SPS/PPS config output is kept as extra
  data in Annex-B form — the shape x264 returns and the muxers parse.
- `mobile_mediacodec_aac`: AMediaCodec `audio/mp4a-latm`, PCM16 input,
  ADTS headers stripped (muxers expect raw AAC), AudioSpecificConfig as
  extra data. 1024-sample frames.

Recording uses OBS's own outputs built from the pinned checkout
(`mp4-output`, `flv-output`, `rtmp-stream`, `null-output`, plus librtmp and
the shared bpm/opts-parser/happy-eyeballs/libcaption helpers they pull in),
registered statically from `core/module-registry.c`. The Android FFmpeg
deps are demux-only (no muxers/protocols), which is why the standalone
muxers are the right path. librtmp is built with `NO_CRYPTO`: plain RTMP
only, no mbedTLS dependency.

The current display source also goes into a one-item scene on the main
canvas (`obs_canvas_set_channel`), so encoders receive the same picture the
preview shows. `mobile_engine_start_recording(path)` wires
encoders → `mp4_output`; recording and streaming can run together off the
same encoder pair.

## Milestone 7: RTMP streaming

`mobile_rtmp_custom` is a minimal `obs_service_info` (server URL + stream
key, held in memory only) driving `rtmp_output`. The UI exposes server and
key fields (key masked, never persisted), a Record toggle writing
timestamped MP4s to `Movies/recordings/`, and a Go live toggle. Backgrounding
stops capture, recording and streaming cleanly (the MP4 is finalised on
stop) because Android blocks background camera access; a foreground service
for background streaming is Phase 4 work.

### Limitations of milestones 5–7

- **Still no device report.** Host tests (13/13) and the Android APK build
  pass; camera framing, MediaCodec behaviour per-SoC, RTMP against a real
  server and the 5-minute no-drop gate all await the Redmi Pad SE run.
- Front-camera mirroring is not applied.
- Encoder input is a CPU copy of NV12 frames; zero-copy Surface input into
  MediaCodec is a later optimization.
- `rtmps://` is unsupported (no TLS in librtmp build, by design for now).
- Recording/streaming are foreground-only.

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

Phase 2 is done when, on the Redmi Pad SE:

1. the preview is a `libobs` display with a scene and a camera source,
2. a 30 s recording plays back with correct picture and sound,
3. an RTMP stream reaches a local server with no dropped frames over 5 minutes,
4. rotation, backgrounding and returning do not crash or leak the GL context.
