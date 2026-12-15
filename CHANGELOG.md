# Changelog

All notable changes to this project are documented here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and the project uses
phase-based versions described in [PROCESS.md](PROCESS.md).

## [Unreleased]

## [0.4.0] — capture, recording, streaming + black-preview fixes

### Fixed

- **Streaming could never connect:** the `INTERNET` permission was missing.
- **Black preview on camera failure:** preview now stays on the test pattern
  until the first real camera frame arrives; camera sizes come from the
  YUV_420_888 list the reader actually supports; reader failures retry on
  Restart instead of sticking forever; Camera2 callbacks are generation-
  guarded so stop/start can't resurrect a dead session.
- **Dialogs no longer kill recordings:** permission/consent dialogs exempt
  from the background stop; camera gated on CAMERA permission only (mic
  optional); surface re-pushed on return.
- **Encoder canvas capped at 1920px** (tablets' raw panels exceed hardware
  encoder limits); failures now surface in the status line (`ERR: …`).
- **16 KB page alignment** for Play targetSdk 35 (`-z,max-page-size=16384`).
- Stream key field clears after going live; server field labelled
  "unencrypted". Screen-share token guard against Android 14 crashes.

### Added

- `dashboard.html` + live `status.json` (serve with
  `python3 -m http.server 8123`), `docs/PROJECT.md`, `docs/CONFIG.md`,
  `CONTRIBUTING.md`, `docs/PRIVACY.md`, `docs/PLAYSTORE.md` (swarm round 1).

### Changed

- Version `0.4.0`.

## [0.4.1] — every reported bug fixed, recordings in Gallery

### Fixed

- **Streaming could never connect:** the internet permission
  (`INTERNET`) was missing, so live streaming could never reach a
  server.
- **Black preview:** camera sizes now come from the list the camera
  reader really supports (YUV_420_888 sizes); the preview stays on
  the test pattern until the first real picture arrives
  (first-frame gate — never black by design); a watchdog notices a
  stalled camera (no new pictures) and fails loudly instead of
  hanging; turning the tablet (rotation) detaches and re-attaches
  cleanly instead of leaving a black or frozen preview.
- **Honest on-screen states:** the green camera dot and the
  screen-share tag now mean real pictures are flowing — not just
  “start was tapped”; Record/Go-live status lines say started,
  saved, stopped, or failed in plain words, and a dead stream drops
  its LIVE badge within a second instead of pretending.

### Added

- **Findable recordings:** recordings are saved through the phone's
  media library (MediaStore) into `Movies/OBS Phone`, so clips show
  up in Gallery/Photos apps with no file copying.
- **Open Settings button:** if Android says “never ask again” for
  camera/mic permission, a button opens the tablet's app settings
  instead of leaving a dead end.
- Locked streaming (`rtmps://`) code is built in with the padlocked
  connection; on-device good/bad-certificate proof is still pending
  (tracked in docs/ROADMAP.md gates) — not yet claimed as supported.

### Changed

- Version `0.4.1`.

## [0.4.0-rc.2] — OBS-style UI, capture indicators

### Added

- **Redesigned UI modelled on desktop OBS:** fullscreen preview, dark bottom
  control deck, neutral dark colour scheme (no default purple), red Record /
  Go-live buttons.
- **Capture indicators:** Camera / Screen / Pattern chips with live dots and
  per-source status lines (size, errors, permission state), so it is always
  visible what is capturing and what is not.
- **On-screen timers:** pulsing REC and LIVE badges with elapsed time in the
  top bar; Record/Go-live buttons show elapsed time while active.
- **SONAME startup fix** (from rc.1): `libobs.so`/`libobs-gles.so` now carry
  SONAMEs matching their packaged names — rc.1 crashed on load with an
  absolute build path baked into `DT_NEEDED`.

### Changed

- Version `0.4.0-rc.2` (pre-release; Phase 2 device gate still pending).

## [0.4.0-rc.1] — Phase 2 capture, recording and streaming

Pre-release: Phase 2 is code-complete and host-tested, but the device gate
(Redmi Pad SE report for milestones 4–7) is still pending, so this is an
`-rc` per PROCESS.md rather than the v0.4.0 phase-gate tag.

### Added

- **Screen share (Phase 2 exit item):** MediaProjection capture via a new
  `android_screen` source, consent flow + mediaProjection foreground service,
  rotation-aware VirtualDisplay. Swaps above the camera in the preview/scene.
- **HEVC (Phase 5):** `mobile_mediacodec_hevc` encoder with H.264 fallback,
  HEVC carriage in MP4/FLV/RTMP outputs, UI codec toggle (persisted).
