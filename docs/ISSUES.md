# Issues — bug & feedback tracker

Living list. Add every new report here in plain words, then tick it off when retested.
**Tested by owner:** v0.4.0 from GitHub on Redmi Pad SE.
**Code checked:** 2026-12-15, commit `3d2aa07` (round-2 fixes).
`P0` = blocks main use. `P1` = important, but there is a workaround.
Status words: **Fixed in code** = fix is in the app, owner still must test it ·
**Needs owner retest** = waiting for the tablet check · **Still open** = not fully fixed yet.

## 1. No camera/mic ask, and no info shown — P0

- **Owner saw:** no permission prompt, no explanation.
- **Likely cause (was):** app asked only once at start (`MainActivity.kt:305`
  old); if refused, no re-ask and no explanation — a dead end.
- **Status 2026-12-15: Fixed in code — needs owner retest.** Now there is a
  big yellow message + red **Allow camera & mic** button when permission is
  off (`MainActivity.kt:587`), tapping it re-asks (`:139`, `:599`), and
  **Restart camera** re-asks too instead of failing quietly (`:617`).
  - *Tester sub-item (permission dead-end after deny):* was valid in v0.4.0;
    now fixed as above. **Still open, small:** if Android says "never ask
    again", the button cannot reopen the pop-up and there is no
    "open tablet Settings" button yet (no Settings link in `MainActivity.kt`).
- **Retest:** remove permission in Settings → Apps → OBS Phone, reopen:
  prompt must appear. Deny → **Allow camera & mic** button must show; tap it
  → pop-up again. Allow → preview changes to real camera.

## 2. No test pattern; no green "720p live" sign — P0

- **Owner saw:** no colour-bar pattern first; no green/camera sign showing 720p.
- **Status 2026-12-15: Fixed in code — needs owner retest** (one part still open).
  - Pattern stays until first real camera frame (`core/mobile-context.c:370`).
  - Camera sizes now come from the list the camera reader really supports
    (`CameraController.kt:230`, done in v0.4.0), and the picture size passed
    to the encoder is capped at 1920 so big tablets do not fail
    (`platform/android/jni-bridge.cpp:280`).
  - *Tester sub-item (attach never retried):* was valid in v0.4.0 — a failed
    first attach stayed black for good. Now fixed: attach retries 5 times,
    300 ms apart (`MainActivity.kt:167`).
  - **Green-dot truth (checked in code 2026-12-15):** the old claim "green
    turns on when told to start" is **no longer true**. Green now has one
    single trigger: the camera session reports `camera live`
    (`CameraController.kt:206`, sent only after the session is configured
    and frame requests are running, `:183`-:202) -> `MainActivity.kt:340`
    turns the chip on (green dot at `:1050`); any failure line turns it off
    (`:341`). Starting/restarting the camera no longer turns it on early
    (`:190`, `:652`). The dashboard line "Camera box turns green when it
    works" (`dashboard.html:397`) now matches the code.
  - **Still open, small:** (1) green means "session live", not yet "first
    real picture seen" -- the picture itself still waits for the first
    frame (`core/mobile-context.c:370`), and a camera that stalls after
    going live would keep the chip green (no watchdog turns it off).
    (2) The size (e.g. 1280x720) was replaced by "camera live" once green,
    so it could not be read while live.
  - **Spec (a) — stall watchdog (to build, ~50 lines, 3 files):** if the
    camera goes quiet, the app notices and restarts it by itself.
    *Signal:* the native side already counts every frame it hands over
    (`platform/android/capture-camera.c:359`, getter
    `mobile_android_camera_frames()` `:421`, reset on reader open `:153`)
    — but Kotlin cannot read it yet. Add `nativeCameraFrames(): Long`
    (`EngineBridge.kt` after `:63`, ~2 lines; JNI wrapper in
    `platform/android/jni-bridge.cpp` calling the getter, ~12 lines,
    same pattern as `nativeIsRecording`).
    *Watchdog (lives in `CameraController.kt`, ~35 lines):* it already runs
    on the engine thread with the camera callbacks (`:21`), so no locks are
    needed. Arm it where "camera live" is sent (`:210`): every 1 second,
    read the frame count; if it changed (including a reset to 0), remember
    it and the time. If the camera is live but the count has not moved for
    **5 seconds** (~150 missing frames at 30 fps), treat it as stalled.
    *Restart action:* show "camera failed: no frames (stalled)" — the word
    "failed" already turns the chip off (`MainActivity.kt:353`), no UI
    change needed — then reuse the existing teardown `failStop()` (`:50`,
    closes session/device, stops native capture, bumps the generation
    counter so old callbacks cannot resurrect it) and re-run
    `start(force = true)` once after 500 ms. Cap: at most **3 automatic
    restarts**, then stop trying and leave the message "...tap Restart
    camera". Clear the watchdog in `stop()`/`failStop()` (remove the
    posted checks) so backgrounding cannot leak it. Rotation is safe: it
    never stops frames (`refreshRotation()` `:151` is settings-only).
    *Owner sees:* green dot goes grey, pattern comes back on the preview,
    status says stalled/restarting, then green returns only on the next
    "camera live".
  - **Spec (b) — big size while live (built in working tree, uncommitted at
    time of writing 2026-12-15, ~15 lines, 2 files):** keep the exact
    "camera live" trigger, just append the size after it.
    `CameraController.kt` stores the picked size (`liveSizeLabel` `:47`,
    set `:98`) and sends `camera live 1280x720@30` (`:210`) instead of
    plain "camera live"; `MainActivity.kt` accepts any line starting with
    "camera live" (`:352`), pulls the size out with a small pattern match
    (`:448`) and shows it big (20sp, green) in the on-preview tag
    (`bigSize` passed `:513`, drawn `:1227`). So while green, the tag reads
    ON PREVIEW · CAMERA / 1280x720 / camera live … — size and green always
    together. (Line numbers from the working tree; re-check after commit.)
