# Roadmap — where the app goes next

> **How to update this page:** add a new dated entry at the top of its
> section, newest first. Never rewrite old entries — add what changed,
> what we learned, and what is next. Last updated: **2026-12-15**.

In plain words: this page is the plan. It says what we are fixing now,
what the next three releases will do, and what is paused until its
blocker is gone. Timing is a guess until a release passes its
"done when" checks; the checks are what count.

## Where we are today — 2026-12-15

Version **0.4.0** is out (the app can show the camera/screen, record a
video file, and go live). The owner tried it on a real tablet and
reported four things that are hard to see or understand. Those four
fixes are "Now" below. Nothing on this page is promised until the
owner has tested it on the tablet and said it works.

## Now — fix what the owner saw on the tablet (from the v0.4.0 report)

Dated 2026-12-15. These four fixes are the top priority, in this order:

1. **The "can I use your camera/mic?" pop-up is easy to miss.**
   Make it big, centred, and plainly worded, with a clear **Allow** /
   **Not now** choice (technical: permission request visibility,
   `CAMERA` required, mic optional).
2. **When the camera cannot start, the test picture is easy to miss.**
   Keep the coloured test pattern (technical: test-pattern fallback
   source) on screen, add a plain banner "Camera not started — tap
   Restart", and say why in the status line.
3. **It is not clear when recording has stopped, or how long it ran.**
   One big **Stop** target, the timer freezes at the final length, and
   a short "Saved ✓" confirmation shows (technical: record
   stop/timer state).
4. **Screen-share preview is not obvious.**
   When the screen is shared, show a clear "Screen is showing" tag on
   the preview and a live dot on the Screen chip (technical:
   MediaProjection / `android_screen` preview state).

## Next three releases

### v0.4.1 — "Fix what the owner reported"

- **Goal (one sentence):** the four "Now" fixes above are in, so
  nothing important on screen can be missed.
- **Tasks:**
  - [ ] Bigger, clearer permission pop-up with Allow / Not now.
  - [ ] Test-pattern banner + plain reason when the camera fails.
  - [ ] Clear record Stop, frozen final timer, "Saved ✓" message.
  - [ ] "Screen is showing" tag + live dot during screen share.
  - [ ] Re-test everything on the owner's tablet (portrait + landscape).
- **Done when (owner can test this):** tap Record, camera, and screen
  share one after another — every pop-up is impossible to miss, the
  timer clearly stops, and the screen-share tag is visible. Owner
  says "yes, all four are fixed" on the tablet.
- **Effort: S** (small — mostly wording and labels on screen, no new
  features; technical: UI/status-line changes only).

### v0.5.0 — "Keep streaming when the app is in the background, and lock the stream"

- **Goal (one sentence):** going live keeps working when you leave the
  app, the live stream is sent with a lock (encrypted), and recordings
  are easy to find in the phone's Videos/photos area.
- **Tasks:**
  - [ ] Keep streaming/recording running in the background with a
    visible "live" notice you can tap to return (technical:
    foreground service, `mediaProjection`/`camera`/`microphone` types).
  - [ ] Decide and build the locked (encrypted) live-stream option, or
    clearly label the unencrypted one if we decide against it
    (technical: RTMPS vs RTMP decision).
  - [ ] Save recordings where the phone's gallery apps can find them,
    with a sensible file name (technical: MediaStore output).
  - [ ] Test: go live, leave the app for 1 minute, come back — stream
    still alive, timer still counting.
- **Done when (owner can test this):** start a live stream, press Home,
  wait a minute, reopen the app — still live, no freeze. Record a
  clip and find it in the tablet's Videos app without copying files.
- **Effort: L** (large — background running touches the whole app;
  technical: foreground-service lifecycle + RTMPS handshaking).

### v0.6.0 — "Ready to put in a public app store"

- **Goal (one sentence):** a signed, privacy-checked build that either
  store (Google Play, or the free-software F-Droid store) could accept.
- **Tasks:**
  - [ ] Real release signing, kept secret and never put in GitHub
    (technical: upload keystore in CI secrets, `signingConfigs`,
    signed AAB for Play).
  - [ ] Privacy page matches what the app really does (what leaves the
    phone, what stays) (technical: `docs/PRIVACY.md` vs manifest).
  - [ ] F-Droid listing prep: reproducible build notes, licence files
    for borrowed code (technical: `docs/PLAYSTORE.md`, metadata).
  - [ ] Store assets: icon, screenshots, short description.
  - [ ] Owner decision: try Play first, F-Droid first, or both.
- **Done when (owner can test this):** install the store-style signed
  build on the tablet over the old one — it opens, records, and goes
  live exactly as before, and the privacy wording matches what the
  owner sees the app do.
- **Effort: M** (medium — half paperwork, half build settings;
  technical: release signing + store metadata).

## Paused / backlog — parked until the blocker is gone

| Idea | Why paused (blocker) |
|---|---|
| iPhone version (iOS) | Needs a Mac computer to build and test Apple code — we do not have one yet (technical: AVFoundation/VideoToolbox, needs Xcode). |
| Replay buffer ("save the last 30 seconds") | Needs a memory-heavy ring buffer and careful saving; do after background streaming (v0.5.0) is stable (technical: in-memory frame ring buffer). |
| New live-stream formats (SRT / WHIP) | Needs a server-side decision and testing against a real server first (technical: SRT, WebRTC-WHIP ingest). |
| Remote control from a computer/browser | Needs a secure local-network connection design and pairing flow; security review first (technical: local HTTP/WebSocket control channel). |

## Who owns what next (agent by agent)

| Agent | Owns next | For which release |
|---|---|---|
| Coordinator 🧭 | Keeps this roadmap honest: dates, order, and saying "not done" until the owner's tablet test passes | All |
| UI designer 🎨 | The four visibility fixes (pop-ups, banners, Stop/timer, screen-share tag) | v0.4.1 |
| Tester 🧪 | Re-tests each fix on the tablet steps above; emulator still blocked by network, so owner tests matter most | v0.4.1, then v0.5.0 |
| Critic 🧐 | Hunts for regressions in each release (e.g. rotation, background return) before the owner sees it | All |
| Planner 📐 | Keeps this page updated with dated entries, newest first | All |
| Security 🔐 | RTMPS decision input, key handling, foreground-service permissions review | v0.5.0, v0.6.0 |
| Legal/Play ⚖️ | Signing checklist, privacy page, F-Droid/Play store paperwork | v0.6.0 |
| Marketing 📣 | Demo video + community posts, timed to releases that pass their "done when" checks — not before | v0.5.0 onwards |
| Repo Scout 🔎 | Watches borrowed-code licences (e.g. RootEncoder) and finds safe options for RTMPS/backlog items | v0.5.0, backlog |
| Explorer 🔍 | Audits the code before each release so nothing is rebuilt twice | All |

## How a release earns its version number

A release (technical: version tag in `CHANGELOG.md`) is only claimed
when: (1) its "done when" checks pass on a real device, (2) the
changelog entry is written in plain words, and (3) this roadmap gets a
new dated entry at the top saying what shipped and what is next.
