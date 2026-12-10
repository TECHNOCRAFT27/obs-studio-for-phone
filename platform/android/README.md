# Android platform layer (Phase 1–2)

This directory holds the Android-specific backends. Nothing here is built on the host.

## Planned sources

| File | Implements | Phase |
|---|---|---|
| `capture-camera.c` | `android_camera` via Camera2 + `AImageReader` (YUV_420_888 → NV12) | 1 |
| `audio-mic.c` | `android_mic` via AAudio at 48 kHz | 1 |
| `encoder-mediacodec.c` | `mediacodec_h264`, `mediacodec_hevc` | 1 |
| `encoder-aac.c` | `mediacodec_aac` (AAC-LC) | 1 |
| `jni-bridge.cpp` | `core/obs-mobile` ↔ Kotlin | 1 |
| `capture-screen.c` | `android_screen` via MediaProjection + VirtualDisplay | 2 |
| `audio-playback.c` | `android_internal_audio` via AudioPlaybackCapture | 2 |
| `app/` | Kotlin + Jetpack Compose UI, foreground service | 1–2 |

## Build

```sh
cmake -S . -B build-android \
  -DCMAKE_TOOLCHAIN_FILE=cmake/android.toolchain.cmake \
  -DOBS_MOBILE_ANDROID=ON \
  -DANDROID_NDK=$ANDROID_NDK_HOME
```

Requirements: NDK r27+, `minSdk 29`, `arm64-v8a` only for v1.

## Rules

- No dynamic plugin loading: register everything through
  `obs_mobile_register_modules()`.
- Never assume tight YUV strides; use `AImage_getPlaneRowStride` and
  `AImage_getPlanePixelStride`.
- Capture and streaming run in a foreground service with the `camera`,
  `microphone` and `mediaProjection` types.
- MediaProjection consent is requested per capture session on Android 14+.
- Stream keys live in the Android Keystore, never in logs or saved state.
