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

---

# ROUND 2 (2026-12-15) — five targeted hunts

Date: 2026-12-15 · Scope: new candidates only (none repeat Round 1 repos). Method: `gh` repo/code search (unauthenticated GitHub REST search rate-limited mid-hunt; authenticated `gh` used), shallow sparse clones in `/tmp/opencode/scout2/` for source verification, license files read at HEAD. Nothing copied into the project, nothing built, nothing committed. Pain points extend Round 1 with **P8 = audio level meter + A/V sync offset compensation**.

**Round-2 summary map:**

| Hunt | Best new source(s) | Verdict |
|---|---|---|
| 1. Replay buffer / ring MP4 segments | PKRReaperr/replay-buffer-android (Android segment ring); SRS DVR + MediaMTX recorder (segment rotation/cleanup) | PKR ideas-only (no license); SRS/MediaMTX MIT-safe logic ports |
| 2. RTMPS/TLS + mbedTLS | **OBS in-tree librtmp already has the mbedTLS path (local finding)**; HaishinKit.kt platform-TLS; gear-lib librtmpc (same lineage) | OBS in-tree = build-config only; HaishinKit BSD-3 safe; gear-lib ideas-only (per-file LGPL/GPL provenance) |
| 3. Camera watchdog / frame-starvation | android-ip-camera `startCameraWatchdog` (2 s tick, 20 s restart cooldown) | MIT-safe to borrow pattern |
| 4. Background/FGS camera+mic (Android 14/15) | android-ip-camera `ForegroundServiceTypes` (permission-gated FGS types) | MIT-safe |
| 5. Audio meter + A/V sync offset | android-ip-camera `SoundDetection.rmsPercent`; Media3 `FrameworkMuxer` per-track PTS offset; HaishinKit `MediaLink` sync modes | MIT / Apache-2.0 / BSD-3 safe |

**Negative finding (hunt 1):** code searches for `"ring buffer" MediaMuxer` and `"circular buffer" MediaMuxer` returned **0 hits** — there is no mature standalone Android ring-buffer-muxer library to borrow. Working Android replay designs found are (a) short **file segments + concat-on-save** (R2.1) and (b) server-style segment rotation/cleanup logic ported to a phone muxer (R2.2/R2.3). `OlegKrymskyi/ffmpeg-continuous-buffer` (★1, no license file) is the ffmpeg-segment-muxer variant of the same idea; ideas only, weaker than R2.1–R2.3, not counted below.

## R2.1 replay-buffer-android — `PKRReaperr/replay-buffer-android` (hunt 1, direct Android mechanism)
- **URL:** https://github.com/PKRReaperr/replay-buffer-android · ★0 · pushed 2026-05-14 · Kotlin (CameraX + Media3)
- **LICENSE (verified):** **no license file at repo root** (root listing checked in clone) → ❌ **IDEAS ONLY, DO NOT USE code** (all rights reserved; legal agent to confirm nothing changes this).
- **What:** Android camera replay app: CameraX `Recorder` writes rolling **5 s MP4 file segments** to `cacheDir/replay_segments`; a `LinkedList<RecordedSegment>` holds at most **300 s** (`ReplayBufferController.kt`: `segmentDurationMs = 5_000L`, `maxBufferedDurationMs = 300_000L`); `trimBufferedSegments()` deletes oldest files past the cap; save closes the current segment and exports the newest matching segments via **Media3 Transformer** concat to `Movies/ReplayBuffer`.
- **Helps (P6):** the exact phone-shaped design the desktop ring buffer can't copy: bounded segment files on disk (RAM-free), segment-granular save latency (README admits clips are coarse to the 5 s boundary), and Transformer concat as the export step. Our variant should segment at keyframe boundaries (≤2 s) and keep the trim-by-total-duration + delete-oldest discipline.
- **Caution:** 4 commits, author states the project was never compiled ("expect Android Studio to be the first real compile check") — mechanism/design reference only, expect bugs.

## R2.2 SRS — `ossrs/srs` (hunts 1+2, server-side segmenting + RTMPS)
- **URL:** https://github.com/ossrs/srs · ★29,500 · very active (releases into Dec 2026) · C++
- **LICENSE (verified file):** `LICENSE` first lines = MIT ©2013-2026 The SRS Authors (+ README note that some third-party libraries carry their own licenses) → ✅ **SAFE TO BORROW logic/code with MIT notice** (check per-library licenses for bundled deps).
- **What:** production RTMP/WebRTC/HLS media server. Two verified mechanisms:
  - **DVR segmenter (P6):** `trunk/src/app/srs_app_dvr.cpp` — `SrsDvrSegmenter` writes per-segment FLV/MP4 (`generate_path()` enforces `.flv`/`.mp4` suffix), `on_update_duration()` accumulates fragment timestamps for rotation decisions; separate FLV/MP4 segmenter subclasses.
  - **RTMPS transport (P3, server side):** `trunk/src/app/srs_app_rtmp_conn.cpp:146` `SrsRtmpsTransport`, `:165-175` handshake loads cert/key (`get_rtmps_ssl_cert/key`) into `SrsSslConnection` before RTMP handshake.
- **Helps:** battle-tested segment-rotation/file-naming/cleanup logic to port into a C++ phone-side segment writer behind libobs recording output; RTMPS handshake ordering (TLS first, then RTMP C0/C1) as the reference for our client-side tests. Server code itself doesn't run on the phone — borrow the segmenter state machine, not the server.

## R2.3 MediaMTX — `bluenviron/mediamtx` (hunts 1+2, fMP4 segments + RTMPS)
- **URL:** https://github.com/bluenviron/mediamtx · ★20,900 · active · Go
- **LICENSE (verified file):** `LICENSE` = MIT ©2019 aler9 → ✅ **SAFE TO BORROW** (MIT notice; algorithms port to C++).
- **What:** media server/proxy with recording to fMP4/MPEG-TS. Verified mechanisms:
  - **Segment rotation by DTS (P6):** `internal/recorder/format_fmp4_track.go:137` rotates when `(nextDTS - currentSegment.startDTS) >= segmentDuration`; config in `internal/conf/path.go:331-333` (`recordPartDuration` default 1 s, `recordSegmentDuration` default 3600 s at `:472-474`), validation that `recordDeleteAfter >= recordSegmentDuration` (`:1000`); retention sweep in `internal/recordcleaner/cleaner.go:86`.
  - **RTMPS (P3):** `internal/conf/conf.go:382-384,533` — dedicated `rtmpsAddress` default `:1936` with server key/cert.
- **Helps:** cleanest small reference for segment-boundary arithmetic (rotate on DTS delta, not wall-clock — keyframe-safe) and retention invariants to enforce in our replay segment store. Go syntax doesn't transfer; the rotation/cleanup algorithms do.

## R2.4 OBS in-tree mbedTLS RTMPS path — already in our submodule (hunt 2, headline finding)
- **Where (local, verified in this checkout):** `third_party/obs-studio/plugins/obs-outputs/CMakeLists.txt:3` `find_package(MbedTLS 3...<4 REQUIRED)`, `:64` `target_compile_definitions(... USE_MBEDTLS CRYPTO)`; `plugins/obs-outputs/librtmp/rtmp.c:718` `rtmps` → port 443, `:949-957` `mbedtls_ssl_set_hostname`, `:971` `mbedtls_ssl_get_verify_result`, `:356` CA-chain setup with an explicit warning when no root CAs are loaded.
- **Verdict:** ✅ **SAFE — already GPL in-tree upstream code; no new dependency decision.** The Android RTMPS task is a **build task, not a client rewrite**: cross-compile mbedTLS 3.x for arm64 (16 KB-aligned, P4), link it into the obs-outputs Android build with `USE_MBEDTLS`+`CRYPTO`, and supply a CA bundle path the Android build can actually ship (the `:356` warning is the trap — librtmp silently degrades if the chain is empty). Validate against an `rtmps://` ingest (SRS/MediaMTX R2.2/R2.3 make good local test servers).

## R2.5 gear-lib — `gozfree/gear-lib` (hunt 2, librtmp fork with mbedTLS + reconnect)
- **URL:** https://github.com/gozfree/gear-lib · ★3,200 · C (embedded/IoT, POSIX; ships `Android.mk`)
- **LICENSE (verified, conflicting):** repo root `LICENSE.MIT` = MIT ©2014-2020 Zhifeng Gong, **but** `gear-lib/librtmpc/rtmp_sys.h` carries the original librtmp header (**LGPL-2.1-or-later**, Howard Chu) and `gear-lib/libmp4/README.md` states the MP4 parser comes from **vlc-2.2.6 (GPL)** → ⚠️ **IDEAS ONLY until legal verifies per-file provenance. Do not paste code.** (Our in-tree OBS librtmp, R2.4, is the same lineage with clean provenance — prefer it.)
- **What/mechanisms (verified):** `librtmpc` is a librtmp fork whose TLS backend is selectable as mbedTLS: `rtmp_sys.h:85-132` defines `tls_ctx` (entropy/ctr_drbg/ssl_config/session/cacert) under `USE_MBEDTLS`, `MBEDTLS_SSL_VERIFY_REQUIRED`, and a `TLS_client` macro; `dh.h`/`handshake.h` similarly abstract DH/HMAC over mbedTLS (`mbedtls_dhm_*`, `mbedtls_md_hmac_*`); `rtmp.c:1288` `RTMP_ReconnectStream` is the inherited librtmp reconnect entry. Also relevant to hunt 1 as design references only: `libringbuffer` (ring buffer lib) and `libmp4` (muxer/parser).
- **Helps (P3):** confirms the mbedTLS-backend shape for a librtmp fork and shows the `Android.mk` integration pattern — but R2.4 supersedes it for us.

