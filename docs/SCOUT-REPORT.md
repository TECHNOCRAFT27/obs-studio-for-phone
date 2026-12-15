# REPO SCOUT — OBS Studio for Phone (libobs 33.0.3, GPL-2.0-or-later)

Date: 2026-12-15 · Scope: read-only web/GitHub hunt; nothing copied into the project, nothing committed.
External clones used only for inspection live in `/tmp/opencode/scout/` (outside the repo).

## Method & caveats
- `websearch` failed HTTP 402 (quota); scouting used GitHub web search pages, the GitHub REST API, repo HTML (stars), and shallow `git clone --filter=blob:none` inspection.
- **License verdicts are based on the actual LICENSE/COPYING file at HEAD** (first lines quoted below), not just GitHub's SPDX tag (the two agreed in all checked cases).
- Star counts are GitHub HTML values at scout date (2026-12-15); they drift.
- Scout did **not** build or run any candidate. README claims by 1-star/new repos are treated as unverified; only mechanisms confirmed in source files are cited as fact.
- Legal coordination baseline (project = **GPL-2.0-or-later**):
  - MIT / Apache-2.0 / BSD → **safe to borrow** with copyright/license notice (+ Apache NOTICE / change marking).
  - GPLv2 text file alone ≠ "or later" grant: per-file source headers govern. Where no explicit grant was found in sampled headers, verdict is **ideas only until legal verifies**.
  - LGPL-2.1 → reimplement, or keep as a separate dynamically-linked library; legal review before pasting into the GPL monolith.
  - No license file → all rights reserved → **ideas only, DO NOT USE code**.

## Pain-point map (P1 black preview · P2 MediaCodec quirks · P3 RTMP reliability · P4 16KB/Play · P5 MediaProjection · P6 replay buffer · P7 iOS libobs/Metal)

| Pain | Best sources |
|---|---|
| P1 black camera/preview | RootEncoder, Vivid (camera guards/probes), kuromi04 (dual-cam HAL bypass), librestreaming (ideas) |
| P2 MediaCodec per-SoC | NexusIRL `EncoderCapabilities.kt`, panggung recreate-per-attempt, RootEncoder `VideoEncoder.java`, Vivid instrumented encoder tests |
| P3 RTMP/RTMPS + reconnect | Moblin ABR algorithms (MIT), NexusIRL/Vivid Android ports, obs-studio `rtmp-stream.c` lifecycle, RootEncoder clients |
| P4 16KB alignment | skyhigh-16kb-doctor (Apache), is16kbready (MIT), android-16kb-fix (MIT) |
| P5 MediaProjection rotation/background | RootEncoder rotation example + `ScreenService.kt`, panggung `ScreenCapture.kt`, googlesamples ScreenCapture (baseline only) |
| P6 Replay buffer | replay-buffer-pro (design), obs-studio replay-buffer save events |
| P7 iOS libobs/Metal | **Negative finding** — see §7 note. Closest public work: Moblin (Metal effects + ReplayKit, not libobs) |

---

## 1. RootEncoder — `pedroSG94/RootEncoder`
- **URL:** https://github.com/pedroSG94/RootEncoder · ★3,078 · 951 forks · pushed 2026-11-25 (active) · Kotlin/Java
- **LICENSE (verified file):** `LICENSE.txt` = **Apache License 2.0** → ✅ **SAFE TO BORROW** (include license text, mark changes; carry any upstream NOTICE).
- **What:** Android live-streaming encoder library pushing to RTMP/RTSP/SRT/UDP/WHIP with Camera2/GL filter pipeline.
- **Helps:**
  - P1/P2: `encoder/.../video/VideoEncoder.java` — Surface-input `MediaCodec` setup (`KEY_COLOR_FORMAT`, `KEY_BIT_RATE`, `KEY_FRAME_RATE`, `KEY_I_FRAME_INTERVAL`, `KEY_BITRATE_MODE`, commented `KEY_PROFILE`/`KEY_LEVEL` per API), GL render/filter chain feeding both preview and encoder (rotation/flip filters). Borrow the encoder-config probing order and error handling patterns; our libobs MediaCodec *encoder plugin* can mirror its capability checks in C via NDK `AMediaCodec`.
  - P3: `rtmp/` module (AMF, FLV packetizers `FlvPacket`, `RtmpStream`) + `common/ConnectionFailed.kt` callback model — study FLV timestamp/chunking and connection-failure surfacing to harden our libobs RTMP output wrapper (we keep libobs output as transport, borrow the state/callback discipline).
  - P5: sample app `app/.../rotation/` (RotationActivity/Fragment, `ScreenOrientation.kt`) reacts to rotation on the fly; `app/.../screen/ScreenService.kt` streams the screen from a **foreground service in background** — the modern Android 14+ pattern (FGS type `mediaProjection`) that googlesamples lacks.
