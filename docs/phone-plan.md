# OBS Studio for Phone — implementation plan

> Companion docs: [`obs-internals.md`](obs-internals.md) (what OBS 33.0.3 contains) and
> [`mobile-api-mapping.md`](mobile-api-mapping.md) (interfaces and code skeletons).

## 1. Product definition

### Goal

A native mobile streaming studio that keeps OBS's scene/source/filter model:
compose a live scene from camera, screen, mic and overlays, then **stream to RTMP/RTMPS
and record locally**, with OBS-style scene collections that can be imported/exported.

### v1 scope

| Area | v1 (ship) | Later |
|---|---|---|
| Platforms | Android 10+ (API 29), arm64-v8a | iOS 16+, armeabi-v7a, tablets |
| Capture | Camera front/back, mic, screen capture, Android internal audio | iOS system-wide broadcast, UVC, NDI |
| Scenes | Multiple scenes, one canvas, cut + fade + stinger | Multiple canvases, studio mode |
| Sources | Camera, screen, image, text, solid color, media file | Browser, capture card, SRT/NDI input |
| Filters | Crop/pad, color correction, chroma key, sharpen, gain, noise gate/suppress | LUT, VST, advanced audio |
| Encoding | H.264 hardware (MediaCodec / VideoToolbox), AAC | HEVC, AV1, software fallback |
| Output | RTMP/RTMPS, MP4/MOV recording | SRT, WHIP/WebRTC, HLS, replay buffer |
| UI | Preview, scene/source editor, settings, go-live, live stats | Remote control, watch app |
| Persistence | Local profiles + scene collections, OBS JSON import/export | Cloud sync |
| Extras | Foreground service (Android), thermal policy, reconnect | obs-websocket, captions |

### Explicit non-goals for v1

- Window/game capture on desktop OSes.
- Desktop audio loopback beyond Android playback capture.
- Browser source (CEF), VST plugins, scripting, Decklink, NDI, virtual camera.
- Studio mode, replay buffer, multiple canvases, projector windows.
- Desktop-parity hotkeys and dock layouts.

### Success metrics

- Cold start to live preview < **2.0 s** (mid-range device), warm < **1.0 s**.
- 720p30 stream on Wi-Fi: **< 0.5 %** dropped frames over 60 min, **< 80 ms** p95
  capture→packet latency.
- Crash-free sessions **> 99.5 %**; ANR rate **< 0.3 %**.
- 1080p30 recording: **< 25 %** CPU on a Snapdragon 7-series device.
- Stream survives network loss: automatic reconnect with **< 10 s** interruption.

## 2. Decision: port libobs, don't rewrite

### ADR-0001 — Fork libobs and add mobile backends

**Status:** proposed
**Context:** We need OBS's scene graph, filters, transitions, data model, and
encoder/output contracts. A clean-room reimplementation would take years and would not
read OBS scene collections. libobs is already platform-abstracted at the right seams
(graphics module, source/encoder/output interfaces, data model), and its OpenGL backend
already imports EGL on Linux.

**Decision:** Vendor libobs 33.x as a git submodule. Add:
1. `libobs-gles` (Android, EGL/GLES3) and later `libobs-metal` (iOS; adapt the macOS Metal
   backend).
2. Mobile capture/audio/encoder modules behind the existing `obs_source_info`,
   `obs_encoder_info`, `obs_output_info` contracts.
3. A Qt-free `core/obs-mobile` orchestration library.
4. Native UI (Compose / SwiftUI) with a thin JNI/ObjC++ bridge.

**Consequences:**
- App is GPL-2.0-or-later and must ship source. See §3.
- Upstream tracking costs: keep patches small, rebase monthly, keep mobile code in
  separate directories where possible.
- We inherit OBS's effect files and shader pipeline, but must port them to GLES.
- We inherit bugs and platform assumptions; budget time for `#ifdef` cleanup.

**Alternatives rejected:**

| Option | Why not |
|---|---|
| New engine from scratch | Loses scene model, filters, formats, OBS JSON compatibility; multi-year effort. |
| Remote-control OBS on a PC | Not a phone product; requires a desktop host. |
| Thin wrapper around platform APIs | No scenes/filters/transitions; becomes a different product. |
| Use libobs via a desktop VM/container | Impossible on mobile. |

