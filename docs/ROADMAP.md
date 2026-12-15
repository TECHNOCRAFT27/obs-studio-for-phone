# Roadmap — where the app goes next

> **How to update this page:** add a new dated entry at the top of its
> section, newest first. Never rewrite old entries — add what changed,
> what we learned, and what is next. Last updated: **2026-12-15**.

In plain words: this page is the plan. It says what we are fixing now,
what the next three releases will do, and what is paused until its
blocker is gone. Timing is a guess until a release passes its
"done when" checks; the checks are what count.

## Team work protocol — how the team hands work around (2026-12-15)

In simple words: nobody sits idle waiting, and nobody invents work
the owner never asked for. Work always flows through the Manager.

1. **An agent finishes a job → it asks the Manager for the next job.**
   (technical: each agent ends its report with
   `NEXT FOR MANAGER: <suggestion>`.)
2. **The Manager (coordinator) assigns work.** If the Manager has no
   job ready, the Manager asks the Planner what new work to create.
3. **The Planner finds new work from everyone's reports.** If the
   Planner also has no scope or idea, the Planner asks the Owner —
   through the **❓ Questions** box on the dashboard
   (technical: `dashboard.html` / `status.json`). The Planner does
   not guess what the owner wants.
4. **House rules:** every agent ends every report with
   `NEXT FOR MANAGER: …`; the Manager keeps the dashboard
   (`status.json`) up to date after each assignment; the Owner can
   interrupt or redirect the team at any time in chat, and that
   instruction beats this page until it is updated.

Flow, in one line: agent → Manager → (work or Planner) → (work or
Owner ❓) → back to Manager → assigned agent.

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

## v0.4.1 sprint — who does what, starting 2026-12-15

In simple words: this is the short job list that gets us to v0.4.1.
Three buckets: **(A)** prove the four owner-feedback fixes really
work, **(B)** a small throwaway trial of locked streaming
(technical: RTMPS spike — Scout found the lock code, mbedTLS 3.x,
already inside our borrowed OBS code, so this is a build/link job,
not writing a new lock), and **(C)** get signing ready (secret
signature so app stores accept the app). iPhone work stays paused —
no Mac (see Paused below).

### A. Owner-feedback fixes — verify on the tablet

| Agent | Concrete task | Owner check (where relevant) |
|---|---|---|
| UI designer 🎨 | Make/confirm the 4 fixes: big permission pop-up (Allow / Not now); test-pattern banner "Camera not started — tap Restart" + reason; big Stop + frozen timer + "Saved ✓"; "Screen is showing" tag + live Screen dot (technical: permission visibility, test-pattern fallback, record stop/timer state, MediaProjection preview state) | Owner: fresh install → each pop-up/label is impossible to miss, portrait + landscape |
| Tester 🧪 | Write the tablet test steps (one line per fix, pass/fail), run host tests, record results in `docs/device-test-report.md` | Owner: runs the same steps; any fail goes back to UI designer same day |
| Critic 🧐 | Regression hunt around the fixes: rotate while recording, background + return, deny camera permission then Restart (technical: surface/generation guards, dialog exemption) | Owner: rotate + background mid-record — preview and timer survive |
| Explorer 🔍 | Point UI designer at the exact code for each fix (permission request, status line, record button/timer, screen-share source); note anything already done so it is not rebuilt | Owner check: none — report only |
| Planner 📐 | Tick off this sprint list as reports arrive; if any fix's scope is unclear, ask Owner via dashboard ❓ Questions, do not guess | Owner: sees one ❓ only if a real decision is needed |
| Manager 🧭 | Assign A-unit tasks, keep `status.json` current, collect the 4 reports, declare v0.4.1 only when Tester + owner both pass | Owner: dashboard shows each agent's job + state at a glance |

### B. RTMPS spike — small trial, spike verdict, no shipping yet

A "spike" (technical: time-boxed feasibility build) answers one
question: can we turn on the locked stream with code we already
have, without breaking the app? It is thrown away or kept only if
the verdict is go.

| Agent | Concrete task | Owner check (where relevant) |
|---|---|---|
| Repo Scout 🔎 | Spike report: build mbedTLS for the tablet chip size, link it into the stream output, check file alignment (16 KB rule) and app size (technical: in-tree `obs-outputs` `USE_MBEDTLS`+`CRYPTO`, `find_package(MbedTLS 3...<4)`) | Owner check: none — paper spike, nothing installed |
| Security 🔐 | Review the spike: the app must refuse a bad/unknown certificate loudly, never silently send unlocked (technical: CA bundle must ship/load — librtmp warns and degrades if empty; `MBEDTLS_SSL_VERIFY_REQUIRED`; stream key never logged) | Owner: later, on a test build — a wrong-certificate server shows a clear error, not a silent "live" |
| Tester 🧪 | If the spike builds: connect to a test locked server, measure connect time + errors (technical: local SRS/MediaMTX `rtmps://` ingest, TLS-first handshake) | Owner: same steps on tablet only if Manager promotes the spike |
| Manager 🧭 | Go / no-go decision recorded here with a dated entry: go → moves to v0.5.0 tasks; no-go → stays unencrypted-but-labelled (technical: RTMPS vs RTMP decision record) | Owner: approves go/no-go before any v0.5.0 promise is made |

### C. Signing prep — get the store signature ready (no secrets in GitHub)

| Agent | Concrete task | Owner check (where relevant) |
|---|---|---|
| Legal/Play ⚖️ | Prep checklist only: where the secret key will live (never in the repo), Play vs F-Droid differences, what the owner must decide/backup (technical: upload keystore in CI secrets, `signingConfigs`, signed AAB, `docs/PLAYSTORE.md`) | Owner decision: "make the key" + where the backup copy lives (offline, not GitHub) |
| Security 🔐 | Check the prep: key files git-ignored, CI uses secrets, debug builds unchanged for testers | Owner check: none — but owner is told plainly: losing the key = losing the store listing identity |
| Explorer 🔍 | Confirm current build is still debug-signed and version numbers line up (technical: `versionCode`/`versionName`, `CMakeLists.txt`) | Owner check: a test build still installs over the old one |
| Marketing 📣 | Hold public claims; only prepare a screenshot shot-list from the 4 fixed screens, to be taken after Tester passes them (technical: no store assets until v0.6.0) | Owner: approves screenshots before anything is posted |

### Sprint done when (owner-testable)

- [ ] All 4 fixes pass Tester's tablet steps **and** the owner says
  "yes" on the tablet (portrait + landscape).
- [ ] RTMPS spike has a written go / no-go with Security's verdict.
- [ ] Signing prep checklist is ready and the owner has made the
  "make the key / where is the backup" decision.
- [ ] iOS untouched and still marked paused (no Mac).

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