- **Maintenance:** actively maintained major library; high fork count = battle-tested. Note bundled third-party deps have their own licenses — check per-module.

## 2. Moblin — `eerimoq/moblin`
- **URL:** https://github.com/eerimoq/moblin · ★806 · pushed 2026-12-14 (very active) · Swift (iOS)
- **LICENSE (verified file):** `LICENSE` = **MIT**, ©2023 Erik Moqvist → ✅ **SAFE TO BORROW** (MIT notice). Swift can't drop into our C++, but algorithms port cleanly.
- **What:** Free/open-source iOS IRL streaming app: RTMP/RTMPS/SRT/SRTLA/RIST/WHIP, multi-camera, chat overlays, OBS remote control.
- **Helps:**
  - P3: three adaptive-bitrate controllers (`Moblin/Media/AdaptiveBitrate/AdaptiveBitrate{,RistExperiment,SrtBelabox,SrtFight}.swift` + `Util/BitrateStats.swift`) — fast/slow ABR window logic is the reference design NexusIRL/Vivid ported. Port the *algorithm* (throughput sampling windows, step limits, recovery ramps) into our C++ output/stats layer.
  - P7 (closest public iOS work, **not** libobs): Metal is used for video *effects* (`VideoEffects/**/*.metal`, `VideoEffectsProcessor.swift`), capture via AVFoundation/VideoToolbox/HaishinKit. Screen capture via ReplayKit broadcast-upload extension (`Moblin Screen Recording/SampleHandler.swift`) — the iOS analog of Android background capture.
- **Maintenance:** single prolific maintainer, frequent pushes; production app on the App Store.

## 3. Vivid — `thoser666/Vivid` (Android port of Moblin)
- **URL:** https://github.com/thoser666/Vivid · ★29 · last commit 2026-12-13 · Kotlin
- **LICENSE (verified file):** `LICENSE` = **MIT**, ©2025-26 thoser666 → ✅ **SAFE TO BORROW**, but retain Moblin's MIT notice too if translated Moblin logic is kept (it's a declared port).
- **What:** Full Android IRL broadcaster modelled on Moblin: multi-camera, SRTLA bonding, Twitch chat overlay, OBS control feature module.
- **Helps:**
  - P1: `feature-streaming/.../CameraSessionGuard.kt`, `CameraErrorProbe.kt`, `CameraErrorDiagnostics.kt`, `Camera2PreviewControls.kt` — a camera-session watchdog/diagnostics design aimed exactly at dead/black preview states on tablets. Mine the *detection* logic (frame-starvation timeouts, session re-open policy).
  - P2: `domain/.../EncoderPreset.kt` (+tests) and instrumented tests `HardwareVideoEncoder.kt`, `KeyframeIntervalInstrumentedTest.kt`, `EncoderBitrateInstrumentedTest.kt` — encoder preset tables and on-device keyframe/bitrate verification harness to imitate.
  - P3/P5: `domain/.../AdaptiveBitrateController.kt` (+unit tests), `StreamingService.kt` foreground-service background streaming.
- **Maintenance/caution:** new, fast-moving, largely single-author; parity claims unverified by scout. Treat code as a parts bin, not a base to fork.

## 4. NexusIRL — `mesmerize08/NexusIRL`
- **URL:** https://github.com/mesmerize08/NexusIRL · ★3 · pushed 2026-11-15 · Kotlin
- **LICENSE (verified files):** `LICENSE` = **MIT** + `NOTICE` crediting Moblin (MIT, Erik Moqvist) → ✅ **SAFE TO BORROW** (keep both notices).
- **What:** Android IRL streamer ported from Moblin with SRTLA bonding, RTMP/RTMPS, adaptive bitrate, OBS remote control.
- **Helps:**
  - P2 (best single file found): `media/pipeline/.../EncoderCapabilities.kt` probes `MediaCodecList(REGULAR_CODECS)`, filters hardware encoders, checks `supports(width,height,fps)` and CBR/VBR/bitrate-mode support per codec — a clean template for our per-SoC encoder selection/quirks table. Companion `EncoderRateControlProbe.kt` (androidTest) and `EncoderBitrate.kt` tests.
  - P3: `transport/abr/AdaptiveBitrate{,SrtBelabox,SrtFight}.kt` (+tests) = Kotlin ports of Moblin's ABR; `transport/rtmp/{RtmpStream,Amf,Flv}.kt`; `core/websocket/ReconnectingWebSocket.kt`; README describes auto-switching OBS to a BRB scene while the phone stream reconnects — a nice reconnect UX pattern for our obs-websocket integration.