### ADR-0002 — Android first

**Decision:** Ship Android v1 before iOS v1.

**Reasons:** MediaProjection screen capture, AudioPlaybackCapture internal audio,
foreground-service streaming, sideloading/Play distribution, and GPL compliance are all
more tractable on Android. iOS adds ReplayKit extension limits, background-execution
limits, and the GPL/App Store conflict.

### ADR-0003 — Hardware encoders only in v1

**Decision:** MediaCodec (Android) and VideoToolbox (iOS) only; no x264 in v1.

**Reasons:** Battery/thermal budget, app size, and GPL-compatible distribution. Keep the
encoder interface clean so a software fallback can be added later if device coverage
demands it.

## 3. Licensing and distribution

- **libobs is GPL-2.0-or-later.** A distributed app that links it must be GPL-2.0-or-later,
  with complete corresponding source available. Plan a public source repo and an in-app
  "Source code" link from day one.
- **App Store conflict:** Apple's terms impose restrictions that are widely considered
  incompatible with GPLv2's "no additional restrictions" clause. **Get legal review before
  any iOS distribution.** Options: Android-first; iOS with a separately licensed engine
  (not feasible short-term); or a clean-room iOS implementation (large). Do not assume
  TestFlight avoids this.
- **FFmpeg:** build LGPL-2.1+ only (disable `--enable-gpl`, `--enable-nonfree`, x264/x265).
  Platform encoders remove the usual GPL codec dependency.
- **Other deps:** FreeType (FTL), libpng (libpng), libsrt (MPL-2.0), mbedTLS or OpenSSL
  (Apache-2.0), jansson (MIT), harfbuzz (MIT). Keep a third-party notices screen.
- **Trademark:** do not present the app as an official OBS product. "OBS" and the OBS logo
  are trademarks; use "OBS-compatible scene collections" only if factually true and after
  reviewing the OBS trademark policy.

## 4. Target architecture

```
┌────────────────────────────────────────────────────────────────────┐
│ UI: Jetpack Compose (Android) / SwiftUI (iOS)                      │
│  Preview · Scenes · Sources · Filters · Settings · Go Live · Stats │
└───────────────▲──────────────────────────────┬─────────────────────┘
                │ JNI / ObjC++                 │ Surface / MetalLayer
┌───────────────┴──────────────────────────────▼─────────────────────┐
│ core/obs-mobile  (C/C++, no Qt)                                    │
│  lifecycle · scene collections · profiles · output orchestration    │
│  permission FSM · thermal policy · stats · crash-safe state        │
└───────────────▲──────────────────────────────┬─────────────────────┘
                │ libobs public API            │
┌───────────────┴──────────────────────────────▼─────────────────────┐
│ libobs 33.x (vendored)                                             │
│  sources · scenes · transitions · filters · encoders · outputs      │
│  services · obs_data · properties · video/audio threads             │
└───▲──────────▲───────────▲───────────▲───────────▲──────────────────┘
    │          │           │           │           │
┌───┴─────┐ ┌──┴───────┐ ┌─┴─────────┐ ┌┴─────────┐ ┌┴───────────────┐
│ libobs- │ │ Camera   │ │ Screen    │ │ Audio    │ │ MediaCodec /   │
│ gles    │ │ source   │ │ source    │ │ sources  │ │ VideoToolbox   │
│ (EGL)   │ │ C2 / AVF │ │ MP / RP   │ │ AAudio / │ │ + RTMP / MP4   │
│         │ │          │ │           │ │ AVAudio  │ │ muxers         │
└─────────┘ └──────────┘ └───────────┘ └──────────┘ └────────────────┘
```

### Render / encode data flow

