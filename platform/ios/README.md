# iOS platform layer (Phase 3)

This directory holds the iOS-specific backends. It requires macOS + Xcode and is not
built on Linux.

## Planned sources

| File | Implements | Phase |
|---|---|---|
| `capture-camera.mm` | `ios_camera` via `AVCaptureVideoDataOutput` | 3 |
| `audio-mic.mm` | `ios_mic` via `AVAudioEngine` input tap | 3 |
| `encoder-videotoolbox.mm` | H.264/HEVC via `VTCompressionSession` | 3 |
| `encoder-aac.mm` | AAC via AudioToolbox | 3 |
| `objc-bridge.mm` | `core/obs-mobile` ↔ Swift | 3 |
| `app/` | SwiftUI shell | 3 |
| `broadcast-extension/` | ReplayKit `RPBroadcastSampleHandler` | 4 (decision) |

## Build

```sh
cmake -S . -B build-ios \
  -DCMAKE_TOOLCHAIN_FILE=cmake/ios.toolchain.cmake \
  -DOBS_MOBILE_IOS=ON
```

## Known platform limits

- In-app `RPScreenRecorder` captures only while the app is in the foreground.
- System-wide capture requires a Broadcast Upload Extension, which is memory-constrained
  and cannot share the app's libobs instance.
- Background video-only streaming is not guaranteed; background audio is.
- **GPL-2.0-or-later + App Store terms need a legal review before distribution.**
