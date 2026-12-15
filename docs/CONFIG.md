# CONFIG.md — build & runtime settings reference

Every setting that matters for building, testing and running this repo,
with the file that owns it. Ground truth was read from
[`CMakeLists.txt`](../CMakeLists.txt), [`cmake/options.cmake`](../cmake/options.cmake),
[`platform/android/app/build.gradle.kts`](../platform/android/app/build.gradle.kts),
[`core/mobile-context.c`](../core/mobile-context.c),
[`platform/android/app/src/main/java/com/technocraft27/obsphone/MainActivity.kt`](../platform/android/app/src/main/java/com/technocraft27/obsphone/MainActivity.kt)
and [`.github/workflows/ci.yml`](../.github/workflows/ci.yml).
For the plain-English overview see [`PROJECT.md`](PROJECT.md).

> Paths below use the repo root as the working directory. This checkout
> lives under a path containing a space
> (`.../mere project/obs-studio-for-phone`); quote paths in shell
> commands when necessary.

## 1. CMake options (`cmake/options.cmake`)

| Option | Type / default | Meaning |
|---|---|---|
| `OBS_MOBILE_ANDROID` | `OFF` | Build the Android target. Requires the NDK toolchain file; configuring with it set but without the toolchain fails with guidance (`cmake/options.cmake:19-25`, pinned by the CI toolchain-check job). |
| `OBS_MOBILE_IOS` | `OFF` | Build the iOS target. Requires macOS + Xcode and `CMAKE_SYSTEM_NAME=iOS`; sources exist but the libobs iOS target does not yet, so the build stays a no-op (see `docs/phase-3.md`). |
| `OBS_MOBILE_HOST` | `ON` | Build host tools and the offscreen EGL preview (`mobile-egl-preview`). Ignored for Android/iOS builds. |
| `OBS_MOBILE_TESTS` | `ON` | Build host tests (`ctest`). Forced `OFF` for Android app builds. |
| `OBS_MOBILE_FAKE_SOURCES` | `ON` | Register the deterministic fake/test-pattern sources. Also emitted as compile definition `OBS_MOBILE_FAKE_SOURCES=1` in the top-level `CMakeLists.txt:13-15` — without it the fake camera silently never registers (the milestone-4 device bug). |
| `OBS_MOBILE_GRAPHICS` | `gles` (cache string: `gles`\|`metal`) | Graphics backend selector. Anything else is a fatal configure error. |
| `OBS_ANDROID_DEPS_DIR` | unset (auto-detected) | Prefix holding the Android FFmpeg/jansson deps. Defaults to `third_party/android-deps/<ANDROID_ABI>` when `include/jansson.h` exists there (`CMakeLists.txt:214-220`). If absent, the Android build falls back to a **preview-only** APK (Phase 1 renderer, no libobs). |

Rules enforced in `cmake/options.cmake`: Android and iOS must be
configured in separate build trees; `OBS_MOBILE_ANDROID=ON` without the
NDK toolchain and `OBS_MOBILE_IOS=ON` without the iOS toolchain are
fatal errors that print the correct reconfigure command.

The Gradle app passes these for the native build
(`platform/android/app/build.gradle.kts:29-37`):

```text
-DOBS_MOBILE_ANDROID=ON  -DOBS_MOBILE_HOST=OFF  -DOBS_MOBILE_TESTS=OFF
```

## 2. Versions — where they live and how to bump them

Three places (plus docs) must agree for a release:

| Location | Current value | Role |
|---|---|---|
| `CMakeLists.txt:4` — `project(... VERSION 0.4.0)` | `0.4.0` | CMake project version (no `-rc` suffix; the suffix lives in the app/module version strings below). |
| `core/mobile-context.c:15` — `#define MOBILE_VERSION "0.4.0-rc.2"` | `0.4.0-rc.2` | String returned by `mobile_version()`, shown in the app title bar via `nativeVersion()`. |
| `platform/android/app/build.gradle.kts:20-21` — `versionCode = 9`, `versionName = "0.4.0-rc.2"` | code `9`, name `0.4.0-rc.2` | Android package version. `versionCode` must increase on every uploaded build; `versionName` is the human-readable label. |

**Bump procedure for a release** (per `PROCESS.md` §4, adapted to the
three locations above):

1. Decide the new version, e.g. `0.4.0` for the Phase 2 gate release
   (drop `-rc.N` once the device gate passes) or `0.4.0-rc.3` for
   another pre-release.
2. Update all three: CMake `VERSION`, `MOBILE_VERSION`, and
   `versionName`; increment `versionCode` by 1 in `build.gradle.kts`.