```
Camera / Screen ──async frames──▶ obs_source ──▶ scene graph (GPU texture)
                                                     │
                                      ┌──────────────┴──────────────┐
                                      ▼                             ▼
                              preview display                encoder video thread
                              (EGL / Metal)                  (NV12 readback or
                                                              zero-copy surface)
                                                                     │
                                                                     ▼
                                                          MediaCodec / VideoToolbox
                                                                     │
                                                              encoded packets
                                                                     │
                                                          ┌──────────┴──────────┐
                                                          ▼                     ▼
                                                  RTMP/FLV output        MP4/MOV muxer
```

### Why this shape

- Capture sources remain ordinary OBS sources, so preview, scenes, filters and recording
  all work without special cases.
- The encoder contract is already CPU-frame-friendly; v1 can use NV12 readback, with a
  zero-copy surface path as an optimization.
- The output contract already separates encoded packets from muxing, so RTMP and local
  recording share the same encoders.

## 5. Repository layout

```
obs-studio-for-phone/
├── CMakeLists.txt                 # top-level; platform options
├── cmake/
│   ├── android.toolchain.cmake
│   ├── ios.toolchain.cmake
│   └── dependencies.cmake         # FFmpeg, libsrt, freetype, ...
├── third_party/
│   ├── obs-studio/                # upstream submodule (GPL-2.0-or-later)
│   └── ffmpeg/                    # LGPL build scripts / prebuilt per ABI
├── core/
│   ├── obs-mobile.h               # app-facing C API (stable, JNI/ObjC friendly)
│   ├── obs-mobile.c
│   ├── mobile-context.c           # startup, locale, paths, module registry
│   ├── mobile-scene-collection.c  # save/load/import/export
│   ├── mobile-profile.c
│   ├── mobile-output.c            # stream/record orchestration
│   ├── mobile-permissions.c
│   ├── mobile-thermal.c
│   └── mobile-stats.c
├── graphics/
│   ├── obs-gles/                  # EGL/GLES3 backend (Android + iOS fallback)
│   │   ├── gles-device.c
│   │   ├── gles-swapchain.c
│   │   ├── gles-texture.c
│   │   ├── gles-shader.c
│   │   ├── gles-effect.c          # .effect -> GLSL ES 300
│   │   └── gles-window.c          # ANativeWindow / UIView / CAEAGLLayer
│   └── obs-metal/                 # iOS backend (Phase 3/4)
├── platform/
│   ├── android/
│   │   ├── capture-camera.c       # obs_source_info "android_camera"
│   │   ├── capture-screen.c       # "android_screen" (MediaProjection)
│   │   ├── audio-mic.c            # "android_mic" (AAudio/AudioRecord)
│   │   ├── audio-playback.c       # "android_internal_audio"
│   │   ├── encoder-mediacodec.c   # "mediacodec_h264"/"mediacodec_hevc"
│   │   ├── encoder-aac.c          # "mediacodec_aac"
│   │   ├── jni-bridge.cpp
│   │   └── app/                   # Kotlin, Compose, foreground service
│   └── ios/
│       ├── capture-camera.mm      # "ios_camera"
│       ├── capture-screen.mm      # ReplayKit in-app / extension
│       ├── audio-mic.mm           # "ios_mic"
│       ├── encoder-videotoolbox.mm
│       ├── encoder-aac.mm
│       ├── objc-bridge.mm
│       └── app/                   # SwiftUI app + Broadcast Upload Extension
├── modules/                       # upstream plugins kept as source
│   ├── image-source/
│   ├── text-freetype2/
│   ├── obs-filters/               # selected files only
│   ├── obs-transitions/
│   ├── obs-outputs/               # RTMP + SRT
│   ├── obs-ffmpeg/                # muxer + media decode
│   └── rtmp-services/             # JSON presets
├── effects/                       # .effect files + GLES variants
├── tests/
│   ├── host/                      # C++ unit tests (Linux, no device)
│   ├── golden/                    # offscreen EGL frame hashes
│   ├── android/                   # instrumentation tests
│   └── ios/                       # XCTest
└── docs/
```

## 6. Core API

The UI must not call libobs directly. Define one small C API that is easy to bind from
Kotlin and Swift. Full sketch in [`mobile-api-mapping.md`](mobile-api-mapping.md).

Key rules:

