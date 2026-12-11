# Android platform layer

This directory holds the Android-specific backends, the JNI bridge and the Compose
app. Nothing here is built on the host: the top-level CMake only adds this
directory when `OBS_MOBILE_ANDROID=ON`.

## Sources

| File | Implements | Phase |
|---|---|---|
| `capture-camera.c` | `android_camera` via Camera2 + `AImageReader` (YUV_420_888 → NV12) | 1 |
| `audio-mic.c` | `android_mic` via AAudio at 48 kHz | 1 |
| `jni-bridge.cpp` | `core/obs-mobile` + `core/mobile-display` ↔ Kotlin | 1 |
| `encoder-mediacodec.c` | `mediacodec_h264`, `mediacodec_hevc` | 2 |
| `encoder-aac.c` | `mediacodec_aac` (AAC-LC) | 2 |
| `capture-screen.c` | `android_screen` via MediaProjection + VirtualDisplay | 2 |
| `audio-playback.c` | `android_internal_audio` via AudioPlaybackCapture | 2 |
| `app/` | Kotlin + Jetpack Compose UI, foreground service | 1–2 |

`capture-camera.c`, `audio-mic.c`, `jni-bridge.cpp` and `app/` are the Phase 1
`v0.3.0` scaffold. They have not been compiled yet: the development host has no
Android SDK/NDK. Building them is the Phase 1 device gate.

## Build

The JNI code is packaged as `libobsphone.so`, which Kotlin loads with
`System.loadLibrary("obsphone")`. libobs for `arm64-v8a` must be discoverable
first; see `docs/obs-internals.md` for building it.

```sh
# Pure CMake cross-build (no Gradle):
cmake -S . -B build-android \
  -DCMAKE_TOOLCHAIN_FILE=cmake/android.toolchain.cmake \
  -DOBS_MOBILE_ANDROID=ON \
  -DANDROID_NDK=$ANDROID_NDK_HOME

# App (Android Studio, or a local Gradle 8.11+):
cd platform/android
gradle :app:assembleDebug
```

There is no Gradle wrapper checked in yet; Android Studio generates one when the
project is opened, or run `gradle wrapper` once with a local Gradle install.

Requirements: NDK r27+, `minSdk 29`, `arm64-v8a` only for v1.

## Rules

- No dynamic plugin loading: register everything through
  `obs_mobile_register_modules()`.
- Never assume tight YUV strides; use `AImage_getPlaneRowStride` and
  `AImage_getPlanePixelStride`.
- All engine calls happen on the app's engine `HandlerThread`; JNI only
  translates handles, paths and surfaces.
- Capture and streaming run in a foreground service with the `camera`,
  `microphone` and `mediaProjection` types.
- MediaProjection consent is requested per capture session on Android 14+.
- Stream keys live in the Android Keystore, never in logs or saved state.