- **Maintenance/caution:** tiny/new; README device claims (e.g. Galaxy S26 soak tests) are self-reported, not verified.

## 5. kuromi04/obsAndroidbykuromi04 — direct libobs-Android competitor
- **URL:** https://github.com/kuromi04/obsAndroidbykuromi04 · ★1 · created/pushed 2026-12-13 · Java + native libobs
- **LICENSE (verified file):** `COPYING` = GPLv2 text → ⚠️ **IDEAS ONLY for now**: sampled source header (`CameraController.java`) showed **no explicit "or later" grant**; legal must confirm per-file grants/provenance (parts derived from obs-studio may carry their own headers) before any borrowing.
- **What:** "Native OBS Studio for Android ARM64 (libobs + EGL/GLES 3.2 + MediaCodec zero-copy)" with DualCam and a Termux/scrcpy bridge.
- **Helps:**
  - P1: `CameraPairRegression.java` (test) and `CameraController.java` (dual-camera selection, crop-rect zoom math, fps clamping 60→30). README claims some vendor HALs block concurrent dual-camera (black frames) and works around it via scrcpy's hidden virtual display + the OEM dual-video mode + `termux-bridge/dualcam_hw.sh` feeding `udp://127.0.0.1:5000/5001` with `hw_decode` — creative fallback/diagnostic idea, but Termux/scrcpy dependency likely unsuitable for a shipped Play app.
  - P2/P5: `android_mediacodec_h264` zero-copy GPU→MediaCodec profile; hidden-virtual-display capture trick.
- **Maintenance/caution:** 2 days old at scout time, 1 star. Highest hype-to-evidence ratio of the set; verify everything independently.

## 6. panggung-studio — `a-clowndev/panggung-studio` (direct libobs 33 competitor)
- **URL:** https://github.com/a-clowndev/panggung-studio · ★1 · pushed 2026-11-27 · Kotlin + C
- **LICENSE (verified file):** `LICENSE` = GPLv2 text → ⚠️ **IDEAS ONLY / reimplement** (same grant caveat as §5; sampled `ScreenCapture.kt` header had no explicit grant).
- **What:**libobs 33 + GLES 3.2 + hardware MediaCodec studio (claimed H.264/HEVC-10bit/AV1, SRT output, obs-websocket v5, PiP floating hub). Only the two mechanisms below were file-verified; other README claims were not.
- **Helps (file-verified):**
  - P2: `native/android-plugins/android-mediacodec.c:93-115` — **recreates `AMediaCodec` per attempt** because a failed `configure()` leaves MediaCodec in Error state, cycling color-format and bitrate-mode candidates (`AMediaCodec_createEncoderByType`, `KEY_*` setup). This is a directly implementable fallback loop for our encoder source.
  - P5: `app/.../capture/ScreenCapture.kt` — single persistent `VirtualDisplay` per MediaProjection authorization, **proportional aspect-preserving resize + `DisplayManager.DisplayListener` orientation sync** (explicitly to kill black letterbox bars), Android 14+ `onCapturedContentResize` callback registered before `createVirtualDisplay`. Directly relevant to tablet rotation/black-frame pain.
  - P3: `tests/srt_reconnect_e2e_test.py` — reconnect end-to-end test harness pattern worth imitating for RTMP.
- **Maintenance/caution:** one burst (Nov 2026), no pushes since; 1 star; assume README overclaims until proven in code.

## 7. librestreaming — `lakeinchina/librestreaming`
- **URL:** https://github.com/lakeinchina/librestreaming · ★956 · last push 2020-08-03 (dormant) · Java/C
- **LICENSE (verified file):** `COPYING.txt` = **LGPL-2.1** → ⚠️ **CONDITIONAL — ideas/reimplement preferred.** Pasting LGPL code into the GPL monolith needs legal review; safe routes are (a) reimplement algorithms, or (b) keep as separate dynamically-linked library with LGPL notices + relinkability.
- **What:** Android RTMP streaming library: GPUImage-style filters, MediaCodec HW encode, native librtmp sender.
- **Helps:** P1/P2 `core/MediaCodecHelper.java`, `model/MediaCodecGLWapper.java`, hard/soft video filter chains with rotation/flip (`filter/hardvideofilter/*`); P3 `rtmp/RESRtmpSender.java` + JNI `libresrtmp.c` (bundled librtmp has its own `COPYING`). Good provenance-clean reference for surface-encoder plumbing.
- **Maintenance:** dormant since 2020 — archival value only.