3. Add a `CHANGELOG.md` entry under the new version and update the
   status/version mentions in `README.md` (badge + "Current" line).
4. Verify the host build and tests (§3), build the APK (§3), commit,
   tag `v<version>` on `main`, push tags, and publish the GitHub
   release with the APK attached:

   ```sh
   git tag -a v0.4.0 -m "Phase 2: libobs engine, camera, recording, RTMP"
   git push origin main --tags
   gh release create v0.4.0 --title "v0.4.0" --generate-notes
   ```

## 3. Build & test commands

### 3.1 Android app (this machine)

Toolchain used here — all present and verified:

| Tool | Path on this machine |
|---|---|
| JDK 21 (Temurin 21.0.13.1) | `~/.local/opt/jdk-21` |
| Gradle 8.11.1 | `~/.local/opt/gradle-8.11.1/bin/gradle` |
| Android SDK | `~/Android/Sdk` (platform `android-35`, build-tools `35.0.0`, CMake `3.31.6`) |
| NDK | `~/Android/Sdk/ndk/27.2.12479018` |
| Android deps (FFmpeg/jansson, arm64) | `third_party/android-deps/arm64-v8a/` (must contain `include/jansson.h` for the full-engine build) |

There is **no Gradle wrapper checked in** (`platform/android/README.md:55-56`);
use the local Gradle directly. `compileSdk`/`targetSdk` 35, NDK
`27.2.12479018`, CMake `3.31.6`, AGP `8.9.0`
(`platform/android/app/build.gradle.kts:9-10,44`).

```sh
cd platform/android
export JAVA_HOME="$HOME/.local/opt/jdk-21"
echo "sdk.dir=$HOME/Android/Sdk" > local.properties
"$HOME/.local/opt/gradle-8.11.1/bin/gradle" :app:assembleDebug
# -> app/build/outputs/apk/debug/app-debug.apk
```

Install/launch on a connected device (same SDK):

```sh
~/Android/Sdk/platform-tools/adb install -r app/build/outputs/apk/debug/app-debug.apk
~/Android/Sdk/platform-tools/adb shell am start -n com.technocraft27.obsphone/.MainActivity
```

Pure-CMake cross-build of the native library only (no Gradle, preview
mode if deps are absent), per `platform/android/README.md:38-43`:

```sh
cmake -S . -B build-android \
  -DCMAKE_TOOLCHAIN_FILE="$HOME/Android/Sdk/ndk/27.2.12479018/build/cmake/android.toolchain.cmake" \
  -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-29 \
  -DOBS_MOBILE_ANDROID=ON -DOBS_MOBILE_HOST=OFF -DOBS_MOBILE_TESTS=OFF
cmake --build build-android
```

### 3.2 Host build & tests (no phone required)

Requirements: CMake 3.25+, C compiler, EGL + GLESv2 (pkg-config),
OBS development headers (`libobs`), Ninja recommended (`README.md:91-114`).

```sh
# Arch: sudo pacman -S --needed cmake gcc pkgconf obs-studio mesa
# Debian/Ubuntu: sudo apt install build-essential cmake pkg-config \
#   libobs-dev libegl1-mesa-dev libgles2-mesa-dev

cmake -S . -B build -G Ninja -DOBS_MOBILE_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure

# Offscreen EGL/GLES3 render of the NV12 fake-camera pattern:
./build/mobile-egl-preview --frames 3 --out build/frame.ppm
```

### 3.3 libobs-host tests (GLES backend milestones 1–5+)

Builds the real pinned libobs 33.0.3 against our `libobs-gles` backend
on the host (`docs/phase-2.md` "Host build notes" / milestone sections).
Vendored `third_party/simde` + `third_party/uthash` are required.

```sh
cmake -S tools/libobs-host -B build-libobs \
    -DSIMDe_INCLUDE_DIR="$PWD/third_party/simde" \
    -DUthash_INCLUDE_DIR="$PWD/third_party/uthash/src"
cmake --build build-libobs
ctest --test-dir build-libobs --output-on-failure
# tests: gles_offscreen, gles_effect, gles_effects, gles_nv12,
#        gles_engine, gles_capture (13/13 host tests at v0.4.0-rc.2)
```

Individually useful targets: `test-gles`, `test-effect`, `test-effects`,
`test-nv12`, `test-engine`, `test-capture`. The shipped-effects check
needs the libobs data dir as an argument:

```sh
./build-libobs/test-effects ./build-libobs/obs-gles/libobs-gles.so \
    third_party/obs-studio/libobs/data
```

## 4. Android app runtime settings

Application ID `com.technocraft27.obsphone` (`build.gradle.kts:13`).

