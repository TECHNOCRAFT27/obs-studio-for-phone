# Issues — bug & feedback tracker

Living list. Add every new report here in plain words, then tick it off when retested.
**Tested:** v0.4.0 from GitHub on Redmi Pad SE. **Next build to test:** rc.3+.
`P0` = blocks main use. `P1` = important, but there is a workaround.

## 1. No camera/mic ask, and no info shown — P0

- **Owner saw:** no permission prompt, no explanation.
- **Likely cause:** the app asks only once, at start, and only if permission is
  missing (`MainActivity.kt:305`). If the tablet remembered an older install,
  Android shows nothing. If refused, the app does not re-ask or explain
  (`MainActivity.kt:250`, `CameraController.kt:61`). "Restart camera" only
  checks again — it never opens the ask.
- **Status:** partly done in v0.4.0 (chip can say "permission denied",
  `MainActivity.kt:153`). Still to do in rc.3: clear on-screen message +
  button to ask again / open tablet Settings.
- **Retest:** remove permission in Settings → Apps → OBS Phone, reopen:
  prompt must appear. Deny once → message must show. Allow → preview changes.

## 2. No test pattern; no green "720p live" sign — P0

- **Owner saw:** no colour-bar pattern first; no green/camera sign showing 720p.
- **Likely cause:** green turns on too early — when the camera is *told* to
  start (`MainActivity.kt:149`, also `:573`), before it is ready
  (`CameraController.kt:189`) or has sent a real picture. The size text is
  tiny, in the bottom chip only (`MainActivity.kt:918`).
- **Status:** done in v0.4.0: correct camera sizes (`CameraController.kt:230`),
  pattern stays until first real frame (`core/mobile-context.c:367`), chip
  shows errors (`MainActivity.kt:291`). Still to do in rc.3: green only after
  real frames; big "720p live" on the preview tag, not just the tiny chip.
- **Retest:** open rc.3, wait 5 seconds. Screenshot: pattern first, then
  camera? Is Camera green, and does it say the size? Tap **Restart camera**.

## 3. Record: stop button and timer not clear — P1

- **Owner saw:** during Record/Test-record, no clear Stop, no counting timer.
- **Likely cause:** Stop and timer exist in code ("■ Stop 00:10",
  `MainActivity.kt:620`; timer badges `:416`), but the text is small
  (`:863`) and the buttons sit low in portrait with no scrolling (`:473`).
  Also, if recording fails to start, the button never switches to Stop —
  only a status line changes (`MainActivity.kt:633`, `jni-bridge.cpp:570`).
- **Status:** in code since rc.2/v0.4.0. Still to do in rc.3: make Stop and
  the timer big and impossible to miss; make a failed start obvious.
- **Retest:** press **Record**, screenshot at once and after 10s (is the
  timer counting?), tap the same button to stop, then play the video in
  Gallery. Tell us: picture + sound OK? (Becomes P0 if it cannot be stopped
  or played.)

## 4. Screen share: consent shows, preview does not — P1

- **Owner saw:** Android consent appeared, but own screen never showed.
- **Likely cause:** preview switches to "screen" before any screen picture
  arrives. The "hold pattern until first frame" fix exists only for the
  camera (`core/mobile-context.c:367`), not for screen (priority at `:342`).
  Screen frames are also dropped on a size mismatch
  (`platform/android/capture-screen.c:223`), and the UI marks sharing on
  without checking start worked (`MainActivity.kt:271`).
- **Status:** done in v0.4.0: foreground-service/token guard
  (`ScreenShareController.kt:59`, `MainActivity.kt:268`). Still to do in
  rc.3: hold pattern until first screen frame; green only after frames flow.
- **Retest:** tap **Share screen** → Start now → wait 5s → screenshot
  (green Screen label? preview follows?), switch to another app, then back.

## 5. Full 360° turn — not yet tested — P1

- **Owner saw:** skipped. Known old bug class: black screen after turning
  (fixed for the old preview renderer in 0.3.5, `CHANGELOG.md:162`; the
  v0.4.0 engine path is different, so it needs a fresh test).
- **Risk spots in code:** surface resize/attach (`MainActivity.kt:136`),
  camera turn applied only if fully started (`CameraController.kt:136`),
  screen resize on turn (`ScreenShareController.kt:104`).
- **Status:** guards in place (stale surface ignored, `MainActivity.kt:352`).
  Still to do: full test on the rc.3 engine build.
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

1. **Permission:** screenshot the moment after opening (was there a prompt?).
2. **Pattern/720p:** screenshot within 2s of opening, and again after 5s;
   include the Camera label text (size/error words).
3. **Record:** screenshot while recording (timer? Stop button?) and say if
   the video plays in Gallery.
4. **Screen share:** screenshot after consent, before switching apps.
5. **Rotation:** say exactly which quarter-turn it broke at.