- **Retest:** open the new build, wait 5 seconds. Screenshot at 2s and 5s:
  pattern first, then camera? Is Camera green and is the size big in the
  top-left tag? Leave it running 60s, turn the tablet, start a recording:
  chip must stay green, no flicker/off-on (that would mean the watchdog in
  spec (a) false-triggered once built). Tap **Restart camera**. Note: the
  owner cannot force a real stall (covering the lens still sends black
  frames), so the stall itself is a tester test with a forced-stall build.

## 3. Record: stop button and timer not clear — P1

- **Owner saw:** during Record/Test-record, no clear Stop, no counting timer.
  Stop + timer existed in code, but a failed start was easy to miss.
- **Status 2026-12-15: Fixed in code — needs owner retest.** After pressing
  Record or Go live, the app now asks the engine what really happened and
  shows a plain line in the deck (`MainActivity.kt:96`, `:692`, `:758`):
  "Recording… saved to Movies/recordings", "Recording stopped — saved…",
  or red "Recording failed — see status ERR line" (same idea for live).
- **Still open, small:** the Stop button text is still small and low in
  portrait; no bigger button yet.
- **Retest:** press **Record** → screenshot at once and after 10s (timer
  counting? status line shown?), tap Stop → play the video in Gallery.
  Tell us: picture + sound OK? (Becomes P0 if it cannot be stopped/played.)

## 4. Screen share: consent shows, preview does not — P1

- **Owner saw:** Android consent appeared, but own screen never showed.
- **Status 2026-12-15: Fixed in code — needs owner retest** (one part still open).
  - Preview now holds the test pattern until the first real screen frame
    arrives — never black by design (`core/mobile-context.c:373`, frame
    counter in `platform/android/capture-screen.c`).
  - *Tester sub-item (sharingScreen set unconditionally):* **still valid.**
    The UI still sets `sharingScreen = true` right after calling start,
    without checking it worked (`MainActivity.kt:314`). The new gate stops
    a black picture, but the "ON PREVIEW · SCREEN SHARE" tag can still claim
    screen share while the pattern is showing.
- **Retest:** tap **Share screen** → Start now → wait 5s → screenshot
  (does the preview follow your screen? what does the tag say?), switch to
  another app, then back.

## 5. Full 360° turn — not yet tested — P1

- **Owner saw:** skipped. Known old bug class: black screen after turning
  (fixed for the old preview renderer in 0.3.5, `CHANGELOG.md:162`; the
  v0.4.0 engine path is different).
- **Status 2026-12-15: Still open — needs owner retest.** No dedicated
  rotation fix landed since v0.4.0, but the new attach retry (`#2`) also
  helps a failed attach after a turn. Risk spots unchanged:
  camera turn applied only if fully started (`CameraController.kt:136`),
  screen resize on turn (`ScreenShareController.kt:104`).
- **Retest:** with preview live, turn portrait → landscape → upside-down →
  portrait slowly. Then repeat while recording. Screenshot any black screen
  and say which way round it happened. (Becomes P0 if black/stuck.)

## How to report a bug (owner)

Every time, send all three things:

1. **A screenshot of the whole tablet screen** — not cropped. We need the
   top line, the "ON PREVIEW" tag, and the bottom Camera/Screen/Pattern labels.
2. **Portrait or landscape**, and the buttons you tapped, in order.
3. **What you expected to see** vs what you saw, in your own words.

Per bug, also:

1. **Permission:** screenshot the moment after opening (prompt? Allow button?).
2. **Pattern/720p:** screenshot within 2s of opening, and again after 5s;
   include the Camera label text (size/error words).
3. **Record:** screenshot while recording (timer? Stop button? status line?)
   and say if the video plays in Gallery.
4. **Screen share:** screenshot after consent, before switching apps.
5. **Rotation:** say exactly which quarter-turn it broke at.

## 6. repo.txt safety (Test diagnostics) — audited 2026-12-15

**Verdict: SAFE today, with two structural LEAK-RISKs to fix (below). No stream
key, RTMP URL, preference value, token, or filesystem path can reach repo.txt
through any current field.** The owner pastes repo.txt into chat and it is also
copied to the clipboard (`MainActivity.kt:556`) and written to app-specific
external files (`:540-550`), so treat its contents as public.