| Setting | Value | Where |
|---|---|---|
| `minSdk` | **29** (Android 10) — Bionic `timespec_get()` and AAudio requirements; the older 32-bit J7 Prime (API 27) is deferred, not supported by engine builds | `build.gradle.kts:18` |
| `compileSdk` / `targetSdk` | 35 | `build.gradle.kts:9,19` |
| ABIs shipped | `arm64-v8a`, `armeabi-v7a` (`abiFilters`) | `build.gradle.kts:26` |
| Video encoder default | **2.5 Mbps** (`2500000`) | `platform/android/encoder-mediacodec.c:31` (`MC_DEFAULT_BITRATE`), `jni-bridge.cpp:280` |
| Audio encoder default | **128 kbps** (`128000`), AAC-LC 48 kHz stereo | `encoder-mediacodec.c:32` (`MC_DEFAULT_AUDIO_BITRATE`), `jni-bridge.cpp:281` |
| Bitrate presets in UI | 1.5 / 2.5 / 5 Mbps, applied live to a running encoder via `AMediaCodec_setParameters` | `MainActivity.kt:565-587` |
| Codec choice | `h264` (default) or `hevc`, falls back to H.264 when the device has no HEVC encoder; applies to the next recording/stream | `MainActivity.kt:590-604`, `docs/phase-5.md` |
| Recording output | Timestamped MP4 (`obs-yyyyMMdd-HHmmss.mp4`) in `Movies/recordings/` via `getExternalFilesDir(DIRECTORY_MOVIES)/recordings` | `MainActivity.kt:94-99` |
| Streaming | RTMP and RTMPS both supported: librtmp built `CRYPTO=1` + `USE_MBEDTLS=1` with pinned mbedTLS 3.6.8 static libs (`tools/android-deps/build-mbedtls.sh`; device smoke test pending) | — |
| Background behaviour | Foreground-only by design: `onPause` stops capture, recording and streaming cleanly (MP4 finalised on stop). A camera/mic foreground service for background streaming is Phase 4 work; the screen-share `mediaProjection` FGS exists | `MainActivity.kt:620-642`, `docs/phase-4.md` |

### Persisted preferences — `SharedPreferences "obsphone"`

File opened with `getSharedPreferences("obsphone", MODE_PRIVATE)`
(`MainActivity.kt:92`):

| Key | Type | Default | Notes |
|---|---|---|---|
| `server_url` | String | `rtmp://192.168.1.10/live` | RTMP server URL, saved on every edit (`MainActivity.kt:80,543`). |
| `video_bitrate` | Int (bps) | `2500000` | One of the 1.5/2.5/5 Mbps presets (`MainActivity.kt:82,271,580`). |
| `codec` | String | `"h264"` | `"h264"` or `"hevc"` (`MainActivity.kt:272,594-598`). |
| stream key | — | — | **Never persisted.** Held in memory only for the activity's lifetime, entered in a masked field (`MainActivity.kt:77-81,552`). Re-enter it each session. |

## 5. CI summary (`.github/workflows/ci.yml`)

Triggers: push to `main`, pull requests, manual dispatch
(`workflow_dispatch`). Three jobs, all on `ubuntu-24.04`:

| Job | What it does |
|---|---|
| `host` ("host build and tests") | Installs `libobs-dev`, Mesa EGL/GLES, SIMDe etc.; configures with `-DOBS_MOBILE_TESTS=ON -DCMAKE_BUILD_TYPE=RelWithDebInfo`; builds; runs `ctest`; runs the `mobile-egl-preview` smoke test (2 frames → `build/frame.ppm`) and uploads the golden frame as an artifact. |
| `android-apk` ("android APK build") | Recursive submodule checkout; JDK 21 (Temurin); Android SDK platform 35 + build-tools 35.0.0 + NDK `27.2.12479018`; Gradle 8.11.1; writes `sdk.dir` to `local.properties` and runs `gradle assembleDebug --no-daemon` in `platform/android`; uploads `app-debug.apk` as an artifact. This is a **preview-mode** APK (CI has no Android FFmpeg/jansson deps prefix), so it proves wiring, not the full engine. |
| `android-toolchain-check` | Negative test: configuring with `-DOBS_MOBILE_ANDROID=ON` and no NDK toolchain **must fail**; the job fails if configure unexpectedly succeeds. |

No iOS/macOS job and no device farm exist yet (`docs/phase-3.md`, `PROCESS.md` §6).

## 6. Troubleshooting

