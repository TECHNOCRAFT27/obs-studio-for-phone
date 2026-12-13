# Phase 4 — hardening and store readiness

Status: **partially done.** Items below are what shipped in code; the
device-bound parts (soak, profiling, store submission) still need hardware
time and a signing identity, and remain open.

## Done

- **CI Android build.** `.github/workflows/ci.yml` gains an `android-apk`
  job (JDK 21, SDK 35, NDK 27.2.12479018, Gradle 8.11.1) that builds the
  debug APK on every push/PR and uploads it as an artifact.
- **Clean background behaviour.** `onPause` stops capture, recording and
  streaming (MP4 finalised on stop) and updates the UI; `onDestroy` closes
  the camera session before engine shutdown. No silent background capture.
- **Live stats.** The status line shows recording elapsed + file size and
  streaming elapsed + dropped frames, refreshed once a second from the
  engine thread while active (`mobile_engine_stats_label`).
- **Persisted preferences.** Server URL, video bitrate (presets 1.5/2.5/5
  Mbps, applied live to a running encoder via `AMediaCodec_setParameters`)
  and codec choice persist in `SharedPreferences`. The stream key is
  deliberately never persisted.
- **Registration guards.** Record/stream fail cleanly (no half-created
  objects, no crash) when encoders/outputs are unavailable, instead of
  trusting `obs_*_create` NULL returns.
- **Shutdown hygiene.** Canvas strong refs released, scene item removed
  before its sources, fixing a deferred-destroy race found by the host
  lifecycle test.

## Remaining (needs hardware / release process)

- 2-hour soak on the Redmi Pad SE with thermal + memory profiling;
  long-stream framedrop budget.
- Reconnect chaos testing against a real RTMP server (the output's
  built-in reconnect is untested on device).
- Accessibility pass: TalkBack labels exist via button text; dynamic type
  and dark-mode polish for the Compose shell; VoiceOver on iOS.
- Foreground-service streaming so recording/streaming survive
  backgrounding (the mediaProjection FGS from screen share is the model;
  camera/mic FGS types need their own declaration + disclosure).
- Store assets, privacy policy, data-safety form, screen-capture
  disclosure, GPL source offer; crash reporting (privacy-reviewed, opt-in).
- iOS Broadcast Upload Extension spike (see phase-3.md blockers).

## Exit gate (from the plan)

Not met yet: no soak run or store submission has happened. The code-level
preconditions above are in place so the remaining work is measurement and
release mechanics, mostly device-bound.