- All calls happen on a dedicated **engine thread**; the UI posts commands and receives
  callbacks. libobs is not thread-safe for arbitrary cross-thread calls.
- Native window handles are passed as opaque pointers (`ANativeWindow*`, `UIView*`,
  `CAMetalLayer*`) with explicit attach/resize/detach.
- The API owns output orchestration: it creates encoders from settings, attaches a service
  and starts/stops outputs, and reports state via callbacks.
- No Qt, no `libobs-frontend-api`. Reimplement the small useful parts (profiles, scene
  collections, output start/stop, stats) in `core/`.

## 7. Platform layer

### 7.1 Renderer

| | Android | iOS |
|---|---|---|
| Backend | `libobs-gles` (EGL + GLES 3.0/3.1) | `libobs-metal` (adapt macOS backend); GLES fallback via `CAEAGLLayer` if needed |
| Preview surface | `SurfaceView` → `ANativeWindow` → EGL window surface | `MTKView`/`CAMetalLayer` |
| Effects | GLSL ES 300 translation + precision qualifiers | MSL translation |
| Textures | 2D, external OES for camera, NV12/I420 upload | 2D, `CVMetalTextureCache` for camera |

**Renderer tasks:**

1. Implement the `graphics_t` vtable from vendored `libobs-opengl` sources, replacing
   GLX/X11 paths with EGL and removing desktop-only extensions.
2. Add a GLES shader target to the effect compiler: `#version 300 es`,
   `precision highp float;`, `in/out`, `texture()`, MRT `layout(location=N) out`,
   no `gl_FragColor`, explicit `#extension GL_OES_EGL_image_external_essl3 : require`
   for camera OES textures.
3. Convert the built-in `.effect` files; add a compile test that loads every effect at
   startup and fails the build if one does not compile.
4. Support render-to-texture (`gs_texrender`), stage surfaces (`gs_stagesurface_map`),
   sRGB/linear handling, and `GS_DEVICE_OPENGL` reporting.
5. Provide an offscreen (surfaceless EGL / pbuffer) mode for tests and golden frames.

**Note on `gs_window`:** on Android the header currently falls into the Linux branch
(`id`, `display`). Add an explicit mobile branch with a `void *native` field, or keep a
handle registry keyed by a small integer. Do not cast a 64-bit `ANativeWindow*` into
`uint32_t`.

### 7.2 Capture sources

| Source ID | Android | iOS |
|---|---|---|
| `android_camera` / `ios_camera` | Camera2 + `ImageReader` (YUV_420_888 → NV12) or OES `SurfaceTexture` | `AVCaptureVideoDataOutput` → `CVPixelBuffer` (NV12/BGRA) |
| `android_screen` / `ios_screen` | `MediaProjection` + `VirtualDisplay` + `ImageReader`/`SurfaceTexture` | `RPScreenRecorder` in-app (v1); Broadcast Upload Extension later |
| `android_mic` / `ios_mic` | AAudio or `AudioRecord` (48 kHz) | `AVAudioEngine` input tap |
| `android_internal_audio` | `AudioPlaybackCaptureConfiguration` (Android 10+) | Not available (ReplayKit audio in extension) |

**Camera source requirements:** front/back switch, resolution/fps settings, rotation,
mirror for front camera, torch, zoom, tap-to-focus, exposure, and interruption handling.
Use `OBS_SOURCE_ASYNC_VIDEO | OBS_SOURCE_DO_NOT_SELF_MONITOR`. Convert stride-aware YUV
planes to I420/NV12; never assume contiguous rows.

**Screen source requirements:** explicit consent each session (Android 14+),
foreground-service type `mediaProjection`, secure windows render black, rotation and
resize handling, and a visible capture indicator. On iOS, v1 records only while the app
is foreground; system-wide background capture requires the broadcast extension and is a
Phase 4 decision.

**Audio requirements:** timestamp with the same monotonic clock as `os_gettime_ns()`;
handle route changes (Bluetooth/headset), audio focus loss, calls/interruptions, and
ducking. Internal audio is opt-in per app on Android 10+; fall back to mic-only.

### 7.3 Encoders

**Android — `obs_encoder_info` over MediaCodec:**

