# Phase 0 — feasibility scaffold

**Release:** `v0.2.0`
**Goal:** prove the capture → composite → GLES render → readback path on a host,
without an Android device or a full libobs graphics backend.

## What shipped

| Area | Artifact | Status |
|---|---|---|
| Build | `CMakeLists.txt`, `cmake/options.cmake` with `OBS_MOBILE_*` options | working on Linux |
| Toolchains | `cmake/android.toolchain.cmake`, `cmake/ios.toolchain.cmake` | wired, require NDK/Xcode |
| Engine pin | libobs `33.0.3` gitlink in `third_party/obs-studio` | pinned |
| Mobile API | `core/obs-mobile.h`, `core/mobile-context.c` | startup/config path |
| Module model | `core/module-registry.c` static registry | fake camera registered |
| Fake camera | `platform/host/fake-camera.c` (`mobile_fake_camera`) | async NV12 source |
| Pattern | `platform/common/test-pattern.c` | deterministic, padded strides |
| Renderer proof | `tools/egl-preview/main.c` | offscreen EGL/GLES3, YUV→RGB |
| Tests | pattern golden hash, EGL smoke, source contract | `ctest` |

## How to run

```sh
cmake -S . -B build -DOBS_MOBILE_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure

./build/mobile-egl-preview --frames 3 --out build/frame.ppm
```

`mobile-egl-preview` prints an FNV-1a hash for each rendered frame. It uses
surfaceless EGL when Mesa supports it and falls back to a pbuffer; with no EGL display at
all it exits `77`, which CTest reports as skipped.

![Rendered NV12 test pattern: eight bars with a black marching box](images/phase-0-frame.png)

## What Phase 0 deliberately does **not** do

- It does **not** implement `libobs-gles` (the `graphics_t` vtable). The preview is a
  standalone EGL/GLES3 proof of the shader/texture/FBO path, not a replacement for the
  libobs GL backend.
- It does **not** render through `obs_display` or open a device window.
- It does **not** run Camera2, MediaProjection, AAudio or MediaCodec.
- Android/iOS targets are configured but not built in CI (no SDK/NDK on the host).

Those are Phase 1. Phase 0 exists to de-risk the two things most likely to sink the port:
the NV12/stride contract and the GLES shader path.

## Measurements

Recorded on the development host (x86-64, AMD Radeon Vega 8, Mesa 26.3.1):

| Metric | Result |
|---|---|
| `ctest` | 3/3 passed (`pattern_golden`, `egl_preview`, `source_registration`) |
| EGL | 1.5, surfaceless or pbuffer, OpenGL ES 3.2 |
| 640×360 frame, end to end | 60 frames in 0.565 s ≈ **9.4 ms/frame** (pattern + upload + draw + readback) |
| Frame 0 readback hash | `0x53314465` |
| Pattern frame 0 hash (320×180) | `0xb44acef2` (golden, padded strides) |
| Pattern generator | pure C, no per-frame allocation |

Device measurements (720p30 preview, capture→packet latency, RSS, thermal) are recorded
in Phase 1.

## Exit gate → Phase 1

Phase 1 may start when all of these hold:

1. Host `ctest` is green on the tagged commit.
2. The EGL preview renders the pattern correctly (colour bars, moving box, no channel
   swap, no vertical flip).
3. `mobile_fake_camera` passes the source-contract test and its settings round-trip
   through `obs_data`.
4. The libobs submodule resolves to the `33.0.3` tag.
5. `docs/phase-0.md`, `README.md`, `CHANGELOG.md` and the release notes agree.

## Next phase entry criteria (Phase 1)

- NDK r27+ and an arm64 device or emulator with camera support.
- `libobs-gles` skeleton that creates an EGL context from an `ANativeWindow`.
- Camera2 source and AAudio mic source behind the same `obs_source_info` contract.
- MediaCodec H.264 encoder producing playable MP4 via the FFmpeg muxer.
