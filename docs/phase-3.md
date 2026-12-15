# Phase 3 — iOS v1

Status: **paused by owner decision (no Mac available). Sources written and saved, not built.** The
development environment for this repository is Linux (no macOS/Xcode), and
`libobs` has no iOS build wiring yet, so nothing here is device-verified.
This document records exactly what exists and what the macOS-side work is.

## What exists

| Piece | File | State |
|---|---|---|
| Camera source | `platform/ios/capture-ios.mm` (`ios_camera`) | AVFoundation NV12 capture → shared YUV→NV12 converter → `obs_source_output_video2` |
| Mic source | same file (`ios_mic`) | AVAudioEngine tap → `obs_source_output_audio` (float planar/interleaved by engine format) |
| Video encoder | `platform/ios/encoder-videotoolbox.mm` (`ios_videotoolbox_h264`, `..._hevc`) | VTCompressionSession, AVCC→Annex-B, parameter sets as extra data |
| Audio encoder | same file (`ios_audiotoolbox_aac`) | AudioConverter pull-model AAC-LC, magic cookie as extra data |
| Bridge | `platform/ios/ios-bridge.mm`, `OBSPhoneBridge.h` | C API mirroring the Android JNI surface over `core/obs-mobile` |
| SwiftUI shell | `platform/ios/app/` | Preview placeholder + camera/record/stream controls, key never persisted |
| Registration | `core/module-registry.c` (`__APPLE__` branch), `core/mobile-context.c` (source IDs) | Camera/mic/encoders registered when built for Apple platforms |
| CMake | `platform/ios/CMakeLists.txt` | Builds the sources when a `libobs` target exists; no-op elsewhere |

Rotation: the capture connection is set to portrait orientation where the
OS supports it (legacy `videoOrientation`, iOS 17+ `videoRotationAngle` to
follow). ReplayKit screen capture and background audio/interruption
handling from the plan are **not** implemented yet.

## The two blockers before this runs

1. **libobs for iOS.** `tools/libobs-android` is the template: a minimal
   platform layer (no X11/AppKit), `-Wl,-z,undefs`-equivalent undefined
   symbol tolerance, vendored FFmpeg/jansson deps for the iOS ABI. The
   obs-outputs sources already built for Android should port directly.
2. **Graphics backend spike (decision pending).** Options from the plan:
   - `libobs-gles` over `CAEAGLLayer` via an EGL-to-EAGL shim (reuses the
     tested GLES backend; OpenGL ES is deprecated but still present), or
   - `libobs-metal` from scratch (the `device-exports.h` surface implemented
     on Metal — weeks of work, no shader-parser reuse).
   `ios-bridge.mm` currently asks for `libobs-gles`; `mobile_ios_attach_display`
   will fail until one of these lands. Capture/encode paths can be tested
   headlessly first, exactly like the Android milestone order.

## macOS bring-up checklist

1. `cmake -S . -B build-ios -DOBS_MOBILE_IOS=ON -DCMAKE_SYSTEM_NAME=iOS ...`
   once the libobs iOS target exists; fix compile errors in the three
   `.mm` files (they have never seen a compiler).
2. Generate/select the graphics backend (spike above), then attach the
   preview `UIView`'s layer in `ContentView`.
3. Request camera/mic permissions (`AVCaptureDevice.authorizationStatus`),
   copy libobs effect files into the app bundle at build time.
4. Record to Documents, verify MP4 playback; stream to a local RTMP server.
5. Legal review of GPLv2/App Store (§11 of the phone plan) before any
   distribution work — unchanged and still required.

## Exit gate (from the plan)

Same core feature set as Android v1 minus system-wide screen capture and
internal audio, on two iPhones. Not met: blocked on the two items above.