- **Phase 4 hardening:** CI Android APK job, live recording/streaming stats
  (elapsed, bytes, dropped frames), persisted server/bitrate/codec
  preferences (stream key never persisted), live bitrate changes.
- **Phase 3 (iOS) sources:** AVFoundation camera/mic, VideoToolbox/AudioToolbox
  encoders, ObjC++ bridge and SwiftUI shell — written but not yet compiled on
  Apple tooling; libobs-iOS build and graphics backend spike remain (docs/phase-3.md).
- **Phase 2, milestones 5–7: camera/mic capture, MediaCodec recording, RTMP streaming.**
  The preview now swaps from the test pattern to the real Camera2 + AAudio capture
  (`android_camera` / `android_mic`) with CPU NV12 rotation so portrait frames are
  upright; a new `mobile_mediacodec_h264` / `mobile_mediacodec_aac` encoder pair feeds
  OBS's own MP4/FLV/RTMP outputs (built from the pinned checkout with vendored librtmp).
  Recording writes timestamped MP4s, streaming pushes RTMP to a user server/key (held in
  memory only). The `gles_capture` host test covers the capture swap lifecycle; all host
  suites pass (13/13) and the APK builds, with the device report still pending.
- **Phase 2, milestone 4: libobs draws the preview on Android.** The app now starts the
  real engine: `obs_display` owns the `ANativeWindow` swapchain, libobs' video thread
  renders the async test source, and `libobs-gles` presents with `eglSwapBuffers`. The
  EGL context is created once, so rotation and pause/resume only replace the surface.
  A new `gles_engine` host test runs `obs_startup` → `obs_reset_video` → `obs_display` and
  counts five rendered frames; milestone 4's device report is still pending. See
  [`docs/phase-2.md`](docs/phase-2.md) and
  [`docs/device-test-report.md`](docs/device-test-report.md).
- Android build of libobs under `tools/libobs-android/` (platform layer, `uuid` shim,
  `-Wl,-z,undefs`, minimal CMake wrapper) plus the JNI display lifecycle in
  `platform/android/jni-bridge.cpp` and effect extraction from APK assets in
  `MainActivity.kt`.
- `GS_BGRA`/`GS_BGRX` textures in the GLES backend, stored as RGBA8 with a CPU red/blue
  swap on upload and read-back, because GLES3 has no BGRA upload format.
- **Phase 2, milestone 3: the OBS conversion effect renders an NV12 frame.** The shared
  test pattern is uploaded as `GS_R8` (luma) and `GS_R8G8` (chroma) textures and drawn
  through `format_conversion.effect`'s `NV12_Reverse` technique — the path
  `obs-source.c` uses for async video — with `gs_draw(GS_TRIS, 0, 3)` and no vertex
  buffer. The new `gles_nv12` host test stages the result and asserts all eight colour
  bars plus the moving black box on two consecutive frames. `format_conversion.effect`
  (22 techniques, every YUV/HDR format OBS decodes) now also compiles in `gles_effects`.
  See [`docs/phase-2.md`](docs/phase-2.md).
- `GS_R8G8` textures (`GL_RG8`) in the GLES backend, and `device_draw` now accepts
  `gl_VertexID`-generated geometry with no vertex buffer.
- The ESSL emitter gained bias-free `Sample` overloads and promotes integer literals in
  float arithmetic to floats, because GLSL ES 3.00 has no implicit int→float conversion.
- **Phase 2, milestone 2: OBS effects compile to GLSL ES and draw.** The GLES backend now
  ports OBS' shader parser and program management to ESSL 3.00, and `device_draw()` is
  real. A self-contained `.effect` (the same `uniform texture2d` / `image.Sample` /
  `technique` syntax shipped effects use) compiles, links, samples a 2×2 texture and
  draws a full-target quad; the new `gles_effect` host test asserts all four corner
  colours after staging the render target. See [`docs/phase-2.md`](docs/phase-2.md).
- `graphics/obs-gles/gles-shaderparser.{h,c}` and `gles-shader.c`: shader parsing to
  `#version 300 es`, compile/link, parameter and attribute discovery, sampler binding,
  linked-program cache, uniform upload.
- `tools/libobs-host/test-effect.c`: milestone-2 test, registered as ctest `gles_effect`.
- `tools/libobs-host/test-effects.c`: compiles the shipped libobs effects on GLES
  (includes, `ddx`/`ddy`, `texture_rect`, multiple techniques), registered as ctest
  `gles_effects`.