## 8. WSLiveDemo — `WangShuo1143368701/WSLiveDemo`
- **URL:** https://github.com/WangShuo1143368701/WSLiveDemo · ★2,056 · last push 2022-04-04 (dormant) · Java
- **LICENSE (verified):** **no license file at repo root** in the clone → ❌ **IDEAS ONLY — DO NOT USE code.** (Trap: it bundles code in package `me.lake.librestreaming` resembling §7's LGPL library, but its own app-level code has no license; prefer §7 for provenance.)
- **What:** Full live-streaming SDK/demo: camera → GPUImage filters → MediaCodec surface encoder → RTMP/muxer.
- **Helps (ideas):** P1/P2 pipeline topology (`encoder/MediaVideoEncoder.java`, `utils/{EGLBase,GLDrawer2D,RenderHandler}.java`, `ws/StreamLiveCameraView.java`) — a compact map of the classic Android surface-encoder architecture and its failure points.
- **Maintenance:** dormant; deps from that era won't build against current AGP/NDK without work.

## 9. Google samples cluster — android-ScreenCapture / android-Camera2Video
- **URLs:** https://github.com/googlesamples/android-ScreenCapture (★1,017, last commit 2019-09-24) · https://github.com/googlesamples/android-Camera2Video (★1,197, last 2019-09-19) · Java
- **LICENSE (verified files):** both `LICENSE` = **Apache-2.0** → ✅ **SAFE TO BORROW** small sample code (Apache notice).
- **Helps:** P5 baseline MediaProjection → VirtualDisplay → MediaCodec Surface lifecycle (permission callback, release ordering) and P1/P2 canonical Camera2 + MediaCodec surface-input plumbing.
- **Caution:** both predate Android 14 foreground-service `mediaProjection` type, partial-screen sharing, and current rotation/permission rules — borrow only the skeleton; supersede with RootEncoder `ScreenService.kt` + the panggung resize/orientation logic (reimplemented) for anything user-facing.
- **Maintenance:** archived-era samples, unmaintained.

## 10. 16KB page-size tooling cluster (P4) — all CI-gate ready
Play's 16KB requirement is already in force (deadline was 2025-11-01) — this is a submission blocker, not a future task.
- **skyhigh-16kb-doctor** — https://github.com/sparrow007/skyhigh-16kb-doctor · ★48 · Kotlin Gradle plugin · last push 2025-09-24. `LICENSE` = **Apache-2.0 (verified)** → ✅ safe to borrow/use. Analyzes project native `.so`s for 16KB alignment and emits an HTML report (`./gradlew :app:skyhighDoctor`) — fits a Gradle CI gate over our libobs `.so`s.
- **is16kbReady** — https://github.com/c1982/is16kbready · ★18 · Go CLI · last push 2025-09-24. `LICENSE` = **MIT (verified)** → ✅ safe to borrow. Checks APK native libs' **ELF LOAD segment alignment ≥16KB** — small, portable checker algorithm to reimplement as a CI script (Go or Python) over our release APK/AAB.
- **android-16kb-fix** — https://github.com/syafiyft/android-16kb-fix · ★5 · Python · last push 2026-05-09. `LICENSE` = **MIT (verified)** → ✅ safe to borrow. Drop-in post-build realigner for when AGP/bundletool handling isn't available; prefer fixing alignment at link time (`-Wl,-z,max-page-size=16384`, current NDK/AGP) and keep this as fallback.
- **SoPageAligner** — https://github.com/fzer0x/SoPageAligner · ★10 · Python · no license file found → ❌ ideas only.
- **Maintenance:** the two checkers are small/stable; treat as vendored tools, pin versions.

## 11. Replay Buffer Pro — `JoshuaPotter/replay-buffer-pro` (P6 design reference)
- **URL:** https://github.com/JoshuaPotter/replay-buffer-pro · ★45 · C++ OBS plugin · last commit 2026-11-15 (a FUNDING.yml change; low activity)
- **LICENSE (verified file):** `LICENSE` = GPLv2 text → ⚠️ **IDEAS ONLY until legal confirms the "or later" grant** in source headers (none found in sampled `plugin-main.c` header).
- **What:** OBS plugin extending the built-in replay buffer: save recent footage at **different lengths on demand** via customizable save buttons (README:12-14), instead of one fixed duration.
- **Helps (P6):** product/logic pattern for mobile: one maximum-size ring buffer in memory + per-trigger save offset (save last N seconds of the same buffer) gives multi-duration clips without multiplying tablet RAM — the memory cost scales with bitrate × max duration, so on-demand offsets are the storage-efficient design. Desktop Qt/C++ code itself doesn't transfer to Android.
- **Maintenance:** low; design reference, not a dependency.

---

## §7 pain-point negative finding: iOS libobs / Metal backend
GitHub searches performed: `libobs ios` → only this project's own repo (`TECHNOCRAFT27/obs-studio-for-phone`); `libobs ios metal` → **0 results**; `libobs android` → only §5, §6 and this project. **No public libobs iOS port or libobs Metal graphics-device implementation was found** as of 2026-12-15. The nearest public iOS streaming stack is Moblin (§2: ReplayKit + AVFoundation/VideoToolbox + Metal *effects* shaders, MIT). Recommended spike shape if iOS is pursued: implement iOS capture/encoder as libobs `obs_source_info`/`obs_encoder_info` plugins (ReplayKit upload extension → CVPixelBuffer texture; VideoToolbox encoder) rather than porting a gs Metal device — the Moblin/Vivid/Nexus compositor→encoder abstraction is the transferable blueprint.

## Three reusable patterns from the OBS desktop ecosystem
1. **obs-websocket protocol** — https://github.com/obsproject/obs-websocket · ★4,410 · last commit 2026-12-01 · `LICENSE` = GPLv2 text, source headers verified **GPL-2.0-or-later** (`src/obs-websocket.cpp`) → ✅ compatible with this project. Pattern: authenticated Hello/Identify handshake, opcode request/response, subscription-bitmask events, batched requests (`src/{requesthandler,eventhandler}/`). Reuse this event/request model for our phone-side remote-control and dashboard/status API instead of inventing a protocol; NexusIRL's "BRB scene while reconnecting" is a consumer-side example.
2. **obs-studio RTMP output + replay-buffer save events** — https://github.com/obsproject/obs-studio · ★80,964 · `COPYING` GPLv2 (our upstream base, libobs 33). Patterns: (a) `plugins/obs-outputs/rtmp-stream.c` output lifecycle (connect-failure reporting ~l.1530, shutdown timeout, send-retry loop) — mirror its signal/stats discipline in our Android RTMP reliability layer rather than bolting on a client-library state machine; (b) replay buffer decoupling — `frontend/widgets/OBSBasic_ReplayBuffer.cpp:154-189` triggers saves via `proc_handler_call(ph,"save")` and publishes `OBS_FRONTEND_EVENT_REPLAY_BUFFER_SAVED` with the output path. Adopt the same decoupled save-trigger + saved-event shape in the Android service so obs-websocket/GitHub-style tooling maps 1:1.
3. **Mobile-fork landscape (no official fork exists)** — upstream obs-studio has **no official mobile fork**. The only public libobs-on-Android efforts found are §5 (kuromi04) and §6 (panggung-studio), both 1★ and days/weeks old. The reusable cross-fork patterns are the two file-verified mechanisms in §6 (recreate-per-attempt MediaCodec configure loop; single persistent VirtualDisplay with proportional resize + orientation sync) — reimplement both clean-room; do not copy code until GPL grants are legally confirmed (§5/§6 caveat).

## Recommended order of attack for the parent session
1. **P5/P1 now:** adopt RootEncoder's ScreenService/rotation patterns (Apache, safe) + reimplement panggung's VirtualDisplay resize/orientation sync; add Vivid-style camera-session watchdog (frame-starvation detection → session restart) for black preview on tablets.
2. **P2:** port NexusIRL `EncoderCapabilities` probing (MIT, safe) into encoder selection; implement panggung's recreate-per-attempt configure loop.
3. **P3:** port Moblin ABR *algorithms* (MIT, safe) into our statistics/output layer; keep libobs RTMP output lifecycle as the transport truth.
4. **P4:** add an is16kbready-style ELF check + skyhigh report to CI immediately.
5. **P6:** single max ring buffer + per-save offsets (replay-buffer-pro UX), with obs-studio-style saved events.