- `mediacodec_h264`, `mediacodec_hevc`; codec `h264`/`hevc`.
- Settings: bitrate, CBR/VBR, keyframe interval, profile/level, resolution, fps.
- v1 input: NV12 CPU frames from libobs (`get_video_info` requests NV12).
- v1 output: ByteBuffer mode (`COLOR_FormatYUV420SemiPlanar`); extract SPS/PPS via
  `get_extra_data`, emit keyframe flags, map PTS with `presentationTimeUs`.
- Low latency: disable B-frames (baseline/main), set `AMEDIAFORMAT_KEY_LATENCY` where
  supported, request sync frames on reconnect.
- Validate every device's color format; some vendors only accept `COLOR_FormatYUV420Flexible`.
- Fallback: fail the start with a clear error rather than silently dropping to software.

**iOS — VideoToolbox:** `VTCompressionSession`, H.264/HEVC, `kVTCompressionPropertyKey_RealTime`,
`MaxKeyFrameInterval`, `AverageBitRate`, `ProfileLevel`; parameter sets via
`CMVideoFormatDescriptionGetH264ParameterSetAtIndex`; keyframe detection from sample
attachments.

**Audio:** AAC-LC 48 kHz stereo, 128–160 kbps, via MediaCodec (Android) / AudioToolbox
(iOS). Request `AUDIO_FORMAT_FLOAT_PLANAR` from libobs and convert to the codec's input
format.

### 7.4 Outputs and muxing

- **RTMP/RTMPS:** reuse `obs-outputs`' `rtmp_output` and its FLV muxer. Provide a custom
  `rtmp_custom` service with server/key; add Twitch/YouTube presets from `rtmp-services`.
- **Recording:** reuse `obs-ffmpeg`'s `ffmpeg_muxer` with an app-sandbox path. Prefer
  **fragmented MP4** (`movflags=frag_keyframe+empty_moov`) or MKV to survive crashes and
  calls. Expose "Save to Photos" via MediaStore/Photos.
- **SRT:** build `libsrt` and the upstream SRT output for v1.1. Keep it out of the v1
  critical path.
- **Reconnect:** use `obs_output_set_reconnect_settings` plus a network monitor. Never
  retry forever; surface a clear state to the UI.

## 8. Build system and dependencies

### Top-level CMake options

```
OBS_MOBILE_ANDROID=ON|OFF
OBS_MOBILE_IOS=ON|OFF
OBS_MOBILE_GRAPHICS=GLES|METAL
OBS_MOBILE_MODULES=image-source;text-freetype2;filters;transitions;outputs;ffmpeg
OBS_MOBILE_TESTS=ON|OFF
```

### Android

- Gradle + `externalNativeBuild` CMake; NDK r27+; `targetSdk` = the current Google Play
  requirement (API 35/36 at the time of writing; verify at release).
- `minSdk`: the plan said 29, but the preview path only needs EGL + GLES3, and real test
  devices (Galaxy J7 Prime, Android 8.1, 32-bit userspace) could not install it. The
  preview APK therefore ships `minSdk 23` and both `arm64-v8a` and `armeabi-v7a`. The
  Phase 2 engine build raises the floor to 26 for AAudio; Play releases can raise it again
  once test hardware is no longer a constraint.
- Package native libs in `jniLibs`; do not use `System.loadLibrary` for plugins — call a
  single `obs_mobile_register_modules()` from `JNI_OnLoad`.
- Foreground service with `camera|microphone|mediaProjection` types; notification actions
  for stop/pause; `POST_NOTIFICATIONS` runtime permission on Android 13+.

### iOS

- CMake + Xcode project generation; static libs; `-fembed-bitcode` not needed today.
- `Info.plist`: `NSCameraUsageDescription`, `NSMicrophoneUsageDescription`,
  `NSPhotoLibraryAddUsageDescription`, `NSLocalNetworkUsageDescription` if needed.
- Background modes: `audio` for audio-led sessions; video-only background streaming is
  not guaranteed. Document this clearly.
- ReplayKit Broadcast Upload Extension target (Phase 4) with an App Group.