- **Phase 2, milestone 1: libobs runs with our graphics backend.** libobs 33.0.3 now
  builds on the development host, loads `libobs-gles` through `os_dlopen()`, creates an
  EGL/GLES 3 device, renders into a texture and stages the pixels back. The host test
  clears a 64×64 render target twice and asserts the read-back colour, so the backend is
  exercised the way a source or recorder will drive it. See
  [`docs/phase-2.md`](docs/phase-2.md).
- `graphics/obs-gles/`: the GLES backend itself — EGL device, draw state, RGBA/RGBA16F
  textures and render targets, stage surfaces, samplers, z-stencils, vertex/index buffers.
  Cube/volume textures, GPU timers and dmabuf/pixmap import are refused with a clear log
  message until their milestone.
- `tools/libobs-host/`: a minimal CMake wrapper that builds libobs without the OBS app,
  plus the XCB/X11_XCB find modules a distro host needs.

### Changed

- Device reports must name the phone model; the report trail is now the phase gate.
- The Samsung Galaxy J7 Prime is deferred as the 32-bit low-end reference: it remains in
  the support matrix with its specification recorded, but does not gate Phase 2 until a
  run is reported. See [`docs/device-test-report.md`](docs/device-test-report.md).
- Engine builds raise `minSdk` from 23 to 29: Bionic only provides `timespec_get()` from
  API 29. The Phase 1 preview APK is unchanged.

### Fixed

- `device_draw()` now calls `gs_effect_update_params()` before uploading uniforms.
  libobs sets the conversion matrices *after* `gs_technique_begin_pass()`, so without it
  the effect received empty parameters and logged `set to invalid size 0`.
- `device_leave_context()` releases the EGL context against the device display instead of
  `EGL_NO_DISPLAY`. Mesa rejects the latter with `EGL_BAD_DISPLAY` and leaves the context
  current on the main thread, which made the video thread fail with `EGL_BAD_ACCESS`.

### Changed

- Version `0.4.0-rc.1` (pre-release; Phase 2 device gate still pending).

## [0.3.5] — renderer verified on device; rotation redraw fixed

The Redmi Pad SE now draws the correct test pattern on build 0.3.4: colour bars, a moving
black box, and a live GPU status line. Rotating left a black screen until the button was
tapped, and that is fixed here.

### Fixed

- **Black screen after rotation until a tap.** One frame was drawn in `surfaceChanged`
  while the window was still committing its new buffers, so the compositor discarded it,
  and a still preview never drew again. A surface change now draws at 0 ms, 120 ms and
  400 ms, so a dropped frame is followed by one the window accepted.
- **A stale `surfaceDestroyed` could tear down a live surface.** Rotation can deliver the
  old surface's destroy callback *after* the new surface's create callback; detaching
  unconditionally killed the display that had just been attached. `nativeDetachSurface`
  now takes the `Surface` and ignores a window that is not the one being drawn into.
- **Resize vs. attach is explicit.** The same `Surface` means resize; a different
  `Surface` (rotation can recreate it) means attach. Previously every change preferred
  resize, which cannot recover a replaced window.

### Verified on a device

- Redmi Pad SE, build 0.3.4: bars render in the right order, the box moves on every tap,
  the GPU line is populated. Recorded in
  [`docs/device-test-report.md`](docs/device-test-report.md), Report 4.
- Rotation on 0.3.5 is confirmed fixed on the Redmi Pad SE; the picture returns without a
  tap. Recorded in [`docs/device-test-report.md`](docs/device-test-report.md), Report 5.

### Changed

- Version `0.3.5`.

## [0.3.4] — install on older/32-bit phones, survive an EGL init failure

Two device reports, two unrelated causes.

### Fixed

- **`eglInitialize failed (0x3008)` on a device that rendered before.** `0x3008` is
  `EGL_NOT_INITIALIZED`: `eglGetPlatformDisplayEXT(EGL_PLATFORM_ANDROID_KHR, …)` returned
  a handle that EGL refused. The fallback to `eglGetDisplay(EGL_DEFAULT_DISPLAY)` only ran
  when the handle was `EGL_NO_DISPLAY`, so a non-null-but-broken handle skipped it. Display
  setup now tries the platform display and, on failure, the default display; the bridge
  retries the whole creation once because the failure is often transient after a resume.
  The error string now names the path that failed.

### Changed

- `minSdk` 29 → **23** (Android 6.0). The preview path only needs EGL + GLES3, so older
  test devices can install it. The Phase 2 engine build will require 26 (AAudio).
