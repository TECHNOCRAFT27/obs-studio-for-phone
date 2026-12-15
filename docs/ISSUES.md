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
    (2) The size (e.g. 1280x720) shows only in the "opening..." line
    (`CameraController.kt:142`) and is replaced by "camera live" once green
    (`:206`), so the size cannot be read while live.
- **Retest:** open the new build, wait 5 seconds. Screenshot at 2s and 5s:
  pattern first, then camera? Does Camera turn green (its label may read
  "camera live", not the size)? Tap **Restart camera**.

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