### Dependency builds

| Dependency | Android | iOS | Notes |
|---|---|---|---|
| FFmpeg | prebuilt LGPL, arm64 | prebuilt LGPL, arm64 | disable GPL/nonfree, most codecs; keep `avformat`, `avcodec`, `swscale`, `swresample` |
| libsrt | static | static | v1.1 |
| mbedTLS or OpenSSL | static | static | TLS for RTMPS |
| freetype + harfbuzz + libpng | static | static | text/image sources |
| jansson | static | static | OBS data model |
| opus | optional | optional | only if not using platform AAC |

Avoid: Qt, CEF, VST SDK, Decklink SDK, X11, Wayland, PulseAudio, GIO, Python, Lua.

### CI

- Linux host job: unit tests + effect compilation + a headless EGL smoke test (Mesa
  surfaceless or SwiftShader).
- Android job: assemble AAB + instrumentation tests on an emulator (camera/screen capture
  need physical devices; use fakes in CI).
- iOS job: macOS runner, build + XCTest on simulator.
- Nightly device farm: 2 low-end, 2 mid, 2 flagship Android; 2 iPhones.

## 9. Roadmap

Estimates assume **2 C/C++ engineers + 1 mobile UI engineer + shared QA/DevOps**. Treat
them as planning numbers, not commitments.

### Phase 0 — Feasibility spike (3 weeks)

**Goal:** prove the core loop on a real Android device.

| # | Task | Output |
|---|---|---|
| 0.1 | Vendor libobs 33.x; add `OBS_MOBILE` guards; build static arm64 | build log, patch set |
| 0.2 | Minimal `libobs-gles`: EGL context, clear, draw a textured quad | preview on device |
| 0.3 | Fake camera source (NV12 test pattern) + scene + `obs_display` | live preview at 30 fps |
| 0.4 | MediaCodec H.264 encoder + FFmpeg MP4 mux | 10 s recording plays |
| 0.5 | Measure CPU/memory/latency/thermal at 720p30 and 1080p30 | go/no-go report |

**Gate:** 720p30 preview + record for 10 min, no crash, < 60 ms p95 capture→packet,
< 200 MB RSS. If the GLES port cannot render the built-in effects, stop and reassess.

### Phase 1 — Android core (6 weeks)

- `core/obs-mobile` lifecycle, engine thread, command queue, callbacks.
- GLES backend: textures, effects, stagesurfaces, texrender, resize, surface lifecycle.
- Camera source (Camera2) + mic source (AAudio) + settings.
- Compose UI shell: preview, record button, settings (resolution/fps/bitrate), permissions.
- Scene collection save/load; one scene; image/color/text sources.
- MP4 recording with fragmented MP4; save to MediaStore/Photos.
- Host tests + golden render tests.

**Exit:** record a 1080p30 video with camera + mic + image overlay for 30 min.

### Phase 2 — Streaming, screen, scenes (6 weeks)

- RTMP/RTMPS output; Twitch/YouTube/custom presets; live stats; reconnect.
- Android screen capture + internal audio; foreground service + notification controls.
- Scene editor: add/remove/reorder sources, drag/pinch/rotate, crop, visibility/lock.
- Filters: crop/pad, color correction, chroma key, sharpen, gain, noise gate/suppress.
- Transitions: cut, fade, stinger.
- Profiles; onboarding; thermal policy; crash-safe state.
- Device matrix testing.

**Exit:** 60 min 720p30 stream with scene switching and screen share; reconnect after
network loss; thermal throttling handled.

### Phase 3 — iOS v1 (7 weeks)

- CMake/Xcode build; static module registry; ObjC++ bridge.
- `libobs-gles` on `CAEAGLLayer` **or** `libobs-metal` (choose after a 1-week spike).
- AVCapture camera + AVAudioEngine mic; VideoToolbox H.264 + AudioToolbox AAC.
- SwiftUI shell; RTMP + MP4 recording; Photos save.
- ReplayKit in-app screen capture (foreground).
- Background audio behavior + interruption handling.
- Legal review of GPL/App Store before any distribution work.