- The APK ships **`armeabi-v7a` as well as `arm64-v8a`**, because 2016-2018 devices such
  as the Galaxy J7 Prime run a 32-bit userspace on a 64-bit chip. A `minSdk 29` +
  `arm64`-only APK fails to install there with "problem parsing the package".
- Version `0.3.4`.

### Verified

- Both ABIs build: `libobsphone.so` is 463 KB (arm64) / 279 KB (v7a), 10 JNI exports each.
- APK reports `minSdkVersion 23`, `native-code: arm64-v8a armeabi-v7a`, `versionName 0.3.4`.
- Host `ctest` 7/7 green.

## [0.3.3] — fix: surface attach failed on device

The second device report was a failure: the status line said `surface attach failed`
and tapping **Test pattern** did nothing. Two bugs, both fixed here.

### Fixed

- **A failed attach was permanent.** `surfaceChanged` only called
  `nativeResizeSurface()`, which needs a display that was never created. A device that
  reported its surface before layout therefore never recovered, and the button stayed
  dead for the life of the activity. `surfaceChanged` now retries the full attach when
  no display exists.
- **`0×0` surface size failed immediately.** `SurfaceView.surfaceFrame` can be empty at
  `surfaceCreated`; the size was passed straight into `mobile_display_create()` and
  rejected. The bridge now asks the `ANativeWindow` for its size when the caller's is
  zero, and only fails when the window really has no size.
- The zero-size guard moved out of `mobile_display_create()` into the EGL layer, so the
  reason is recorded instead of being swallowed by a duplicate check.

### Added

- `mobile_egl_last_error()`: short, human-readable cause of the last EGL failure
  (`eglCreateWindowSurface failed (0x3003)`, `no EGL ES3 config …`). The app's status
  line shows it when there is no display, and it is mirrored to logcat under the
  `obsphone` tag.
- Config negotiation retries without an alpha channel, because some mobile drivers
  refuse an 8-bit alpha window config.
- `display_pipeline` now asserts that a zero-size surface is rejected *and* leaves a
  reason behind.

### Verified

- Host `ctest` 7/7 green, build warning-free.
- `libobsphone.so` rebuilds for `arm64-v8a` with the same 10 JNI exports; APK is signed
  and reports `versionName=0.3.3`.

## [0.3.2] — Phase 1 device gate passed

The preview APK was installed and run on real hardware: the renderer path works on a
phone GPU, not only on the development host.

### Verified on a device

- **Redmi Pad SE, build 0.3.1: the test pattern renders.** Surface attach, EGL window
  surface, GLSL ES 3.0 shaders, NV12 upload and `eglSwapBuffers` all ran on the device
  driver. Recorded in [`docs/device-test-report.md`](docs/device-test-report.md).
- That closes exit-gate item 4 of `docs/phase-1.md`. Item 5 (Camera2/AAudio on device)
  moves to Phase 2, because those sources are compiled out until libobs runs on Android.

### Added

- `docs/device-test-report.md`: what was run, on what, what it proves, and what it does
  not. Colour accuracy, box motion, rotation and latency are still uncaptured and are
  listed there as open questions.

### Changed

- `README.md` and `docs/phase-1.md` no longer say the Android layer is unrun; they say
  where the evidence lives and what remains unmeasured.
- Version `0.3.2`.

## [0.3.1] — Phase 1 preview on a real phone

The Android layer is now built, not just read through a compiler check: this release
ships an installable preview APK and the build fixes that made it possible.

### Added

- `dist`-style preview APK (`obs-phone-0.3.1.apk`, debug-signed, `arm64-v8a`,
  `minSdk 29`) attached to the GitHub release for on-device testing.
- `EngineBridge.nativeIsPreview()`: the app can tell it is a preview build and no longer
  asks for camera/microphone permission it cannot use.
- `EngineBridge.nativeGlInfo()` and a status line in the app showing the GL ES version
  and GPU renderer — or `no display attached` / `surface attach failed` — so a blank
  screen is diagnosable from the phone instead of invisible.
- `docs/obs-for-phone-explained.pptx` / `.pdf`: a plain-language, visual explanation of
  what works, what needs the phone, and how to test it.

### Changed

- Android CMake no longer requires pkg-config or host libobs: with `OBS_MOBILE_ANDROID=ON`
  and no libobs for the NDK ABI the build produces a preview-only `libobsphone.so`
  instead of failing. `jni-bridge.cpp` compiles in both modes behind
  `OBS_MOBILE_WITH_LIBOBS`.
- `libandroid`/`liblog` are linked unconditionally (surface attach needs them even in the
  preview build).