| Symptom | Likely cause | Fix |
|---|---|---|
| App crashes instantly on launch (worked in rc.2, broke in rc.1) | **SONAME / DT_NEEDED mismatch.** In rc.1 `libobs.so`/`libobs-gles.so` were built with `NO_SONAME`, so dependents recorded the absolute build-machine path in `DT_NEEDED` and the on-device loader looked for the library at that path instead of in the APK (`tools/libobs-android/CMakeLists.txt:146-161`, `CHANGELOG.md` 0.4.0-rc.2). | Fixed already: both targets declare `SONAME "libobs.so"` / `SONAME "libobs-gles.so"` matching the packaged file names. Verify any rebuilt `.so` before packaging (next row). |
| Suspect a library-name problem in a fresh build | Wrong/missing SONAME, or a `DT_NEEDED` entry containing a path. | Inspect with readelf: `readelf -d <build>/libobs.so \| grep -E 'SONAME\|NEEDED'` must show `SONAME libobs.so`; `readelf -d <build>/libobsphone.so \| grep NEEDED` must list plain names (`libobs.so`, `libobs-gles.so`, `libandroid`, …) with **no `/` path**. Rebuild if a path appears — check the `SONAME` properties in `tools/libobs-android/CMakeLists.txt:152-161` are intact. |
| `OBS_MOBILE_ANDROID=ON requires the NDK toolchain` at configure time | Android configured without `CMAKE_TOOLCHAIN_FILE`. | Reconfigure exactly as the error (and §3.1) prints: add `-DCMAKE_TOOLCHAIN_FILE=$HOME/Android/Sdk/ndk/27.2.12479018/build/cmake/android.toolchain.cmake`. CI's `android-toolchain-check` job guards this message. |
| APK installs but shows only the test pattern / "preview build", no Record/Go-live | Preview-only build: `OBS_ANDROID_DEPS_DIR` not found, so libobs was not linked (`CMakeLists.txt:248-254`). | Ensure `third_party/android-deps/arm64-v8a/include/jansson.h` exists (or pass `-DOBS_ANDROID_DEPS_DIR=<prefix>`), then rebuild. The engine build is the one with `OBS_MOBILE_WITH_LIBOBS=1`. |
| "Problem parsing the package" on an old phone | Engine APK needs Android 10+ (`minSdk 29`) and a 64-bit userspace story; the 0.3.x preview APKs (`minSdk 23`, both ABIs) were the ones for 2016–2018 devices such as the J7 Prime. | Use an Android 10+ device for `v0.4.0-rc.2`, or fall back to a `v0.3.x` preview APK on the old hardware (`CHANGELOG.md` 0.3.4). |
| Camera chip says "permission denied", preview stays on the test pattern | Camera/mic permission not granted (by design: deny = pattern). | Grant CAMERA + RECORD_AUDIO in the permission dialog or Settings → Apps → OBS Phone → Permissions, then tap **Restart camera**. |
| Recording/streaming stops when the app is backgrounded | By design (foreground-only): `onPause` stops capture/record/stream and finalises the MP4 (`MainActivity.kt:620-642`). Android blocks background camera access. | Keep the app in the foreground. Background streaming via a camera/mic foreground service is Phase 4 work (`docs/phase-4.md`). The file saved so far is still valid. |
| `rtmps://` URL fails / stream never connects | Certificate not trusted (self-signed server, wrong CA path) or server not speaking TLS. | Use a publicly-trusted cert or install the test CA (see RTMPS trust decision in docs/ROADMAP.md); plain `rtmp://` still works for LAN testing. |
| Black preview after rotating the phone (old builds ≤0.3.4) | One frame drawn while the window was still committing new buffers was discarded, and a still preview never redrew (`CHANGELOG.md` 0.3.5). | Fixed in 0.3.5+ (frame redrawn at 0/120/400 ms after a surface change); if seen on rc.2, tap **Restart camera** and report it with the device model. |
| `eglInitialize failed (0x3008)` in the status line / logcat (tag `obsphone`) | `EGL_NOT_INITIALIZED`: the Android platform display handle was rejected (fixed in 0.3.4 with a default-display fallback + one retry). | On current builds, restart the app; if it persists, capture `adb logcat` (tag `obsphone`) and the GPU string from the status line for a device report (`docs/device-test-report.md`). |
| Host `ctest` failures in `gles_*` / `egl_preview` with code 77 | Test skipped: no usable EGL/GLES context on this host (surfaceless EGL and pbuffer both unavailable). `SKIP_RETURN_CODE 77` is configured in the top-level `CMakeLists.txt`. | Run on a Mesa host with surfaceless EGL (CI's `host` job does this); a skip is not a failure. |
| Setting `stream key` disappears after closing the app | Expected: the key is **never persisted**, only held in memory. | Re-enter it each session. Server URL, bitrate and codec *do* persist (§4). |