### What's collected (per field)

Kotlin header — `EngineBridge.collectDiag()` (`EngineBridge.kt:112-133`):

| Field | Lines | Verdict |
| --- | --- | --- |
| timestamp | `:119-121` | SAFE |
| app versionName/versionCode | `:122` | SAFE (public build info) |
| device manufacturer/model/device | `:123` | SAFE (fingerprintable, not secret; intended) |
| Android release/SDK, ABI | `:124-125` | SAFE |
| heap used/max MB | `:126` | SAFE |

Test handler — `runTestDiagnostics()` (`MainActivity.kt:508-562`):

| Field | Lines | Verdict |
| --- | --- | --- |
| camera/mic permission granted/denied; record/screen-notification `unknown` | `:513-525` | SAFE (booleans only; no values) |
| catch-block `error: ${e.message}` (+ same message in toast/status) | `:530-538` | **LEAK-RISK (low, future)** — verbatim exception text; today `collectDiag()` does no I/O so messages are generic, but a future I/O/native throw could embed an absolute path or URL |
| save location / clipboard destination | `:540-556` | SAFE — the path itself is never written into the content |

Native block — `mobile_engine_diag()` (`core/mobile-context.c:1316-1407`), fed
by `nativeDiag` (`platform/android/jni-bridge.cpp:883-905`):

| Field | Lines | Verdict |
| --- | --- | --- |
| `engine: created`, uptime | `:1357-1359` | SAFE (literal + elapsed) |
| canvas size/fps, `not configured` sizes | `:1360-1369` | SAFE (integers) |
| display source name | `:1370` (derived `:1346-1355`) | SAFE (fixed literals only) |
| pattern/camera/screen/image/video/mic active + frame counts | `:1372-1387` | SAFE (counts only; `img_path`/`vid_path` in ctx are never emitted) |
| recording on/off + elapsed | `:1388-1394` | SAFE (recording path never emitted) |
| streaming on/off + elapsed + dropped frames | `:1395-1403` | SAFE — **no URL, key, or service settings are read at all** |
| `last_error: %s` (caller string) | `:1404-1405` | **LEAK-RISK (structural)** — printed verbatim, unsanitised; see below |

Direct answers:

- **Stream key / RTMP URL (incl. URL-with-key): cannot appear.** `nativeStartStreaming`
  (`jni-bridge.cpp:662-668`) passes url+key only to `mobile_engine_start_streaming`;
  on failure it sets the literal `"streaming start failed"`. The diag reads only
  `streaming_output` presence/elapsed/dropped (`mobile-context.c:1395-1403`) and
  never queries the RTMP service (`rtmp-service.c` `get_url`/`get_key`).
- **User-entered URLs: not included.** `serverUrl`/`streamKey` state
  (`MainActivity.kt:103-104`, persisted server_url `:569,:1271`; key cleared
  `:1221`, password-masked `:1293`) are never passed to `collectDiag()`,
  `nativeDiag()`, or `runTestDiagnostics()`. Prefs (`:144`, `MODE_PRIVATE`) are
  never read by the diag path — no token/pref value can leak.
- **Filesystem paths with username: none emitted.** No path field exists in any
  diag format string. All 15 `set_error()` call sites in `jni-bridge.cpp` are
  fixed literals (`:96,:110,:162,:321,:394,:408,:423,:492,:609,:668,:740,:813,:859`)
  or the EGL error (`:124,:144`), whose formats are fixed text + hex codes/sizes
  (`gfx/egl-context.c:50-57,103-105,119,131,138,158,168,182,281,316,345`).

### The two LEAK-RISKs

1. **`last_error` passthrough** (`mobile-context.c:1404-1405` ←
   `jni-bridge.cpp:890-902` from `g_last_error` `:55,:64-68`): printed/logged
   verbatim. Safe today only because every current writer uses a literal. Any
   future `set_error(url/key/path…)` silently lands in repo.txt + clipboard.
2. **Kotlin catch-block `e.message`** (`MainActivity.kt:532,537`): verbatim
   exception text in repo.txt and on screen. Same future-proofing concern.

### Rule (banned from repo.txt, permanently)

Never add: stream key, RTMP/server URL (or any user-typed text), prefs values,
tokens/passwords, file paths, or source/output/service settings dumps.
Diag may carry only: literals, enums, booleans, counts, sizes, elapsed times,
version/device strings, and fixed-format error codes.

### Fix list (Coordinator: assign Builder next match — no code changed in this audit)

- [ ] Sanitise/allowlist `last_error` before it enters repo.txt (e.g. fixed
  whitelist of known literals, or strip `://`, `/`, and long tokens) — do not
  print the raw caller string.
- [ ] Replace catch-block `e.message` in the diag text with a fixed
  `"error: diagnostics failed"` (keep detail, if needed, only as an error-code
  class name, never the message).
- [ ] Add a guard comment at `collectDiag()` / `mobile_engine_diag()` stating
  the banned-fields rule above so future fields get reviewed before merging.