- Rotating the device redraws a frame, because the fresh surface comes back empty.
- `.gitignore` covers `build-*/`.

### Verified

- `libobsphone.so` builds for `arm64-v8a` with NDK 27.2.12479018, API 29, warning-free;
  `readelf` shows `AArch64`, 10 exported JNI entry points, and only expected
  `NEEDED` libraries (`libandroid`, `liblog`, `libEGL`, `libGLESv3`, `libm`, `libdl`,
  `libc`).
- `gradle :app:assembleDebug` produces a signed 22 MB debug APK.

### Known limitations

- The APK has **not been run on a phone yet**; that is the Phase 1 device gate.
- It draws the deterministic test pattern only. Camera2, AAudio and the OBS engine need
  `libobs-gles` and an Android libobs build (Phase 2).

## [0.3.0] — Phase 1: Android core

### Added

- `mobile_gfx`: reusable EGL context (`gfx/egl-context`) and GLES3 NV12 renderer
  (`gfx/gles-renderer`) with padded-stride upload, BT.709/BT.601 conversion in limited and
  full range, FBO readback, FNV-1a hashing, resize and surface re-attach.
- `gfx/gles-shader`: desktop GLSL → `#version 300 es` translator and compile/link helpers.
- `core/mobile-display`: one object owning the EGL context, renderer and present path for a
  native window or an offscreen surface; used by the preview tool and the JNI bridge.
- `platform/common/yuv`: Camera2 `YUV_420_888` → NV12 conversion for planar and
  semi-planar layouts, driven by real row and pixel strides.
- Android sources gated behind `OBS_MOBILE_ANDROID`: Camera2 `AImageReader` source, AAudio
  mic source, JNI bridge (lifecycle, surface attach/resize/detach, camera surface,
  pattern smoke test) and a minimal Compose Gradle app.
- Host tests `gles_shader`, `renderer_golden`, `display_pipeline`, `yuv_convert` (7/7 green).
- `docs/phase-1.md` with architecture, measurements and the device gate.

### Changed

- `mobile-egl-preview` now runs on the shared `mobile_gfx` library instead of its own EGL
  and shader code; the CLI, PPM output and frame-0 hash `0x53314465` are unchanged.
- Version bumped to `0.3.0`.

### Known limitations

- Android sources are not compiled in CI: no Android SDK/NDK on the build host. The
  device build and on-device capture are the Phase 1 device gate.
- The shader translator handles hand-written GLSL only, not OBS `.effect` files.

## [0.2.1] — REA / Ghidra deep analysis

### Added

- `docs/rea-setup.md`: Ghidra 12.2 + JDK 25 installation and REA wiring.
- `docs/rea-findings.md`: decompiled libobs/libobs-opengl paths for video/audio output,
  encoder/output startup, displays, transitions, module loading, and the EGL/GLSL split.
- Rendered Phase 0 frame in `docs/images/phase-0-frame.png` and in `docs/phase-0.md`.

### Changed

- `docs/obs-internals.md` §9 now records verified addresses and corrects the encoder API
  note: `obs_encoder_initialize` / `obs_encoder_start` are not exported in 33.0.3.

## [0.2.0] — Phase 0 scaffold

### Added

- Top-level CMake with `OBS_MOBILE_*` options and host/Android/iOS branches.
- libobs `33.0.3` pinned as a shallow submodule (`third_party/obs-studio`).
- Qt-free `core/obs-mobile` API: startup/shutdown, video/audio configuration, static
  module registry.
- `mobile-egl-preview`: offscreen EGL/GLES3 harness that uploads the NV12 test pattern,
  runs a BT.709 YUV→RGB shader, renders, and prints a per-frame FNV-1a hash.
- `mobile_fake_camera` `obs_source_info` producing an animated NV12 test pattern with
  explicit row strides.
- Shared NV12 test-pattern generator with a golden hash host test.
- Host CI workflow and phase/release process.

### Known limitations

- Android/iOS builds are wired but not exercised in CI (no SDK/NDK on the host).
- `graphics/obs-gles` is a placeholder; Phase 0 proves EGL/GLES3 offscreen, not the full
  libobs graphics vtable.
- No device preview window yet; preview is offscreen PPM output.

## [0.1.0] — Planning

### Added

- Evidence-based study of the installed OBS Studio 33.0.3 (`docs/obs-internals.md`).
- Mobile port plan, ADRs, architecture, phases, risks and store compliance
  (`docs/phone-plan.md`).
- Desktop→mobile API mapping and code sketches (`docs/mobile-api-mapping.md`).
