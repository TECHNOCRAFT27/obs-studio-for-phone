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
`v0.3.0` scaffold. The native library now compiles for `arm64-v8a` with NDK r27c and the
APP is built as a preview APK (`v0.3.1`); running it on a phone is the Phase 1 device
gate.

## Build

The JNI code is packaged as `libobsphone.so`, which Kotlin loads with
`System.loadLibrary("obsphone")`.

There are two native configurations:

| Configuration | Link libobs? | What works |
|---|---|---|
| preview (default when libobs is missing) | no | EGL/GLES3 surface + NV12 test pattern |
| full engine | yes | Camera2, AAudio, `core/obs-mobile` (needs libobs for the NDK ABI, Phase 2) |

```sh
# Pure CMake cross-build of the native library (no Gradle, no libobs needed):
cmake -S . -B build-android \
  -DCMAKE_TOOLCHAIN_FILE=$ANDROID_NDK_HOME/build/cmake/android.toolchain.cmake \
  -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-29 \
  -DOBS_MOBILE_ANDROID=ON -DOBS_MOBILE_HOST=OFF -DOBS_MOBILE_TESTS=OFF
cmake --build build-android

# App (Android Studio, or a local Gradle 8.11+ with JDK 17+):
cd platform/android
gradle :app:assembleDebug
# -> app/build/outputs/apk/debug/app-debug.apk
```

The app is built against `compileSdk 35`, NDK `27.2.12479018`, CMake `3.31.6` and the
Android Gradle Plugin `8.9.0`. The JNI library for the full engine build needs libobs for
`arm64-v8a` first; see `docs/obs-internals.md` for building it.

There is still no Gradle wrapper checked in; Android Studio generates one when the
project is opened, or run `gradle wrapper` once with a local Gradle install.

Requirements: NDK r27+, `minSdk 23` (Android 6.0), `arm64-v8a` + `armeabi-v7a`. The
preview path only needs EGL and GLES3; the Phase 2 engine build will need Android 8.0
(API 26) for AAudio and will raise the minimum then.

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