## R2.6 HaishinKit.kt — `HaishinKit/HaishinKit.kt` (hunts 2+5, Android RTMPS + sync)
- **URL:** https://github.com/HaishinKit/HaishinKit.kt · ★216 · active · Kotlin. Swift sibling: https://github.com/HaishinKit/HaishinKit.swift · ★3,100.
- **LICENSE (verified file):** `LICENSE.md` = **BSD 3-Clause**, ©2016 shogo4405 → ✅ **SAFE TO BORROW** (BSD-3 notice; note README: bundled `rtc` module's libdatachannel is MPL-2.0 — keep that module out or license separately).
- **What/mechanisms (verified in source):**
  - **RTMPS via platform TLS (P3):** `rtmp/.../RtmpSocket.kt:63` `connect(..., isSecure)`, `:92` delegates to transport; `haishinkit/.../net/NetSocketImpl.kt:244` layers `SSLSocketFactory.createSocket(candidate, host, port, true)`, `:252` `secure.startHandshake()` *before* RTMP handshake bytes. Publishing the socket before blocking setup so close can interrupt it (`:241` comment) is a nice cancellation pattern to mirror in our output-stop path.
  - **A/V timestamp hygiene (P8):** `media/MediaRecorderMuxer.kt:80` drops audio samples with `presentationTimeUs == 0` (encoder-warmup guard) before `MediaMuxer.writeSampleData`; `media/MediaLink.kt:82-88` sync-mode switch (`SYNC_MODE_AUDIO` master-clock vs `SYNC_MODE_CLOCK`) for playback-side sync.
- **Helps:** second, independent RTMPS client reference (platform TLS instead of mbedTLS) — useful for cross-checking handshake/close semantics against R2.4; the pts==0 drop is a one-line guard our MediaCodec muxing path should adopt.

## R2.7 android-ip-camera — `DigitallyRefined/android-ip-camera` (hunts 3+4+5, watchdog + FGS + RMS meter)
- **URL:** https://github.com/DigitallyRefined/android-ip-camera · ★599 · 101 forks · active · Kotlin (CameraX)
- **LICENSE (verified file):** `LICENSE` = **MIT**, ©2025 DigitallyRefined → ✅ **SAFE TO BORROW** (MIT notice). Large app (351 commits); take individual files/patterns, not the app.
- **What:** phone-as-IP-camera (MJPEG/H264/RTSP + on-device recording) that must survive 24/7 background operation — exactly our service-lifecycle problem. Verified mechanisms:
  - **Camera watchdog (P1/hunt 3):** `StreamingService.kt:2326` `startCameraWatchdog()` ticks every `CAMERA_WATCHDOG_INTERVAL_MS = 2_000` (`:475`), checks `cameraDelivering` via `CameraXCapture.lastFrameAtMs` (`helpers/CameraXCapture.kt:95`, updated per analysis frame at `:254`), restarts the session through the normal camera path on stall, with `CAMERA_WATCHDOG_RESTART_COOLDOWN_MS = 20_000` (`:477`) so a dead HAL can't spin a restart loop. Companion: `helpers/CameraXFallback.kt` (Camera2-bind failure → fallback) and `helpers/ProcessPauseCheck.kt` (elapsedRealtime-vs-uptime tick-gap detector distinguishing deep-sleep from awake-stall — a cheap way to log "the OS froze us" vs "the HAL froze").
  - **Foreground-service types done right (P5/hunt 4):** `helpers/ForegroundServiceTypes.kt` `forPermissions(camera, microphone, location)` builds the FGS type mask **only from runtime permissions actually held** — its doc comment records the Android 14 failure mode (claiming `microphone` type without `RECORD_AUDIO` rejects the whole `startForeground()` call and silently loses camera access in background). `StreamingService.kt:780-888` shows the API-29/30+ `startForeground` ladder and a foreground-retry once the app is visible; README documents the Android 14+ rule that camera/mic FGS cannot be (re)started from background after boot/update, hence the notification-then-tap resume flow. This is the most battle-tested (599★, F-Droid) Android 14/15 FGS-camera reference found this round.
  - **Audio level (P8):** `helpers/SoundDetection.kt:60` `rmsPercent(pcm16, length)` computes RMS % over PCM16 with an adaptive noise floor (`:105` rise/fall-alpha tracker) — a ready-made level-meter math core for our audio meter (peak/RMS + slow-floor ballistics), if not the UI.
- **Helps:** P1 (watchdog state machine: last-frame timestamp + 2 s check + 20 s restart cooldown + fallback backend), P5 (permission-gated FGS types; boot/update resume UX), P8 (RMS meter core). Our capture is libobs-hosted, so port the *policy* (timestamps, cooldowns, type-mask construction) into the Android service layer, not the CameraX code.

## R2.8 AndroidX Media (Media3) — `androidx/media` (hunts 5+1, AV sync offset + segment concat)
- **URL:** https://github.com/androidx/media · ★3,100 · 1,100 forks · Apache-2.0 (verified `LICENSE`)
- **LICENSE (verified file):** `LICENSE` = **Apache License 2.0** → ✅ **SAFE TO BORROW** (Apache notice + change marking).
- **What/mechanisms (verified in source):**
  - **Per-track A/V sync offset (P8):** `libraries/transformer/.../FrameworkMuxer.java:199` stores `trackIdToPresentationTimeOffsetUs = -firstPresentationTimeUs` per track; `:204-206` adds that offset to every sample's PTS; `:221` asserts adjusted PTS ≥ 0. I.e. normalize each encoder track to its own first sample so audio/video clocks that started at different `presentationTimeUs` bases align at t=0 in the muxer. This is the canonical compensation to mirror in our MediaCodec→muxer/RTMP timestamp path (audio `AudioRecord` timestamps vs video surface timestamps).
  - **Segment concat/export (P6):** Media3 `Transformer` is the concat engine R2.1 uses for replay export (`EditedMediaItemSequence`); usable from our Android layer for save-export without writing a custom MP4 joiner.
- **Helps:** P8 offset arithmetic (copy the *formula*, implement in C++ where our muxing lives) and P6 export path (call Transformer from Kotlin service code).

## R2.9 Action-Replay — `AmrDevEG/Action-Replay` (hunt 1, product-shape reference only)
- **URL:** https://github.com/AmrDevEG/Action-Replay · ★0 · 2 commits · **repo contains only `README.MD` — no source code**
- **LICENSE:** none (README-only repo) → ❌ **IDEAS ONLY** (and there is literally no code to borrow).
- **What:** product spec for a screen-replay app: circular buffer, CFR output, synced internal+mic audio, **floating edge trigger + Quick Settings tiles** to save the last moments without leaving the current app.
- **Helps (P6 UX only):** save-trigger surfaces worth stealing for our replay button: QS tile and edge-handle save actions while streaming/recording continues. All technical claims (CFR, sync) are unverified marketing text — no mechanism was source-confirmed here.

## Round-2 recommended order of attack (feeds parent session)
1. **P3 RTMPS (unblocked):** execute R2.4 — build mbedTLS 3.x arm64 + enable `USE_MBEDTLS CRYPTO` in obs-outputs; ship CA bundle; test vs SRS/MediaMTX RTMPS (R2.2/R2.3) locally. Cross-check close/handshake semantics against HaishinKit.kt (R2.6, BSD-3 safe).
2. **P1+P5 service hardening:** port android-ip-camera's watchdog policy (R2.7: last-frame ts + 2 s tick + 20 s cooldown + fallback) and permission-gated FGS type mask into our Android service — MIT, safe.
3. **P6 replay:** implement R2.1's file-segment ring in the libobs recording path (segment ≤2 s at keyframes, 5-min cap, trim-oldest), using MediaMTX/SRS rotation+retention rules (R2.2/R2.3, MIT) and Media3 Transformer only for the Kotlin-side export/concat (R2.8). Do not adopt R2.1/R2.9 code (no license).
4. **P8 audio/sync:** adopt Media3's per-track `-firstPts` offset in our muxing timestamps (R2.8), add the pts==0 audio drop (R2.6), and reuse `rmsPercent` ballistics for the level meter (R2.7) — all safe-license.

---

# ROUND 3 — RTMPS spike plan (verified 2026-12-15, read-only except this section)

This supersedes the R2.4 framing in one respect: **our Android build never runs obs-outputs' CMake.** `platform/android/CMakeLists.txt:45-103` compiles the upstream obs-outputs/librtmp *sources* directly into `libobsphone.so` and currently defines **`NO_CRYPTO=1`** (`:110`, comment "plain RTMP only"). So the spike is: (a) provide mbedTLS 3.x static libs in the existing android-deps prefix, (b) flip defines + link in `platform/android/CMakeLists.txt`, (c) patch librtmp's CA loading for Android (the one real code change). No RTMP client rewrite — Round 2's core finding holds.

## Verified facts (this round, file:line in this checkout)
- **Upstream CMake (desktop reference only):** `third_party/obs-studio/plugins/obs-outputs/CMakeLists.txt:3` requires `MbedTLS 3...<4`; `:64` defines `USE_MBEDTLS CRYPTO`; `:80` links `MbedTLS::mbedtls`.
- **Our wiring:** `platform/android/CMakeLists.txt:64-70` compiles `librtmp/{rtmp,amf,hashswf,log,md5,parseurl,cencode}.c` into obsphone; `:96` include path already has `${OBS_ANDROID_DEPS_DIR}/include`; `:103` links `lib/libjansson.a` the same static way mbedTLS should be linked; `:106` already sets `-z,max-page-size=16384`; `:110` `NO_CRYPTO=1` is the switch to flip. Defines live inside `if(TARGET mobile_core)` (`:37`), so the preview-only build is unaffected.
- **Why both defines are mandatory:** `librtmp/rtmp.h:28` auto-defines `CRYPTO` when neither `NO_CRYPTO` nor `CRYPTO` is set, but `rtmp.c:48-90` then selects mbedTLS headers only under `USE_MBEDTLS`, else falls into the **OpenSSL** branch (`:83`) — headers we don't have. Removing `NO_CRYPTO` alone breaks the build; define `CRYPTO` **and** `USE_MBEDTLS` explicitly (exactly as upstream CMakeLists:64).
- **TLS client path (once CRYPTO on):** `RTMP_Init` → `RTMP_TLS_Init` (`rtmp.c:462,372-389`: entropy+ctr_drbg init, `RTMP_TLS_LoadCerts`); `RTMP_SetupURL` assigns port **443** for `rtmps://` (`rtmp.c:717-718`; protocol parsing itself needs no changes — `parseurl.c`/`RTMP_FEATURE_SSL` already handle it); `RTMP_Connect1` (`rtmp.c:936-993`) does `TLS_client` (macros `rtmp.h:92-101`: `ssl_config_defaults`, **`MBEDTLS_SSL_VERIFY_REQUIRED`**, `ssl_setup`), binds the existing socket BIO, `mbedtls_ssl_set_hostname` (`:957`), `mbedtls_ssl_handshake`; verify failures are logged with `mbedtls_ssl_get_verify_result` (`:971`) — good diagnostic signal for the spike. With `CRYPTO` off (today) the same code logs `"no SSL/TLS support"` (`rtmp.c:998`) and aborts — today's behavior for any `rtmps://` URL from our custom service (`platform/android/rtmp-service.c` passes any server URL through; no change needed there).
- **Version compat:** `rtmp.c:941-945` special-cases mbedTLS **3.0.0** exactly (`MBEDTLS_VERSION_NUMBER == 0x03000000`); any other 3.x uses `server_fd->fd` — pin a 3.6.x (latest 3.x LTS line; satisfies `3...<4`).
- **The CA blocker (the real patch):** `RTMP_TLS_LoadCerts` (`rtmp.c:296-368`) has platform branches for Windows (system store), Apple (SecTrust anchors), `__linux__/__FreeBSD__` (`mbedtls_x509_crt_parse_path(chain, "/etc/ssl/certs/")`, `:343`), OpenBSD. Bionic defines `__linux__`, so Android takes the Linux branch, `/etc/ssl/certs/` doesn't exist on-device → `goto error` (`:360-365`): chain freed, `cacert=NULL`, `ssl_conf_ca_chain` **never called**, and with `VERIFY_REQUIRED` every real certificate then fails verification. There is **no CA-path API** in librtmp (`RTMP_SetupURL` only parses URL/port); CA loading is hardcoded in `RTMP_TLS_LoadCerts`, called on every `RTMP_Init`.
- **Machine/repo state:** **no mbedTLS sources or libs anywhere** — checked `/usr/include`, `/usr/local/include`, repo `third_party/android-deps/arm64-v8a/{include,lib}` (jansson + FFmpeg only), home tree (maxdepth 4), NDK 27.2.12479018 present at `~/Android/Sdk/ndk/`. Network: `curl -m 10 https://github.com/Mbed-TLS/mbedtls` → **HTTP 200** (fetch is viable).

## Spike plan (effort: **M** total — build plumbing S, CMake S, CA patch S–M, device test S)
0. **Gate:** legal confirms flipping `NO_CRYPTO` (standing note in `status.json`: mbedTLS 3 = Apache-2.0, ship its NOTICE; librtmp LGPL piece — keep its license/relinkability posture reviewed) before the define flip lands anywhere but a spike branch.
1. **Fetch + pin:** clone `Mbed-TLS/mbedtls` at a pinned `mbedtls-3.6.x` tag into a scratch dir (not vendored yet); record tag+hash in the deps provenance note.
2. **Cross-build arm64 static:** CMake with the NDK toolchain (`$NDK/build/cmake/android.toolchain.cmake`), `ANDROID_ABI=arm64-v8a`, same `ANDROID_PLATFORM` as our libobs-android builds, `CMAKE_BUILD_TYPE=Release`, `ENABLE_PROGRAMS=OFF`, `ENABLE_TESTING=OFF`, `USE_SHARED_MBEDTLS_LIBRARY=OFF`, `USE_STATIC_MBEDTLS_LIBRARY=ON`. Install `libmbedtls.a libmbedx509.a libmbedcrypto.a` + `include/mbedtls/` into `third_party/android-deps/arm64-v8a/{lib,include}` (the jansson pattern, `platform/android/CMakeLists.txt:96,103`); add a small `tools/` build script mirroring how deps are produced so the prefix is reproducible (F-Droid note). x86_64 parity is a follow-up, not spike scope.
3. **CMake flip** (`platform/android/CMakeLists.txt`, behind a new default-OFF option e.g. `OBS_PHONE_RTMPS` for the spike):
   - replace `target_compile_definitions(obsphone PRIVATE NO_CRYPTO=1)` (`:110`) with `CRYPTO=1 USE_MBEDTLS=1`;
   - add to the `:98-103` link list: `"${OBS_ANDROID_DEPS_DIR}/lib/libmbedtls.a"`, `libmbedx509.a`, `libmbedcrypto.a` (in that order);
   - no include change needed (`:96` already covers it). Expect the librtmp `md5.c` (vendored, `:68`) and mbedTLS MD5/base64 (`rtmp.c:2549+` HMAC path) to coexist exactly as in upstream desktop builds.
4. **CA patch (only code change):** in `RTMP_TLS_LoadCerts` add an `#elif defined(__ANDROID__)` branch **before** the `__linux__` one: first try `mbedtls_x509_crt_parse_path(chain, "/system/etc/security/cacerts")` (AOSP system store — zero assets, OS-updated roots); if that fails, fall back to `mbedtls_x509_crt_parse_file` on a path from `getenv("OBS_RTMP_CA_FILE")` (the spike's escape hatch; production version: JNI setter from the Kotlin layer pointing at a bundled Mozilla `cacert.pem` copied to filesDir). Keep the existing error log (`:360`) for the total-failure case. Re-run `RTMP_TLS_LoadCerts` cost is per-connection — acceptable.
5. **16 KB + size check:** static linking into the existing `libobsphone.so` inherits the `:106` `-z,max-page-size=16384` link option — **no new `.so` ELF to align** (do not ship `libmbedtls.so` separately). Verify with the project's 16 KB checker (Round 1 §10 tooling) and record the `.so` size delta (estimate +0.5–0.9 MB stripped for default mbedTLS config; trim via `MBEDTLS_CONFIG_FILE` only if it hurts).
6. **Entropy sanity:** `RTMP_TLS_Init` seeds ctr_drbg from mbedTLS entropy (`rtmp.c:380-385`); bionic `getentropy`/urandom backs this on Android — confirm no init error in logcat during step 7 (if entropy fails, that's the first bug to chase).

## Risks
- **CA store path variance** across OEMs (step 4 network-user CAs excluded by design; system path is AOSP-standard but verify on a physical Samsung/Pixel, not just emulator).
- **mbedTLS 3.6 API drift** vs OBS's tested range — `3...<4` pin mitigates; compile errors would surface immediately at step 3.
- **TLS 1.3/interop:** `MBEDTLS_SSL_PRESET_DEFAULT` negotiates per-server; major RTMPS ingests (YouTube/Twitch/Cloudflare) support TLS 1.2+ — test covers this locally, public-ingest smoke test is post-spike.
- **Size/16 KB:** low (step 5), but re-run the checker — a new static lib is exactly how alignment regressions sneak in.
- **Legal gate** (step 0) is the long pole, not the code.

## Done-when test
Local RTMPS server (no external ingest needed): run SRS or MediaMTX in Docker with a cert for e.g. `192.168.x.x`/`localhost` (SRS: `rtmps` listener + ssl cert/key config; MediaMTX: `rtmpsAddress: :1936` + `rtmpServerCert/Key` — Round 2 R2.2/R2.3), **or** nginx-rtmp (`tiagoformiga/nginx-rtmp`): `rtmp { server { listen 1936 ssl; ssl_certificate …; application live { live on; } } }`. Point our custom RTMP service at `rtmps://<host>:1936/live` + key, stream 60 s from a physical device. **Pass =** (1) obs logcat shows no `TLS_Connect failed` / `Cert verify failed` (`rtmp.c:971,993`) and no `no SSL/TLS support`; (2) server receives decodable H.264+AAC (ffprobe the recording); (3) plain `rtmp://` still connects (regression); (4) 16 KB checker passes on the new `libobsphone.so`; (5) size delta recorded. Negative control worth 2 minutes: self-signed server cert → expect the detailed `Cert verify failed` log (proves `VERIFY_REQUIRED` is actually enforcing, R2.6-style).

---

# ROUND 4 (2026-12-15) — watchdog/FGS/OBS-forks/mbedTLS-recipes/segmenters

Method: `gh` code+repo search (incl. updated-sorted `libobs` search and identifier searches such as `android_mediacodec_h264`, which surfaced R4.1 — repo-name search alone missed it), shallow sparse clones in `/tmp/opencode/scout2/`, license files read at HEAD. Nothing built/run, nothing copied, nothing committed. All candidates below are **new** (not in Rounds 1–3).

**Negative findings first:**
- **(a) Camera watchdog:** no safe-license watchdog library exists beyond Round 2's android-ip-camera (MIT) — every new `CameraWatchdog` found is AGPL/GPL-3 or unlicensed (R4.4/R4.5). Best available *idea* upgrade over R2.7: Lajur's exponential stall-backoff ladder (clean-room only).
- **(d) mbedTLS-Android recipes:** dedicated `mbedtls android` repos are stale (`jxfengzi/mbedtls-android` ★8 MIT 2016; `wududu123/mbedtls_android` ★0 GPL-3 2024). The living recipe is inside R4.1's `deps-android/` (flags are build facts; scripts themselves ideas-only, see below).
- **(e) Kotlin/Java replay segmenters:** searches for `segmentRecorder`, loop-recording segment rotation returned no standalone library. The composable pieces remain: PKR's segment loop (R2.1, ideas-only) + VisionCamera's limit plumbing (R4.7, MIT-safe).
- **(c) Post-Dec-2025 OBS mobile forks:** updated-sorted `libobs` search surfaces only this project, kuromi04 (R1 §5), and derlis189 (R4.6) by name; Keee7 (R4.1, ★238) was found via the `android_mediacodec_h264` identifier — the strongest competitor found in any round.

## R4.1 Keee7/OBS-for-Android — full libobs Android port (c, also best (b)+(d) source)
- **URL:** https://github.com/Keee7/OBS-for-Android · ★238 · pushed 2026-12-14 (very active) · C++/Java/Kotlin + shell deps system
- **LICENSE (verified):** root `LICENSE` = GPLv2 text; **sampled Java host files carry `SPDX-License-Identifier: GPL-2.0-or-later`** (`ObsForegroundService.java:1`, `ObsCameraHost.java:1` — checked in clone) → ✅ **SAFE TO BORROW those files** (keep SPDX headers; project is GPL-2.0-or-later). Conservative split: `deps-android/*.sh` sampled headers showed **no SPDX/license header** → ⚠️ **ideas-only / reimplement the script** (the CMake flags themselves are uncopyrightable build facts; write our own script with them).
- **What:** wrapper repo around a pinned `obs-studio/` checkout: `deps-android/{versions,defs,build,fetch}.sh` cross-build system (ffmpeg 8.0.3, x264/x265, srt, curl…), Java hosts under `obs-studio/frontend/cmake/android/java/com/obsproject/studio/` (`ObsCameraHost`, `ObsAudioHost`, `ObsCodecCapabilities`, `ObsForegroundService`, `ObsProjectionHost`…), `IMPLEMENTATION_ANDROID.md` port notes.
- **Helps:**
  - **(b) FGS typing, best-in-class:** `ObsForegroundService.java` header documents the Android 14 rules from device testing: base type `specialUse` (no dataSync 6 h cap; needs manifest `PROPERTY_SPECIAL_USE_FGS_SUBTYPE`), `mediaProjection` bit added **only while projecting** (computed from `projectionActive()`, explicitly *not* token presence), camera/microphone bits only when that source is active **and** permission granted (`:129-140`). Critical documented trap: minting a MediaProjection token requires a mediaProjection-type FGS — `specialUse` alone throws `SecurityException` inside `getMediaProjection()` despite earlier notes to the contrary. Also: 5 s `startForeground` grace handling, retype-on-token-loss.
  - **(d) mbedTLS Android recipe (exact):** `deps-android/versions.sh:34` pins `mbedtls 3.6.4` (tarball URL pattern `:64`); `defs.sh:328-334` `build_mbedtls()` = `_run_cmake` (NDK toolchain/env from `_common_env`, `:78+`) with `-DENABLE_TESTING=OFF -DENABLE_PROGRAMS=OFF -DGEN_FILES=OFF -DMBEDTLS_FATAL_WARNINGS=OFF`, static `-fPIC` into the deps prefix; consumption proven by curl (`-DCURL_USE_MBEDTLS=ON`, `defs.sh:143-147`) and SRT (`-DUSE_ENCLIB=mbedtls`, `:233`). This de-risks Round 3's spike steps 2–3: same version, same flags, in a shipping OBS Android build.
  - **(c)** reference architecture for any future "full frontend on Android" question; `ObsCodecCapabilities.java` is a second opinion vs NexusIRL's `EncoderCapabilities.kt` (R1 §4).
- **Caution:** README/IMPLEMENTATION claims not independently verified beyond file existence; it's a frontend-complete port (Qt) whereas ours is engine+service — borrow hosts/recipes, not the frontend.

## R4.2 ai-app-lab — `volcengine/ai-app-lab` (b, FGS mediaProjection demo)
- **URL:** https://github.com/volcengine/ai-app-lab · ★2,459 · pushed 2026-11-23 · Kotlin
- **LICENSE (verified file):** root `APACHE_LICENSE` = **Apache License 2.0** (first lines read in clone; repo also carries `ARK_LICENSE.md` for a sub-area — legal spot-check if borrowing beyond the screenshot service) → ✅ **SAFE TO BORROW** the FGS pattern (Apache notice).
- **What/mechanism (verified):** `demohouse/pocket_pal/.../screenshot/ScreenshotForegroundService.kt:27-31` — permission-conditional type mask: `MEDIA_PROJECTION|MICROPHONE|MEDIA_PLAYBACK` when `RECORD_AUDIO` granted, else drops the microphone bit, else type-less. Same lesson as R2.7 but in a minimal, copyable 30-line service — good pocket reference for our `rtmp-service` lifecycle.
- **Helps (P5):** smallest safe-license example of Android 14+ conditional FGS typing for screen capture; pairs with R4.1's fuller state machine.

## R4.3 assists — `ven-coder/assists` (b, targetSdk 36 project_media)
- **URL:** https://github.com/ven-coder/assists · ★1,003 · pushed 2026-12-13 · Kotlin
- **LICENSE (verified file):** `LICENSE` = **GPL-3.0** (head read in clone) → ⚠️ **IDEAS ONLY** (GPL-3 file in our GPL-2.0-or-later tree: clean-room reimplement; legal to confirm).
- **What/mechanism (verified):** `assists-mp/.../mp/MPService.kt:34-46,70-77` — accessibility/screen-capture framework; comments document **targetSdk 36 (Android 15/16) dynamic `android:project_media` permission**: the mediaProjection FGS may only start after user consent grants it; service checks `MPManager.getMediaProjection() != null` first and `stopSelf()`s instead of crashing when unauthorized, then `ServiceCompat.startForeground(..., FOREGROUND_SERVICE_TYPE_MEDIA_PROJECTION)`.
- **Helps (P5):** the one forward-looking fact no other candidate states — plan our targetSdk bump around `project_media` consent gating (start service *after* projection grant, self-stop otherwise).

## R4.4 Lajur — `malikabdl/Lajur` (a, watchdog backoff ladder)
- **URL:** https://github.com/malikabdl/Lajur · ★20 · pushed 2026-12-15 · Kotlin (dashcam/ADAS, Android automotive vendor camera)
- **LICENSE (verified file):** `LICENSE` = **GNU AGPL-3.0** → ❌ **IDEAS ONLY — clean-room reimplement, do not copy** (AGPL copyleft is incompatible with our distribution as-is; legal to confirm).
- **What/mechanism (verified, `camera/CameraWatchdog.kt`, pure logic, no allocation):** stall detector for the exact failure "HAL reports STREAMING but sends zero-size frames forever after replug/power-cycle, no disconnect event": `onFrame()` resets; `shouldRestart()` fires when no frame for `limitMs() = stallMs << failures` capped at `maxStallMs` — **8 s → 16 s → 32 s → 60 s** exponential ladder (vs ipcam's fixed 20 s cooldown, R2.7); `restarts` counter and `reset()` on non-streaming states.
- **Helps (P1):** the backoff ladder is the one watchdog idea worth stealing clean-room: a HAL that stalls repeatedly gets progressively longer restart intervals instead of a restart loop, while first-stall recovery stays fast (8 s). Implement from this description, not the file.

## R4.5 Watchdog also-rans (a) — PrivacyPal / Audacia / disc-golf-eye
- **PrivacyPal** — https://github.com/Kavin-Venkatesh/PrivacyPal · ★0 · `LICENSE` = **GPL-3.0** (verified) → ⚠️ **IDEAS ONLY.** `service/WatchdogService.kt`: `specialUse` FGS whose stated purpose is keeping the process un-frozen so mic/camera **availability callbacks actually deliver** (cached-app freeze misses them) — a useful one-liner rationale for our own keep-alive service, nothing more.
- **Audacia (OrionBelt)** — https://github.com/saulp132/Audacia · ★0 · **no license file at root** (verified via `ls-tree`) → ❌ ideas only. `resilience/CameraWatchdog.kt`: minimal 3.5 s frame-gap `OK/LOST` state machine for an ESP32 stream; trivially reimplementable from the description, no borrow value beyond confirming the pattern's ubiquity.
- **disc-golf-eye** — https://github.com/Nicofisi/disc-golf-eye · ★0 · **no license file** → ❌ ideas only. `CameraWatchdog.kt` is really device-health alerting (10 s check, 60 s per-alert cooldown, battery/temp/storage thresholds) — UX pattern for our "camera dead" surface, not a restart mechanism.
- **Verdict (a):** keep R2.7 (android-ip-camera, MIT) as the watchdog base; add R4.4's backoff ladder clean-room; ignore the rest.

## R4.6 Obs-Studio---Android- — `derlis189/Obs-Studio---Android-` (c, claim-heavy fork)
- **URL:** https://github.com/derlis189/Obs-Studio---Android- · ★16 · pushed 2026-12-10 · Java/Kotlin/Flutter + Qt
- **LICENSE (verified file):** `COPYING` = GPLv2 text; sampled `egm-regression.cpp` carries SPDX GPL-2.0-or-later, but sampled app files (`build.gradle.kts`, manifests) show **no license headers** → ⚠️ **IDEAS ONLY until legal clears provenance** (see red flag).
- **What:** self-described "experimental ARM64 port": unmodified upstream checkout + patches applied to a copy, Flutter UI by default / Qt 6.9.3 frontend alternative, enormous README feature list (NDI, WebRTC, VTuber, PTZ…) — **none of it scout-verified beyond file existence** (`android/.../port/{CameraController,CameraGroup,CaptureService}.java`). Latest commit subject: "Fix background camera recovery, P0-P2 stability, and optional NDI packaging."
- **Red flag:** contains `CameraPairRegression.java` — the identical filename to kuromi04's test (R1 §5). Treat as a probable derivative of the already-covered fork lineage: **do not borrow any file until legal reviews lineage**; value today is only as a feature-checklist/backlog-gap diff and proof that "background camera recovery" is an actively-worked problem in this fork family.

## R4.7 VisionCamera — `margelo/react-native-vision-camera` (e, segment-limit plumbing)
- **URL:** https://github.com/margelo/react-native-vision-camera · ★9,691 · pushed 2026-12-14 · Kotlin/Swift (React Native)
- **LICENSE (verified file):** `LICENSE` = **MIT** ©2025 Marc Rousavy → ✅ **SAFE TO BORROW patterns/code** (MIT notice; the RN/NitroJS stack itself is irrelevant to us).
- **What/mechanism (verified):** production CameraX recorder wrapper: `HybridVideoOutput.kt:168-175` sets `Recorder.setDurationLimitMillis()` / `setFileSizeLimit()` from settings; `HybridVideoRecorder.kt:77-87` maps `VideoRecordEvent.Finalize` reasons (`ERROR_DURATION_LIMIT_REACHED`, `ERROR_FILE_SIZE_LIMIT_REACHED`, `ERROR_SOURCE_INACTIVE`, …) to a typed `RecordingFinishedReason` delivered with the file path.
- **Helps (P6):** the missing production-grade half of R2.1's segment loop: use CameraX duration/file-size limits as the segment-boundary trigger and consume the typed finish-reason (incl. source-inactive = camera died mid-segment, which our watchdog R2.7/R4.4 must handle) to roll to the next segment. Borrow the reason taxonomy + limit plumbing; the roll/trim/export loop stays ours (R2.1 design, clean-room).

---

# Proposal for Planner — adopt for v0.4.1: enable RTMPS (mbedTLS 3.6.4 + in-tree librtmp)

*Copy-ready ROADMAP entry. Picked from all rounds (R2.4 + Round-3 spike plan, hardened by R4.1's proven recipe) over the runner-up (R2.7 watchdog/FGS hardening, queued v0.4.2) because RTMPS unblocks the encrypted-streaming claim (Play data-safety, store listing) and has the smallest, best-evidenced diff of any candidate.*

**Title:** v0.4.1 — RTMPS: build mbedTLS 3.6.4 (arm64 static) and enable `CRYPTO+USE_MBEDTLS` in vendored librtmp, with Android CA-store patch.

**Why:** today any `rtmps://` URL dies at `rtmp.c:998` ("no SSL/TLS support") because our build defines `NO_CRYPTO=1`. Upstream librtmp already implements the full mbedTLS client (TLS 1.2+, `VERIFY_REQUIRED`, hostname check, port 443) — this is a build + one-patch task, no client rewrite.

**Exact steps:**
1. **Legal gate (before merge):** confirm mbedTLS 3.6.4 Apache-2.0 inclusion posture (ship `LICENSE`/`NOTICE` in `third_party/android-deps` provenance + app third-party notices; retain librtmp LGPL notices) — owner: legal agent.
2. **Fetch + pin:** download `mbedtls-3.6.4.tar.bz2` from `https://github.com/Mbed-TLS/mbedtls/releases/download/mbedtls-3.6.4/` (URL pattern per R4.1 `versions.sh:64`); record sha256 in deps provenance note; scratch build dir only.
3. **Cross-build arm64 static:** NDK toolchain CMake, `ANDROID_ABI=arm64-v8a`, same `ANDROID_PLATFORM` as libobs-android builds, flags proven by R4.1 `build_mbedtls()` (`defs.sh:328-334`): `-DENABLE_TESTING=OFF -DENABLE_PROGRAMS=OFF -DGEN_FILES=OFF -DMBEDTLS_FATAL_WARNINGS=OFF`, static + `-fPIC`. Install `libmbedtls.a libmbedx509.a libmbedcrypto.a` + `include/mbedtls/` into `third_party/android-deps/arm64-v8a/{lib,include}`; add our own `tools/` deps build script (reimplement, don't copy R4.1's headerless scripts).
4. **CMake flip** (`platform/android/CMakeLists.txt`, behind default-OFF `OBS_PHONE_RTMPS` for the spike): replace `NO_CRYPTO=1` (`:110`) with `CRYPTO=1 USE_MBEDTLS=1` (both mandatory — `rtmp.h:28`/`rtmp.c:48` otherwise falls back to OpenSSL); link the three `.a`s after jansson (`:103`). No `rtmp-service.c` change (any `rtmps://` URL already flows through).
5. **CA patch (only code change):** add `#elif defined(__ANDROID__)` branch before `__linux__` in `RTMP_TLS_LoadCerts` (`rtmp.c:296-368`): `mbedtls_x509_crt_parse_path(chain, "/system/etc/security/cacerts")`, fallback `getenv("OBS_RTMP_CA_FILE")` → `mbedtls_x509_crt_parse_file`. (Without this, Android takes the `/etc/ssl/certs/` branch, fails, and `VERIFY_REQUIRED` rejects every cert.)
6. **Done-when test:** Docker SRS or MediaMTX RTMPS (`:1936`, Round-2 R2.2/R2.3) with a cert chained to a CA in the device system store (or `OBS_RTMP_CA_FILE`); stream 60 s H.264+AAC from a physical device via `rtmps://…:1936/live`. Pass = no `TLS_Connect failed`/`Cert verify failed` in logcat, server-side ffprobe decodes the recording, plain `rtmp://` regression OK, negative control (self-signed cert) produces the detailed `Cert verify failed` log (`rtmp.c:971`), 16 KB checker passes (static into existing `libobsphone.so`, `max-page-size=16384` already set `:106`), size delta recorded (expect +0.5–0.9 MB).
7. **Flip default ON** after step 6 passes; x86_64 deps parity as follow-up task.

**Effort:** M (fetch/build S, CMake S, CA patch S–M, device test S; legal gate is elapsed-time, not dev effort).
**License path:** mbedTLS 3.6.4 = Apache-2.0 (include license/NOTICE, mark provenance); librtmp = already-in-tree GPL/LGPL posture unchanged (legal confirms, step 1); R4.1 used as reference only — no code copied from its unheadered shell scripts, flags reimplemented in our own build script.
**Risks:** system CA-store variance across OEMs (mitigated by env-file fallback, verify on Pixel + Samsung); mbedTLS 3.6 vs OBS `3...<4` requirement (pinned, R4.1-proven).

---

# Decoder costing (round 4) — Track 2 video file source: Option A vs Option B

Full costing: `/tmp/opencode/swarm-scout-decoder.md` (round 4, verified against this checkout). Question: how to decode a user-picked video file into NV12 frames feeding an `obs_source`.

**Baseline fact:** today's FFmpeg prefix is encoder/muxer-only — `nm` on `libavcodec.a`/`libavformat.a` shows **0 decoders/demuxers** (FFmpeg 8.x, avcodec 62.11.100; LGPL noted at `tools/libobs-android/CMakeLists.txt:11`), and **no FFmpeg build script exists in the repo** (`tools/android-deps/` has only `build-mbedtls.sh`; CI builds preview-only per `docs/GITHUB.md:13-14`).

| | Option A — FFmpeg software decoders | Option B — MediaExtractor + MediaCodec (recommended) |
|---|---|---|
| Shape | Rebuild deps with h264/hevc/aac/vp9… decoders + mov/mp4/mkv/webm demuxers → AVFrame → `obs_source_output_video` | NDK `AMediaExtractor` demux → `AMediaCodec_createDecoderByType` → NV12 (honor stride/slice-height/crop) → `obs_source_output_video`, PTS→libobs clocks; audio track same pattern (phase 2) |
| Effort | **L** — creating the reproducible FFmpeg cross-build is the cost, not the flags (10–25 min/ABI, F-Droid source story, format × 10-bit test matrix) | **M** (video-only first cut S–M); ~400–600 lines C reversing in-tree `platform/android/encoder-mediacodec.c` (`createEncoderByType:111`, configure `:135`, dequeue `:270/:307`, stride readback `:147-163`) |
| APK size | **est. +3–7 MB** stripped in `libobsphone.so` (avcodec.a 3.5 MB → 8–12 MB; static pulls enabled set) | **≈ 0 MB** — `mediandk` already linked (`platform/android/CMakeLists.txt:101`), no new `.so` |
| Per-SoC risk | Uniform everywhere, but CPU decode: 1080p HEVC throttles on tablets, 4K/10-bit unrealistic, battery + parser surface | HW decode fast/cheap; risks are format variance (NV12/NV21/vendor color formats, rotation metadata, seek quirks, HW encoder+decoder contention) — all handled in the stride/crop layer |
| License | FFmpeg **LGPL-2.1+** (same class as today's encode linking; static-link relinkability duties grow — legal to confirm) | NDK platform APIs (no deps) + reference patterns: HaishinKit.kt **BSD-3** (`Codec.kt:383` decoder, `AssetVideoSource` extractor loop) ✅ safe; RootEncoder **Apache-2.0** (`AndroidExtractor.kt`, Media3 sources) ✅ safe; NexusIRL/Vivid have **no decoder** (publish-only, verified empty) |

**Recommendation: Option B, phased** — video-only first (S–M) on Track 1's `obs_source_output_video` interface, audio track as fast-follow. Option A only if exotic containers become a hard requirement; it can reuse the same frame interface B establishes.

---

# CA trust bundles for mbedTLS/librtmp on Android (round 6 — q-trust input)

Question for the RTMPS spike (Round 3, step 4/5): where do trust anchors come from for our **native** librtmp+mbedTLS stack? Three shipping patterns verified in source this round, plus the platform-TLS contrast.

## Pattern 1 — Parse the OS store hash-dirs with `mbedtls_x509_crt_parse_path` (Keee7, native mbedTLS)
- **Source:** Keee7/OBS-for-Android (R4.1) patched `RTMP_TLS_LoadCerts` **in their obs clone**: an `#elif defined(__ANDROID__)` branch placed **before** the `__linux__` branch (their comment records the trap: clang defines `__linux__` for Android, so upstream picks `/etc/ssl/certs/` which doesn't exist on-device → error path → all RTMPS handshakes fail). Their order: `mbedtls_x509_crt_parse_path("/apex/com.android.conscrypt/cacerts/")` (API 30+, Mainline/APEX-updated, 145 PEMs measured on Android 15) **then** fallback `"/system/etc/security/cacerts/"` (frozen system copy, app-readable). Both are OpenSSL hash-dir format — exactly what `parse_path` eats. Deliberately excluded: user-added anchors (`/data/misc/user/0/cacerts-added`, unreadable to apps anyway).
- **License:** the file is upstream **librtmp, LGPL-2.1-or-later** (Howard Chu header verified at `rtmp.c:1-22` in their tree) inside a GPLv2 repo → ⚠️ conservative: **reimplement the two-path logic in our tree** (paths/format are facts), legal spot-check before copying any lines verbatim. This is a strict improvement over the Round-3 proposal's spike step 5 (system-store-only): APEX-first gets Mainline-refreshed roots on modern devices. Effort unchanged (S).
- **Cost note:** `RTMP_TLS_LoadCerts` runs on every `RTMP_Init` (per connection attempt) — parsing ~145 PEMs each connect is acceptable; no caching needed for v0.4.1.

## Pattern 2 — Ship a Mozilla PEM bundle + point the native stack at it (Kodi/Termux/curl model)
- **Kodi** (xbmc/xbmc ★21,625, GPL-2.0): ships `system/certs/cacert.pem` in the install tree, refreshed via `tools/depends/target/curl/Makefile:47-49` (`mk-ca-bundle.pl -u …/cacert.pem` — the classic Mozilla-certdata→PEM script); on Android, `PlatformAndroid.cpp:37` does `setenv("SSL_CERT_FILE", TranslatePath("special://xbmc/system/certs/cacert.pem"))` so its native curl stack finds the bundle. ✅ pattern is directly portable to our librtmp env-fallback (Round 3 step 5).
- **Termux** (termux/termux-packages ★17,591): `packages/ca-certificates/build.sh` downloads curl.se's `cacert.pem` (Mozilla list), `TERMUX_PKG_LICENSE="MPL-2.0"` **(verified in file)** — installs to `$PREFIX/etc/tls/cert.pem`, auto-updated on new Mozilla snapshots. Python's certifi (★1,042) packages the same Mozilla list; its API license tag reads "Other" (treat as MPL-2.0 family — legal to confirm before shipping any bundle).
- **License verdict:** the **bundle data is MPL-2.0** → shipping it means MPL compliance for that file (carry license text; copyleft applies to modifications of the bundle file itself, not our app). Kodi/Termux *scripts* are GPL-2.0/GPL-family → reimplement the mechanism, don't copy scripts.
- **Trade-offs:** works on every device/API level and can include a **dev/local CA** (huge for the spike's Docker RTMPS test); but roots freeze at app-build time (Mozilla distrust events wait for an app update) and cost ~200–300 KB in the APK. Refresh = ship new APK (or download-on-first-run, which reintroduces a trust-bootstrapping problem — don't).

## Pattern 3 — Platform TLS (Conscrypt) needs no bundle at all (RootEncoder/HaishinKit)
- **RootEncoder** (Apache-2.0, R1 §1): `TcpStreamSocketJava.kt:67-68` — `SSLContext.getInstance("TLS")`, `init(null, certificates?.let { arrayOf(it) }, SecureRandom())`: null TrustManager ⇒ Conscrypt defaults (system + APEX store, NetworkSecurityConfig rules), optional custom TrustManager injected; hostname verification via `sslParameters.endpointIdentificationAlgorithm = "HTTPS"` (API 24+, `:78-83`). HaishinKit.kt (BSD-3, R2.6) does the same via default `SSLSocketFactory`. ✅ SAFE patterns (both licenses verified earlier rounds).
- **Conscrypt/NetworkSecurityConfig contrast:** NSC (`res/xml/network_security_config.xml`: system/user anchors, `<pin-set>` certificate pinning, cleartext policy) applies **only to the Java stack** (Conscrypt/OkHttp/WebView). Our native librtmp+mbedTLS **ignores NSC entirely** — no pinning, no user CAs, no cleartext policy from XML. Anything NSC would have given us must be replicated (or consciously waived) in the native patch. Pinning in mbedTLS is possible (custom verify callback / single-CA chain) but brittle against rotating ingest certs (YouTube/Twitch) — **not recommended** for v0.4.1.

## Decision matrix for q-trust
| Option | Refresh | Size | Dev- improves? | Verdict |
|---|---|---|---|---|
| **A. OS store parse_path (Keee7 two-path)** | OS/Mainline-pushed by Google/OEM | 0 | No (can't add test CA) | ✅ **Primary** — reimplement APEX→system in `RTMP_TLS_LoadCerts` |
| **B. Bundled Mozilla PEM (Kodi model)** | App update only | +~250 KB | Yes (add dev CA) | ✅ **Fallback/dev only** — via `OBS_RTMP_CA_FILE` env (Round-3 spike step 5); MPL-2.0 file duties if ever shipped default-on |
| **C. Certificate pinning** | App update per rotation | 0 | No | ❌ Reject for RTMPS ingest (brittle) |
| **D. Java-stack TLS (RootEncoder model)** | OS | 0 | Via NSC user CAs | N/A — our RTMP is native libobs; only relevant if a future Kotlin RTMP client appears |

**Recommendation (feeds Round-3 spike step 5 + Proposal step 5):** ship **A** (Keee7 two-path, reimplemented) as the default, keep **B** as the env-pointed fallback used by the local Docker RTMPS test (dev CA), no pinning. Update the Proposal's step 5 wording from "system store" to "APEX conscrypt store → system store, env-file fallback".

---

# ROUND 7 (2026-12-15) — photo-picker → NV12/bitmap-to-frame precedents (Track 1 wiring)

Scope: gallery image → decode/resize/crop → NV12/YUV frame into an encoder/source. Method: `gh` code search, raw-file reads, Keee7 clone inventory. Nothing copied/built/committed. Negative: NexusIRL and Vivid have **no** Bitmap image-source precedent (`Bitmap`/`decodeStream BitmapFactory` code searches in both repos → empty; their overlay paths are GL textures, not CPU frames).

## R7.1 RootEncoder YUV utils + BufferVideoSource (direct NV12 precedent)
- **URL:** https://github.com/pedroSG94/RootEncoder · ★3,078 · pushed 2026-11-25 (Round 1 §1)
- **LICENSE (verified per-file):** `YUVUtil.java:1-16` header = Apache-2.0, ©2024 pedroSG94 → ✅ **SAFE TO BORROW** (Apache notice, keep headers).
- **Mechanisms (verified in source):** `encoder/utils/yuv/YUVUtil.java` — `ARGBtoYUV420SemiPlanar(int[] input, w, h)` (`:140`, ARGB pixels → semi-planar YUV), `CropYuv(src_format, …)` (`:179`), `rotateNV21`/`rotateYV12` (`:91/:118`), `frameToBitmap` reverse path (`:133`). `encoder/input/sources/video/BufferVideoSource.kt` — `Format { H264, H265, AV1, RGB, ARGB, NV21, NV12 }` (`:30-31`), `setBuffer(ByteArray)` feeds encoder (`:57-63`), `NV21Utils.preAllocateBuffers` (`:86`).
- **Fit for Track 1:** exact shape we need — `Bitmap.getPixels(IntArray)` → semi-planar conversion → cached NV12 frame → `obs_source_output_video`. Pure-Java loops are fine for a *still* image (convert once, reuse frame), not per-frame video. This is the conversion we're missing in-tree; port the functions (small, self-contained) rather than linking RootEncoder.

## R7.2 android/platform-samples PhotoPicker (picker wiring precedent)
- **URL:** https://github.com/android/platform-samples · ★1,768 · pushed 2026 (active)
- **LICENSE (verified file):** `LICENSE` = **Apache-2.0** → ✅ **SAFE TO BORROW** pattern (Apache notice).
- **Mechanism (verified):** `samples/storage/.../photowpicker/PhotoPicker.kt` — `ActivityResultContracts.PickVisualMedia` (ImageOnly / ImageAndVideo / SingleMimeType variants, `:21-27`) via `rememberLauncherForActivityResult(PickMultipleVisualMedia(maxItems))` (`:75-79`). The modern Photo Picker needs **no** `READ_MEDIA_IMAGES` permission and returns content `Uri`s — the correct 2025+ wiring for our picker button (vs legacy `ACTION_PICK`/gallery intents).
- **Fit:** UI-layer precedent only (Compose sample; ours is framework Views) — borrow the contract/URI flow: pick → `contentResolver.openInputStream(uri)` → `BitmapFactory.decodeStream` → R7.1 conversion.

## R7.3 Keee7 Java host inventory (image-source-relevant files, per-file SPDX)
- **URL:** https://github.com/Keee7/OBS-for-Android · ★238 (R4.1) · `obs-studio/frontend/cmake/android/java/com/obsproject/studio/`
- **LICENSE (verified per-file):** **all 22 Java hosts carry `SPDX-License-Identifier: GPL-2.0-or-later`** (scanned every file head in clone) → ✅ **SAFE TO BORROW any file below** (keep SPDX header; project is GPL-2.0-or-later).
- **Inventory (no `ObsImageHost` exists — image-file source is a gap in Keee7 too):**
  - `ObsStorageHost.java` — **most relevant to Track 1 wiring**: SAF `DocumentsContract` tree-URI handling (`isTreeUri`/`buildDocumentUriUsingTree`, `:65-66`), persisted URI permissions enumeration (`:126`), dir-create capability probe (`:151-155`), MIME mapping incl. `image/png` (`:177`). Borrow for adopting/persisting picked-image URIs (survives process death; picker URIs alone are transient grants).
  - `ObsCameraHost.java` — YUV path precedent: `PATH_GPU_YUV`/`PATH_CPU_YUV` capability bits (`:51-53`), normalized `YUV_420_888`+`PRIVATE` size/fps probing (`:336-375`) — informs how *our* camera/image sources should negotiate frame formats, though Track 1 can hardcode NV12.
  - `ObsDisplayHost.java` — display/screenshot host, **no** Bitmap/NV12/picker hits (checked) — not image-source material.
  - Others (not image-relevant, listed for completeness): ObsAudioHost, ObsAudioRouteNotifier, ObsBrowserHost, ObsCodecCapabilities, ObsFloatingControlsHost, ObsForegroundService (R4.1), ObsNdiHost, ObsNdiRuntimeInstaller, ObsPermissionHost, ObsPresentationHost, ObsProjectionAudio, ObsProjectionConsentActivity, ObsProjectionHost, ObsProjectionSession, ObsStorageHost (above), ObsThemeHost, ObsUpdateHost, ObsUsbAudioMatcher, ObsUsbHost, ObsWindowInsetsHost.

## R7.4 Conversion engine choice: in-tree swscale beats adding libyuv (for Track 1)
- **libyuv** (upstream `chromium.googlesource.com/libyuv/libyuv`, BSD-3-Clause per upstream — *not* re-verified this round, no official GitHub mirror found; re-verify at vendoring time if ever adopted): NEON `ARGBToNV12`/`Scale`/`Crop` would be the fast option for per-frame conversion. ⚠️ **Unnecessary for Track 1:** a still image converts **once**.
- **In-tree option (verified present):** `libswscale.a` already ships in `third_party/android-deps` (Round 4 costing) — `sws_scale` ARGB→NV12 with crop/scale in the same call, zero new deps, zero new license surface (FFmpeg LGPL posture unchanged). Use swscale for Track 1; revisit libyuv only if a future *animated* image/GIF source needs per-frame conversion.
- **Verdict:** Track 1 conversion = swscale (in-tree) with R7.1's Java as fallback reference for odd sizes; picker = R7.2 contract + R7.3 `ObsStorageHost` URI persistence (both safe-license).

---

# ROUND 10 (2026-12-15) — Track-2 decode precedents, file-by-file (for capture-video.c wiring)

Note first: **our `platform/android/capture-video.c` spike already exists** (881 lines, "SPIKE, unwired" per its header `:12-60`, which lists the 3 wiring steps: CMake `target_sources`, `core/module-registry.c` registration, header/context gate). This round inventories the external precedents against what that file already does, so the Video Media Engineer only builds the gaps.

## HaishinKit.kt (BSD-3) — `HaishinKit/HaishinKit.kt` ★216
License: repo `LICENSE.md` = BSD-3-Clause ©2016 shogo4405 (verified Round 2); sampled files (`AssetVideoSource.kt`, `codec/Codec.kt`) carry **no per-file copyright header** — repo-level license governs → ✅ SAFE TO BORROW patterns (keep BSD-3 notice; `rtc` module's MPL-2.0 libdatachannel irrelevant here).
- `media/source/AssetVideoSource.kt` — the fullest decode loop found anywhere: `MediaExtractor.setDataSource(fd, offset, len)` (`:87-96`), first `video/` track select (`:97`), dimension require (`:99`), **HDR reject** (`color-transfer` 6/7 → "use an SDR video", `:101-103`), rotation zeroed at codec and applied later in `VideoScreenObject` (`:105`), decoder via `MediaCodecList.findDecoderForFormat` (`:106`), Surface configure (`:115-117`); input loop `dequeueInputBuffer(10ms)` → `readSampleData` → `queueInputBuffer(sampleTime)` with **PARTIAL_FRAME flag passthrough** and **encrypted-sample reject** (`:125-148`); output `INFO_OUTPUT_FORMAT_CHANGED` → `MediaFormatUtil.getCropRect` (`:151-153`); pacing anchored on first output PTS (`firstOutputUs` → `waitUntil`, `:160-168`); EOF loop = drain → `codec.flush()` → `seekTo(0, SEEK_TO_PREVIOUS_SYNC)` → reset anchor (`:171-178`). **Output is a Surface** (zero-copy into GL compositor), not NV12 buffers.
- `media/source/AssetAudioDecoder.kt` — same extractor→`MediaCodec.createDecoderByType(format.mime)` (`:67`) shape for audio, previous-sync seek to join position (`:86`), encrypted reject (`:104`).
- `codec/Codec.kt:383` — generic `MediaCodec.createDecoderByType(inputMimeType)` configure path (encoder/decoder shared base).
- `media/MediaMixer.kt:39` — mixes decoded/captured samples into outputs; **not** a decoder (decode feeds it via Surface/`VideoScreenObject`). For us: no direct reuse; only the pacing/clock ideas transfer.

## RootEncoder (Apache-2.0) — `pedroSG94/RootEncoder` ★3,078
License: **per-file Apache-2.0 headers verified** (`AndroidExtractor.kt`, `VideoDecoder.java`, ©2024 pedroSG94) → ✅ SAFE TO BORROW (keep headers/notices, mark changes).
- `encoder/input/decoder/AndroidExtractor.kt` — demux layer: `setDataSource` overloads (path/Uri/FileDescriptor), `readFrame`/`advance`/`getTimeStamp` (= `sampleTime`), drift-corrected pacing `getSleepTime` (accumulative timestamp delta), `seekTo(time, SEEK_TO_PREVIOUS_SYNC)` + timestamp resync, `getVideoInfo` (w/h/fps/duration via safe getters).
- `encoder/input/decoder/BaseDecoder.java` (310 lines) — codec engine: `MediaCodec.createDecoderByType(mime)` (`:143`), `configure(format, surface)` (`:144`), `flush()` (`:173`), `loopMode`/`looped` EOF-restart (`:48-54,192,281`), 10 ms dequeue loops (`:246/:269`).
- `encoder/input/decoder/VideoDecoder.java` (107 lines) — `extract()` = selectTrack + `VideoInfo` + track format; `prepareVideo(surface)`; `changeOutputSurface` (API≥M `setOutputSurface`, else `resetCodec`) — surface-swap pattern, only relevant if we ever go zero-copy.
- `encoder/input/decoder/AudioDecoder.java` — ByteBuffer PCM output path (the Track-2 *audio* precedent; video path is Surface-only).
- `extra-sources/Media3VideoSource.kt` — ExoPlayer → `SurfaceTexture` via `TracksRenderersFactory` + `extractor/Media3Extractor.kt` demux wrapper. Skip for us (would add Media3 dependency; mediandk suffices).

## NexusIRL / Vivid — decode: none of their own
- **NexusIRL** (MIT, R1 §4): `createDecoderByType` and `MediaExtractor` code searches → **empty**. Publish-only; nothing to borrow for Track 2.
- **Vivid** (MIT, R1 §3): exactly one file-source — `feature-streaming/.../source/VideoPlayerVideoSource.kt` (develop branch, read this round) is a thin wrapper over RootEncoder's `MultiFromFile`: `setVideo(uri)` → `prepareVideo/prepareAudio`, `VideoSource` start/stop interface, `glInterface` cast. No own extractor/codec logic. Only transferable bit: SAF `Uri` → prepare flow shape (our picker will hand `capture-video.c` a real path instead, per its header). ✅ safe license, near-zero borrowable code.

## capture-video.c wiring map — what the spike has, what precedents add
Already in spike (`platform/android/capture-video.c`): extractor open/track-scan (`:237-249`), decoder create + explicit `COLOR_FORMAT_YUV420_SEMIPLANAR`(21) request with recreate-on-failure (`:365-382`, same discipline as `encoder-mediacodec.c`), output-format readback of stride/slice-height/color-format (`:171-204`), tight-NV12 CPU copy honoring layout incl. planar branch (`:521-531`), EOF loop = EOS drain → seek 0 → flush/stop-start (`:46-49`), bounded **non-blocking** pump on the video_tick thread (better for a shared tick than Haishin's blocking loop), frames out via `obs_source_output_video2` (`:796-820`) mirroring `capture-camera.c:395-512`. Timestamps are **synthetic equal-interval**, not file PTS.
Gaps for the Video Media Engineer (each traced to a precedent above):
1. **Crop rect** — spike defers crop (`:58`); adopt HaishinKit's `getCropRect(outputFormat)` on format-changed before the tight copy (vertical/anamorphic files).
2. **Rotation** — spike excludes; cheapest correct path is Haishin's metadata approach: read track `rotation-degrees` at create, apply via source rotation instead of baking into the copy.
3. **HDR guard** — adopt Haishin's `color-transfer` 6/7 reject (log once, no output); spike would otherwise silently mis-decode HDR10 as SDR.
4. **Encrypted/PARTIAL_FRAME samples** — skip encrypted samples, pass partial-frame flag through (HaishinKit `:141-148` pattern) instead of feeding garbage to the decoder.
5. **NV21 chroma swap** — spike assumes NV12-ordered semi-planar (`:58-60`); if output format reports NV21, swap chroma pairs during copy (byte pattern in RootEncoder YUV utils, R7.1).
6. **PTS anchoring (when audio lands)** — replace synthetic intervals with HaishinKit/Media3-style first-PTS anchoring (Round 2 P8) so loop restarts don't drift A/V sync.

---

# ROUND 8 (2026-12-15) — dashboard/UI reuse hunt (templates, drag, SKILL.md, pastel tokens)

Scope: reusable dashboard/UI assets for the team (scratch clones only in `/tmp/opencode/scout2/` were not needed — licenses/mechanisms verified via GitHub API + raw file heads). Nothing copied/built/committed. Context: our dashboard is a single-file HTML page (`dashboard.html`/`dashboard/`), so single-file + zero-build assets score highest.

## R8.1 Gridstack.js — drag/resize dashboard grid (hunt 1)
- **URL:** https://github.com/gridstack/gridstack.js · ★9,271 · pushed 2026-12-10 · JS
- **LICENSE (verified file):** `LICENSE` = **MIT** ©2019-2026 Alain Dumesny → ✅ **SAFE TO BORROW** (MIT notice).
- **Borrowable:** the widget-grid engine itself — drag to move, resize handles, 12-col layout, `save()`/`load()` widget state as JSON (persistable into our dashboard settings). This is the standard answer to "draggable dashboard cards" and drops into a single HTML file (CDN or vendored+minified).
- **Fit:** if the dashboard grows card widgets (stream stats, audio meters, scene list), Gridstack is the lowest-risk drag implementation; its layout JSON also matches our settings-store shape.

## R8.2 Muuri / SortableJS — lighter drag alternatives (hunt 1)
- **Muuri** — https://github.com/haltu/muuri · ★10,938 · MIT (GitHub license detection) → ✅ SAFE. Draggable masonry grid with sort/filter/remove animations; last push 2024-05 (dormant — pin a release, vendor it). **SortableJS** — https://github.com/SortableJS/Sortable · ★31,207 · MIT → ✅ SAFE; drag-reorder for lists (cards/tabs), tiny, no framework, actively maintained (2026-03).
- **Verdict:** prefer SortableJS for simple reorder (scene/card lists), Gridstack (R8.1) only if free-form grid+resize is actually wanted; Muuri only if masonry animation matters. All three are single-lib drops — no build step needed.

## R8.3 free-dashboard-templates — true single-file dashboards, one pastel (hunts 1+3)
- **URL:** https://github.com/kmlm0035/free-dashboard-templates · ★1 · single HTML files, inline SVG charts
- **LICENSE (verified file):** `LICENSE` = **MIT** ©2026 getdashboardtemplates.com → ✅ **SAFE TO BORROW** (MIT notice; tiny/new repo — inspect before adopting, claims are author's).
- **Mechanisms (verified in README):** six complete single-file dashboards, **no build/framework/CDN** (one Google Fonts request), charts hand-drawn **inline SVG** (no chart lib), real interactivity (sortable tables, filter chips, tabs, dark mode), accessible defaults (focus styles, reduced-motion, ARIA on charts). Includes **"Vantage" — a soft-pastel e-commerce dashboard** (hunt-3 crossover) and dark house-style themes in others.
- **Fit:** closest match to our `dashboard.html` constraints — steal chart/table/tab code wholesale into our single file; Vantage's palette is a ready pastel system (R8.5/R8.6 give the tokenized version).

## R8.4 SB Admin 2 (StartBootstrap) — full admin theme reference (hunt 1)
- **URL:** https://github.com/StartBootstrap/startbootstrap-sb-admin-2 · ★9,851 · Bootstrap/jQuery
- **LICENSE (verified file):** `LICENSE` = **MIT** ©2013-2021 Start Bootstrap LLC → ✅ **SAFE TO BORROW** (MIT notice).
- **Borrowable:** mature admin shell patterns — sidebar/topbar layout, stat cards, Chart.js area/bar/donut wiring, data-table pages. **Not single-file** (multi-asset Bootstrap build) → for us it's a parts bin (card markup, chart configs) rather than a drop-in; only worth it if the dashboard outgrows single-file.

## R8.5 Open Props — CSS design tokens (hunt 3)
- **URL:** https://github.com/argyleink/open-props · ★5,607 · CSS custom properties
- **LICENSE (verified file):** `LICENSE` = **MIT** ©2021 Adam Argyle → ✅ **SAFE TO BORROW** (MIT notice; it's a tokens-only CSS file, import or copy subsets).
- **Borrowable:** fluid color/font/radius/shadow scales as CSS variables (incl. pastel-friendly hues and playful radii/shadows that suit a cartoon dashboard), dark-mode media handling, easings. Drop-in `:root` token layer under our existing stylesheet — zero JS.

## R8.6 Radix Colors — pastel-capable color ramps (hunt 3)
- **URL:** https://github.com/radix-ui/colors · ★1,776 · pushed 2025-12-17
- **LICENSE:** GitHub-detected **MIT** → ✅ SAFE (spot-check `LICENSE` at vendoring).
- **Borrowable:** 12-step accessible scales per hue (steps 3–5 are the soft/pastel fills, 9–10 solid accents) as CSS variables/classes, light/dark pairs. Pair with R8.5: Open Props for type/radius/shadow/spacing, Radix for semantic color ramps → a complete pastel token system under MIT.

## R8.7 Agent Skills patterns for dashboard work (hunt 2)
- **anthropics/skills** — https://github.com/anthropics/skills · ★208,249 · **no root LICENSE file** (root listing verified: README, `spec/`, `template/`, `skills/`, THIRD_PARTY_NOTICES) → ⚠️ **IDEAS ONLY for contents** (per-skill licenses vary; legal check per skill). Value is the **format**: `SKILL.md` frontmatter (`name`, `description`, optional license/scripts) + progressive-disclosure folders — the template our subagent skills already follow. Borrow the *structure*, not the skill texts, without per-skill license checks.
- **ui-design-brain** — https://github.com/carmahhawwari/ui-design-brain · ★921 · `LICENSE.txt` = **MIT** ©2026 UI Design Brain Contributors (verified head; frontmatter declares `license: Complete terms in LICENSE.txt`) → ✅ **SAFE TO BORROW**. Mechanism (verified `SKILL.md` head): triggers on "build dashboards/UI", requires consulting a `components.md` knowledge base (60+ component patterns) *before* writing UI code — a good pattern for a future team `dashboard-design` skill: small SKILL.md router + reference files, MIT-licensed so we can adapt/copy with notice.
- **shadcnspace** — https://github.com/shadcnspace/shadcnspace · ★901 · MIT (API) → ✅ SAFE. React/shadcn block registry shipping its own `SKILL.md`; relevant only if we adopt shadcn-style components (currently our dashboard is vanilla HTML — noted, not recommended now).
- **ComposioHQ/awesome-claude-skills** (★81,676, no license detected) — discovery index only, ideas-only.

**Round-8 recommendation for the dashboard:** keep single-file; borrow R8.3's inline-SVG chart/table code (MIT), add R8.1 Gridstack *only if* draggable cards become a requirement (else R8.2 SortableJS for list reorder), and tokenize colors/type with R8.5+R8.6 (Open Props + Radix, both MIT) for the cartoon/pastel look. If the team later writes a `dashboard-design` skill, model it on R8.7's ui-design-brain (MIT) shape.

---

# ROUND 11 (2026-12-15) — human-made dashboard references (owner request: not AI-looking)

Fetch log (honest): ✅ fetched drupal.org Gin project + settings docs, developer.android.com Material 3 page, anthropics/skills `frontend-design` + `theme-factory` SKILL.md files. ❌ Fiverr fetches blocked (**403** twice, incl. browser UA) and `websearch` failed (**HTTP 402**) — so **no Fiverr-sourced rules below** (gap noted, nothing invented). ❌ m3.material.io fetches returned empty (JS app) — Material rules traced to the fetched developer.android.com M3 page instead. ⚠️ drupal.org/showcase fetched but is placeholder-grade (same GovCMS card repeated) — no rules taken from it. **Ideas-only round: no code copied from any source** (Gin is a GPL-2.0 Drupal theme; Material/Android docs are guidance facts).

## What the sources actually show
1. **Drupal Gin admin theme** — https://www.drupal.org/project/gin (156,356 sites; from a Claro/Drupal Design System designer): dark mode, **user-settable accent color AND separate focus color**, layout-density setting, minimal toolbar, user-overridable settings. Settings docs: https://www.drupal.org/docs/contributed-themes/gin-admin-theme/specific-settings-within-gin
2. **Material 3 (via Android docs)** — https://developer.android.com/develop/ui/compose/designsystems/material3 : color/typography/shape subsystems; tonal elevation (surface-variant steps) over shadow-only elevation in dark themes; type scale grouped display/headline/title/body/label × L/M/S (bodyLarge 16/24, titleLarge 22/28…) with explicit advice that products need only a reduced set (~5 styles); shape scale 4/8/12/16/24 dp; **NavigationRail for small-to-medium tablets in landscape**; strict on-color pairing for contrast (primary-container on tertiary = the shown ❌ example).
3. **frontend-design skill** — https://github.com/anthropics/skills/blob/main/skills/frontend-design/SKILL.md (per-skill `LICENSE.txt` = **Apache-2.0**, verified — repo root has no license, so this file is ✅ safe-to-adapt): ground identity in the subject's world/vernacular; 1–2 type families with a deliberate scale; <80-char lines; avoid AI tells (gradient numbers-hero default, all-caps labels, single-word italic/accent headlines, numbered markers unless a real sequence, scattered fade/hover motion); motion should answer user actions.
4. **theme-factory skill** — https://github.com/anthropics/skills/blob/main/skills/theme-factory/SKILL.md (per-skill Apache-2.0): a theme = one cohesive hex palette + one complementary header/body font pairing, applied consistently (pattern for our token set, cf. R8.5/R8.6).

## 10 do/don't rules for OUR dashboard (warm charcoal · emoji avatars · drag cards · tablet-first)
1. **DO keep an accent *system*, not a single acid accent** — near-black + one neon accent is a named AI tell; our per-cluster accent bars (red/blue/teal/green) are the human fix. [frontend-design SKILL.md]
2. **DO separate focus color from accent color** — Gin ships both as settings; keep our `--blue` focus-visible distinct from cluster accents, never reuse accent for focus. [drupal.org Gin settings docs]
3. **DO default to comfortable density with ≥48 dp targets** (Gin layout-density setting; our tablet-first cards already do this — don't densify to squeeze more cards). [Gin project page]
4. **DON'T use all-caps eyebrows / single-word italic accents as decoration** — limit eyebrow labels to true section names. [frontend-design "Avoid these default typographic treatments"]
5. **DO adopt a reduced type scale** (~5 styles: headline/title/body/label + one display size, body 16/24 line-height) instead of ad-hoc font sizes. [developer.android.com M3 type table + "five sizes chosen" guidance]
6. **DO tonal elevation on charcoal** — differentiate card tiers with surface-variant background steps, shadows secondary (M3 dark-theme rule). [developer.android.com M3 Elevation]
7. **DO pair on-colors**: text/icons on an accent container use that accent's `on-` color (contrast pairing is a correctness rule, not taste). [developer.android.com M3 Color accessibility]
8. **DO keep the tablet-landscape rail/cluster pattern** — side-oriented navigation/clusters over bottom bars at ~1280 px. [developer.android.com M3 NavigationRail guidance]
9. **DON'T scatter entrance/hover motion** — our per-card `cardIn` nth-child stagger + hover lift is the flagged generic tell; keep motion only where it answers an action (drag lift, poll-update flash). [frontend-design motion rule]
10. **DO lean into the subject-grounded identity** — the team-office metaphor + emoji avatars *are* the distinctive system (derive from the subject's vernacular); keep emoji avatars token-consistent (one size/baseline) and resist adding a generic gradient "big number" hero. [frontend-design "Ground your designs in the subject matter"]
