# OBS Studio for Phone

Native mobile streaming studio built on **libobs** — OBS scenes, sources, filters and
transitions, with camera / screen / mic capture, hardware encoding, RTMP and local
recording. **Android first**, iOS later.

[![License: GPL-2.0-or-later](https://img.shields.io/badge/license-GPL--2.0--or--later-blue.svg)](LICENSE)
[![Status: Phase 2](https://img.shields.io/badge/status-Phase%202%20engine%20bring--up-orange.svg)](docs/phase-2.md)
[![Engine: libobs 33.0.3](https://img.shields.io/badge/engine-libobs%2033.0.3-green.svg)](docs/obs-internals.md)

> **Status:** Phase 2 engine bring-up. Phase 1 shipped a working Android preview: the
> renderer, shader translation, NV12 conversion and display pipeline are host-tested, and
> the **preview APK renders correctly on a Redmi Pad SE** — colour bars, moving box, live
> GPU line ([report](docs/device-test-report.md)). Phase 2 has started: libobs 33.0.3 now
> loads our `libobs-gles` backend, compiles OBS effects to GLSL ES, converts a real NV12
> frame with `format_conversion.effect`, and renders it through `obs_display` in a full
> engine run on the development host ([phase notes](docs/phase-2.md)); that engine is in
> the Android build and is **waiting for its first phone report**. Milestones 5–7 are
> code-complete: camera/mic capture with upright rotation, MediaCodec H.264/AAC
> recording to MP4, and RTMP streaming — host-tested and APK-building, device report
> pending. No store-ready app yet.

## Try it on a phone

1. Open the [latest release](https://github.com/TECHNOCRAFT27/obs-studio-for-phone/releases/latest)
   on the phone and download the newest `obs-phone-*.apk`.
2. Tap the file and allow installs from that app when Android asks.
3. Open **OBS Phone** and tap **Test pattern**.

Expected: eight colour bars (white, yellow, cyan, green, magenta, red, blue, black), a
black box that moves on each tap, and a status line with your GPU name. The released
preview runs on Android 6.0+ (`minSdk 23`), on 64-bit and 32-bit ARM phones; engine builds
in progress require Android 10+ (`minSdk 29`). A screenshot is the most useful
feedback — see [`docs/obs-for-phone-explained.pdf`](docs/obs-for-phone-explained.pdf) for
the one-page version of this, and
[`docs/device-test-report.md`](docs/device-test-report.md) for what has been confirmed on
hardware so far.

## Why this exists

OBS Studio has no official mobile app. Its engine, **libobs**, is already platform
abstracted at the right seams: a pluggable graphics module, `obs_source_info`,
`obs_encoder_info`, `obs_output_info`, and a JSON scene/data model. Reimplementing that
would take years and would lose OBS scene-collection compatibility.

This project ports the engine and replaces the desktop-only layers:

| Keep from OBS | Replace for phone |
|---|---|
| Scene graph, groups, transforms, filters, transitions | Qt 6 desktop frontend → Jetpack Compose / SwiftUI |
| `obs_data`, properties, scene-collection JSON | X11/Wayland/V4L2/Pulse → Camera2, MediaProjection, AAudio |
| Encoder / output / service contracts, RTMP + FFmpeg muxing | Desktop GL/GLSL → GLES 3 / Metal |
| `obs_source_info` capture model | x264/NVENC/QSV → MediaCodec / VideoToolbox |

Read the full study and plan:

| Document | Contents |
|---|---|
| [`docs/obs-internals.md`](docs/obs-internals.md) | Evidence-based study of the local OBS 33.0.3 install: ABI, modules, object model, desktop assumptions that break on mobile. |
| [`docs/phone-plan.md`](docs/phone-plan.md) | v1 scope, ADRs, target architecture, repo layout, build system, phases, work breakdown, risks, store compliance. |
| [`docs/mobile-api-mapping.md`](docs/mobile-api-mapping.md) | Concrete C API and code sketches: camera/screen/audio sources, MediaCodec/VideoToolbox encoders, output wiring, GLES and effect porting. |
| [`docs/phase-0.md`](docs/phase-0.md) | What Phase 0 builds, how to run it, and the exit gate. |
| [`docs/phase-1.md`](docs/phase-1.md) | Android core: renderer library, shader translation, capture scaffold, measurements, device gate. |
| [`docs/phase-2.md`](docs/phase-2.md) | Engine bring-up: libobs on the host and on Android, `libobs-gles`, milestone order and exit gate. |
| [`docs/rea-setup.md`](docs/rea-setup.md) | Ghidra 12.2 + JDK 25 setup and REA decompilation commands. |
| [`docs/rea-findings.md`](docs/rea-findings.md) | Decompiled libobs encoder/output/display/module paths and the EGL/GLSL split. |
| [`PROCESS.md`](PROCESS.md) | Branch, phase and release process (every phase ends in a GitHub release). |
| [`CHANGELOG.md`](CHANGELOG.md) | Release history. |

## Phase roadmap

Each phase ends with a tagged GitHub release. See [`PROCESS.md`](PROCESS.md).

| Phase | Deliverable | Release |
|---|---|---|
| Planning | Architecture study and code plan | `v0.1.0` |
| 0 | Host EGL preview + fake camera source + mobile CMake options | `v0.2.0` |
| **1** | **EGL/GLES3 renderer library, GLSL ES translation, Camera2 + AAudio sources, JNI + Compose shell** | **`v0.3.0`** |
| 2 | `libobs-gles` backend, MediaCodec MP4 recording, RTMP streaming, screen capture, scene editor | `v0.4.0` |
| 3 | iOS v1: Metal/GLES, AVFoundation, VideoToolbox, SwiftUI | `v0.5.0` |
| 4 | Hardening, accessibility, store readiness | `v0.6.0` |
| 5 | v1.1: SRT, WHIP, HEVC/AV1, replay buffer, remote control | `v0.7.0` |

## Quick start (host, no phone required)

Requirements: CMake 3.25+, a C compiler, EGL + GLES 3, and the OBS development headers.

```sh
# Arch
sudo pacman -S --needed cmake gcc pkgconf obs-studio mesa

# Debian/Ubuntu
sudo apt install build-essential cmake pkg-config libobs-dev libegl1-mesa-dev \
                 libgles2-mesa-dev

git clone --recurse-submodules https://github.com/TECHNOCRAFT27/obs-studio-for-phone.git
cd obs-studio-for-phone

cmake -S . -B build -G Ninja -DOBS_MOBILE_TESTS=ON
cmake --build build

# Offscreen EGL/GLES3 render of the NV12 fake-camera pattern
./build/mobile-egl-preview --frames 3 --out build/frame.ppm

# Pure pattern / golden hash test
ctest --test-dir build --output-on-failure
```

`mobile-egl-preview` runs without a window server where Mesa supports surfaceless EGL,
and falls back to a pbuffer. It prints an FNV-1a hash per frame, so it doubles as a
golden render test in CI.

## Repository layout

```
core/                  Qt-free mobile orchestration API + preview display pipeline (C)
gfx/                   EGL context, GLES3 NV12 renderer, GLSL ES translator (C)
platform/common/       Shared test-pattern and YUV420_888→NV12 conversion
platform/host/         Host fake camera source (obs_source_info)
platform/android/      Camera2, AAudio, JNI bridge, Compose app (OBS_MOBILE_ANDROID)
platform/ios/          AVFoundation, ReplayKit, VideoToolbox (Phase 3)
tools/egl-preview/     Offscreen EGL/GLES3 preview harness
tests/                 Host unit tests and golden frames
third_party/obs-studio Pinned libobs 33.0.3 submodule
docs/                  Study, plan, API mapping, phase notes
```

## Licensing

This project is **GPL-2.0-or-later**, because it links libobs. Distribution requires the
complete corresponding source. FFmpeg must be built **LGPL-2.1+ only** (no `--enable-gpl`,
no `--enable-nonfree`, no x264/x265). iOS App Store distribution needs a legal review of
the GPLv2 "no additional restrictions" conflict **before** shipping.

"OBS" and the OBS logo are trademarks of the OBS Project. This is an independent project,
not an official OBS product.