**Exit:** same core feature set as Android v1, minus system-wide screen capture and
internal audio, on 2 iPhones.

### Phase 4 — Hardening and store readiness (4 weeks)

- 2-hour soak, memory/leak profiling, thermal/battery tuning, reconnect chaos.
- Accessibility (TalkBack/VoiceOver), localization, dynamic type, dark mode.
- Crash reporting + analytics (privacy-reviewed), feature flags.
- Store assets, privacy policy, data safety, screen-capture disclosure, GPL source offer.
- iOS Broadcast Upload Extension decision/spike.

### Phase 5 — v1.1 (post-launch)

SRT, WHIP, adaptive bitrate, HEVC/AV1 where supported, replay buffer, obs-websocket
remote control, vertical templates, media-file source, captions.

## 10. Work breakdown (code-level)

| Epic | Key tasks | Files | Done when |
|---|---|---|---|
| E1 Engine bring-up | Vendor libobs, CMake options, static registry, paths, locale | `CMakeLists.txt`, `core/mobile-context.c`, `core/module-registry.c` | `obs_startup` + `obs_reset_video` succeed on device |
| E2 GLES renderer | EGL device/swapchain, textures, shaders, effects, stage surfaces | `graphics/obs-gles/*` | All bundled effects compile; preview renders |
| E3 Camera | Camera2 open/close, formats, orientation, properties, lifecycle | `platform/android/capture-camera.c` | Front/back preview + rotation correct |
| E4 Audio in | AAudio/Record mic, route/focus/interruption handling | `platform/android/audio-mic.c` | 48 kHz mic synced with video |
| E5 Encoders | MediaCodec H.264/AAC, extra data, keyframes, properties | `platform/android/encoder-*.c` | Valid MP4 + RTMP playback |
| E6 Output | Encoder wiring, service, start/stop, reconnect, stats | `core/mobile-output.c` | Stream + record concurrently |
| E7 Scenes | Scene collection JSON, items, transforms, ordering, transitions | `core/mobile-scene-collection.c` | Save/load/import/export round-trip |
| E8 Screen | MediaProjection, VirtualDisplay, ImageReader, consent, FGS | `platform/android/capture-screen.c` | Screen share with rotation |
| E9 Internal audio | AudioPlaybackCapture, opt-in handling, mixing | `platform/android/audio-playback.c` | Game/app audio in stream |
| E10 Filters | Selected obs-filters + properties + UI | `modules/obs-filters/*`, `core/mobile-filters.c` | Chroma key/crop/color work in preview |
| E11 UI | Compose screens, preview surface, gestures, settings, stats | `platform/android/app/**` | Full v1 flow usable one-handed |
| E12 iOS | Backend, capture, encoders, bridge, SwiftUI | `platform/ios/**`, `graphics/obs-metal/**` | iOS v1 feature parity (minus noted gaps) |
| E13 Hardening | Thermal, battery, leaks, device matrix, store compliance | `core/mobile-thermal.c`, `tests/**`, docs | Launch checklist signed off |

## 11. Risks

| Risk | Likelihood | Impact | Mitigation |
|---|---|---|---|
| GLES effect/shader port is larger than expected | High | High | Phase 0 spike; restrict v1 effects; automated effect-compile test |
| MediaCodec vendor quirks (color formats, PTS, keyframes) | High | High | Device matrix early; capability probe; clear failure UI; optional FFmpeg software fallback later |
| iOS background capture/streaming limits | High | High | Scope iOS v1 to foreground; ReplayKit extension in Phase 4; set expectations in UI |
| Thermal throttling / battery drain | High | Medium | 720p30 default, thermal API policy, dynamic bitrate (v1.1), warn user |
| A/V sync drift | Medium | High | Monotonic timestamps, timestamp unit tests, long-run soak, audio resampler checks |
| GPL + App Store conflict | High | High (legal) | Android-first; legal review; do not ship iOS until resolved |
| Upstream drift / patch burden | Medium | Medium | Submodule + monthly rebase; mobile code isolated; CI on upstream bumps |
| App size | Medium | Medium | arm64 only, trimmed FFmpeg, LTO, no CEF/Qt |
| Permission UX / Android 14+ screen consent | Medium | Medium | Explicit consent flow, FGS type, education screens, graceful denial |
| Encoder zero-copy complexity | Medium | Low (v1) | Start with NV12 readback; optimize after launch |
| Stream key leakage | Low | High | Keystore/Keychain, no logs, redact UI, TLS validation |

## 12. Testing strategy

1. **Host unit tests:** `obs_data` round-trips, scene collection import/export, timebase
   conversion, properties, URL/auth parsing, reconnect state machine.
2. **Golden render tests:** offscreen EGL, fixed scene, hash frames; allow small GPU
   tolerance; run on CI and per-release.
3. **Fake sources:** deterministic camera/screen/audio sources for integration tests
   (testsrc pattern, sine wave) so most tests run without permissions or devices.
4. **Encoder conformance:** encode 300 frames, decode with FFmpeg, assert frame count,
   monotonic PTS/DTS, keyframe interval, SPS/PPS, resolution, color range.
5. **Output integration:** local RTMP server (nginx-rtmp or SRS) + local SRT listener;
   verify connect, disconnect, reconnect, bitrate stats.
6. **Device tests:** camera/screen/audio permission flows, rotation, background/foreground,
   calls/interruptions, Bluetooth route changes, low storage, low battery.
7. **Soak:** 2 h stream + record, memory growth < 5 %, no fd leaks, thermal state logged.
8. **Accessibility:** TalkBack/VoiceOver on every primary flow; contrast and touch targets.
9. **Store pre-flight:** permission declarations, privacy manifest (iOS), data safety
   (Android), GPL source link, screen-capture disclosure.

## 13. Store and compliance checklist

### Google Play

- Foreground service types declared and justified (`camera`, `microphone`, `mediaProjection`).
- `MediaProjection` consent flow and persistent notification.
- `POST_NOTIFICATIONS` runtime request; Android 13+ photo/video permissions if saving.
- Data safety form: video/audio captured, stream destinations, crash logs.
- Privacy policy; account deletion if accounts exist (not in v1).
- 64-bit requirement; target SDK within Play's current window.
- GPL source code link and written offer.

### Apple App Store

- Resolve GPL/App Store legal conflict **before** building the shipping target.
- Usage strings for camera, mic, photo library; ReplayKit disclosure.
- Background modes justification; no misleading "background streaming" claims.
- Export compliance for encryption (TLS) — typically exempt but must be declared.
- Privacy manifest for required-reason APIs; third-party SDK list.
- Review notes explaining screen capture and broadcast behavior.

## 14. Open questions

1. **Branding:** is this a standalone product or an OBS-compatible companion? Affects
   trademark, store listing, and whether scene-collection import is a headline feature.
2. **Android minSdk:** 29 (internal audio, simpler storage) vs 26 (larger reach). Recommend 29.
3. **iOS renderer:** Metal from day one, or GLES to reuse the Android backend? Recommend a
   1-week spike, then decide.
4. **iOS distribution:** is App Store required, or can iOS be sideload/enterprise only?
   This determines whether the GPL conflict is blocking.
5. **Streaming destinations:** which platforms are launch-critical? Twitch/YouTube/custom
   RTMP cover most; SRT/WHIP can follow.
6. **Account/cloud:** v1 local-only, or sign-in + cloud scene sync? Local-only is faster
   and avoids backend scope.
7. **Monetization:** free, one-time, subscription? Affects licensing/Store compliance and
   whether the source offer is in-app.
8. **Team size and timeline:** the estimates above assume 3 engineers; adjust phases
   accordingly.

## 15. First three concrete commits

1. **`build: vendor libobs and add mobile CMake options`** — submodule, `OBS_MOBILE`
   guards, arm64 static build, CI job.
2. **`graphics: add libobs-gles EGL device and swapchain`** — context creation, clear,
   resize, surface lifecycle; renders a solid color to a `SurfaceView`.
3. **`platform/android: add fake camera source and preview`** — NV12 test pattern source,
   scene, `obs_display` draw callback; proves the capture→composite→display path before
   touching Camera2.
