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

## Phase working groups (2026-12-15) — owner order: work per phase

In simple words: instead of one mixed list, the team works in
four phase groups at once, each with its own goal, finish line
(exit gate), named roster (from `status.json` org/agents), and
current blocker. A phase is done only when its exit gate is filed
as evidence (see gate-evidence log).

### Phase 1 — Device Proof (camera / clip / RTMPS on your tablet)

| Field | Detail |
|---|---|
| Goal | Prove on your real tablet: camera, recording, rotation, screen share, picker/clip, and locked streaming (gates 1–5 + RTMPS good/bad) |
| Exit gate | Evidence-log rows for gates 1–5 PASS + device RTMPS good (60 s playback) and bad (refused, never LIVE) PASS, filed with exact filenames |
| Roster | Device QA Engineer 🔬 · Tester 🧪 · QA Automation 🤖 · Camera Specialist 🎥 · Video Media Engineer 🎞️ · Critic 🧐 |
| Blocker now | **Owner tablet session** — retests #1–#5 on the v0.4.1-test build, then device RTMPS runs |

### Phase 2 — F-Droid Ship (metadata + submission)

| Field | Detail |
|---|---|
| Goal | Get the app accepted by the free-software F-Droid store: listing file, submission, rebuildable-from-source proof |
| Exit gate | Gate 9 evidence: clean-source rebuild with matching fingerprint, metadata draft filed, `fdroiddata` submission sent |
| Roster | F-Droid Release Owner 📦 · Release Engineer 🚀 · Legal/Play ⚖️ · CI/CD Engineer ⚙️ · Android Builder 🔨 |
| Blocker now | **Nightly first proof** (2026-12-16 03:23 UTC) + remaining dependency build scripts (engine/FFmpeg/jansson) |

### Phase 3 — Dashboard (exists, PC-first now)

| Field | Detail |
|---|---|
| Goal | Keep the dashboard working well on a computer; card dragging stays simple until the next touch (SortableJS swap, see drag decision) |
| Exit gate | Next-touch SortableJS swap retested (mouse + touch + keyboard + saved order survives live refresh), or hand-rolled formally kept |
| Roster | Dashboard Engineer 🖥️ · UI designer 🎨 · Accessibility Engineer ♿ · Explainer 🗣️ |
| Blocker now | None blocking — waits for the next dashboard touch (no v0.4.1 rebuild) |

### Phase 4 — Polish + Assets (icon / banner / screenshots)

| Field | Detail |
|---|---|
| Goal | Final look: app icon, banner, store/release screenshots, and polished release wording |
| Exit gate | Asset pack filed (icon + banner + screenshots incl. pattern-first and REC-timer shots) and Owner-approved |
| Roster | Visual Designer 🖌️ · Marketing 📣 · Community Manager 💬 · Explainer 🗣️ · Localization Engineer 🌍 |
| Blocker now | **Picker/device test** — final screenshots need the test build on your tablet (icon/banner work can proceed now) |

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
work, **(B)** turn on locked live streaming for real in v0.4.1
(technical: RTMPS enablement — build mbedTLS 3.6.8 static for
arm64, flip `CRYPTO`+`USE_MBEDTLS` in the in-tree librtmp, add the
Android certificate-list patch; Scout's concrete plan, effort **M**;
this replaces the earlier throwaway "spike" wording), and **(C)**
get signing ready (secret signature so app stores accept the app).
iPhone work stays paused — no Mac (see Paused below).

### A. Owner-feedback fixes — verify on the tablet

| Agent | Concrete task | Owner check (where relevant) |
|---|---|---|
| UI designer 🎨 | Make/confirm the 4 fixes: big permission pop-up (Allow / Not now); test-pattern banner "Camera not started — tap Restart" + reason; big Stop + frozen timer + "Saved ✓"; "Screen is showing" tag + live Screen dot (technical: permission visibility, test-pattern fallback, record stop/timer state, MediaProjection preview state) | Owner: fresh install → each pop-up/label is impossible to miss, portrait + landscape |
| Tester 🧪 | Write the tablet test steps (one line per fix, pass/fail), run host tests, record results in `docs/device-test-report.md` | Owner: runs the same steps; any fail goes back to UI designer same day |
| Critic 🧐 | Regression hunt around the fixes: rotate while recording, background + return, deny camera permission then Restart (technical: surface/generation guards, dialog exemption) | Owner: rotate + background mid-record — preview and timer survive |
| Explorer 🔍 | Point UI designer at the exact code for each fix (permission request, status line, record button/timer, screen-share source); note anything already done so it is not rebuilt | Owner check: none — report only |
| Planner 📐 | Tick off this sprint list as reports arrive; if any fix's scope is unclear, ask Owner via dashboard ❓ Questions, do not guess | Owner: sees one ❓ only if a real decision is needed |
| Manager 🧭 | Assign A-unit tasks, keep `status.json` current, collect the 4 reports, declare v0.4.1 only when Tester + owner both pass | Owner: dashboard shows each agent's job + state at a glance |

### B. RTMPS enablement in v0.4.1 — locked live streaming, for real (Scout plan, effort M)

In simple words: today a locked live-stream address
(`rtmps://…`, the padlocked version of `rtmp://`) just fails,
because the lock part was switched off in our build. The lock code
already sits inside our borrowed OBS code — we only have to build
the lock library, switch it on, and show the app where the tablet's
list of trusted certificates lives. No rewrite of live streaming.
(Plan: `docs/SCOUT-REPORT.md` latest round, R4.1 + proposal.)

| Step | Who owns it | Concrete task | Owner check (where relevant) |
|---|---|---|---|
| 0. Legal gate first | Legal/Play ⚖️ gates | Confirm the lock library licence is safe to ship and `NOTICE.md` is ready **before** anything merges: mbedTLS 3.6.8 is Apache-2.0 (ship its LICENSE/NOTICE + provenance), librtmp notices stay as-is; Keee7's Java hosts are GPL-2.0-or-later, borrowable if ever needed (keep headers), but its build scripts are ideas-only — reimplement, do not copy (technical: Apache-2.0 inclusion posture, sha256 pin) | Owner: sees the gate ticked + dated here; no merge before it |
| 1. Build the lock library | Coordinator 🧭 implements; Scout 🔎 verifies recipe | Fetch + pin mbedTLS 3.6.8, build it as a fixed built-in part for the tablet chip (technical: static arm64 `-fPIC`, NDK CMake, flags `ENABLE_TESTING=OFF ENABLE_PROGRAMS=OFF GEN_FILES=OFF MBEDTLS_FATAL_WARNINGS=OFF` per Keee7 `build_mbedtls()` recipe; install the three `.a` files + headers into `third_party/android-deps/arm64-v8a/`). Scout double-checks the recipe matches R4.1's proven one before Coordinator builds | Owner check: none yet — nothing installed |
| 2. Flip the switches | Coordinator 🧭 implements; Security 🔐 reviews | Replace the "lock off" switch with both "lock on" switches and link the lock library in (technical: `NO_CRYPTO=1` → `CRYPTO`+`USE_MBEDTLS` in `platform/android/CMakeLists.txt`, behind trial flag `OBS_PHONE_RTMPS`, three `.a`s linked like jansson). Security checks: bad certificates must be refused loudly, stream key never logged (technical: `VERIFY_REQUIRED`, hostname check) | Owner check: none yet |
| 3. Certificate-list patch — **shipped two-path** | Coordinator 🧭 implemented; verified in APK | Locked streamer now trusts Android's certificate lists in shipped order: **APEX store primary** (`/apex/com.android.conscrypt/cacerts/`, refreshed trust store on API 30+), **system list fallback** (`/system/etc/security/cacerts`); fails loudly if neither loads (technical: Android branch in `RTMP_TLS_LoadCerts`, patch `tools/libobs-android/patches/librtmp-android-cacerts.patch`, verified in APK) — without this, every locked stream is wrongly refused | Owner check: none yet |
| 4. Locked-stream test (Docker) | Tester 🧪 verifies on device | On a real tablet, go live for 60 seconds to a test locked server running in a box on the PC (technical: Docker SRS/MediaMTX `rtmps://…:1936`, TLS-first handshake); check the server-side recording plays, the 16 KB checker passes, app size growth is recorded (expected +0.5–0.9 MB), and plain unlocked `rtmp://` still works as before | **Owner test:** type the test `rtmps://` address Tester gives you, tap **Go live**, count to 60 while it says LIVE, then play the recording Tester hands you — picture + sound present |
| 5. Negative control (must-refuse test) | Tester 🧪 verifies; Security 🔐 confirms | Point the app at a locked server with a fake/self-made certificate: the app must refuse and say so plainly — never quietly go live unlocked (technical: `Cert verify failed` log, `rtmp.c:971`) | **Owner test:** use the bad-certificate address Tester gives you, tap **Go live** — app refuses with a clear certificate error and does **not** show LIVE |
| 6. Switch on for everyone | Coordinator 🧭 | Only after steps 4–5 pass: make locked streaming the default, keep plain `rtmp://` working, dated entry here (technical: flip `OBS_PHONE_RTMPS` default ON; x86_64 parity as follow-up) | Owner: repeats step 4's test on the normal build |

**Done when (owner-testable, simple words):** (1) locked test stream
from the tablet plays back with picture + sound after 60 s live;
(2) the fake-certificate test is refused loudly, never silently
live; (3) plain unlocked streaming and recording still work exactly
as in v0.4.0. Effort **M** (legal gate is waiting-time, not work).

#### Decision needed before step 4: how do we trust our own test server? (2026-12-15, Tester flagged)

In simple words: a locked stream only works if the app trusts the
server's padlock certificate (certificate = ID card for a server).
Our test server on your home computer uses a self-made certificate,
so it is not on any trusted list yet. Before step 4 (device test),
pick how the app learns to trust *that test server only*:

| Option | What it means for your testing with a self-made local server | Security risk | Effort |
|---|---|---|---|
| **1. System list (emulator only)** — put our test signer into the fake phone's trusted list (technical: install test CA into emulator `/system/etc/security/cacerts`) | You cannot do this on your real tablet (real tablets block it); only Tester can, on the fake phone — so *you* never get to test step 4 yourself | **Low** for the shipped app (no app change; real checks stay on) — but the test proves nothing about your real tablet's trusted list | **S** for Tester; but leaves owner testing blocked |
| **2. Pin in the app** — hard-code our test server's certificate fingerprint (fingerprint = unique ID number) inside the app so it trusts only that one (technical: cert pinning) | Easy: any test build trusts your home test server on your real tablet, nothing to install | **High if shipped by mistake:** a released app trusting our test signer would trust anyone holding it; also breaks when the test certificate changes. Must be removed before release — easy to forget | **S** to add, **M** in care/removal checks |
| **3. Test-only switch (recommended)** — test builds, and only test builds, also trust a test signer file we point to (technical: build flag + `OBS_RTMP_CA_FILE` fallback from step 3, compiled **out** of release builds) | Easy: Tester gives you a test build + the test address; locked test works on your real tablet. Release builds trust only real padlocks from the system trusted list | **Low, if gated:** risk is only accidentally shipping a test build — so Security checks the release build has the switch off (technical: CI/release check that the flag is absent) | **S** (fallback already planned in step 3) |

**Recommendation: option 3** — your real tablet is the real test
(the fake-phone download is blocked, see dashboard question q3), and
option 3 is the only one that lets *you* test step 4 without putting
a test trust into the released app. Option 1 stays as the release
behaviour. Ask owner via dashboard ❓ `q-trust`; **default if no
reply: option 3**, test builds only. Step 5 (must-refuse test) is
unchanged under every option: a certificate *not* named by the test
file must still be refused loudly.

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
- [ ] Locked streaming (RTMPS, sprint B steps 0–6) passes: 60 s test
  stream plays back, fake-certificate test is refused loudly, plain
  streaming still works — owner-tested on the tablet.
- [ ] Signing prep checklist is ready and the owner has made the
  "make the key / where is the backup" decision.
- [ ] iOS untouched and still marked paused (no Mac).

## CI full-build decision — make the automatic checks test the real app (2026-12-15)

In simple words: CI (the automatic checker that runs on every save)
currently only builds the **stand-in version** of the app — the one
that shows the coloured test pattern because the real engine parts
(video tools FFmpeg, settings tool jansson, and the OBS engine
itself) are not in CI. So CI can go green while the real app would
fail to build. The locked-streaming library CI builds is never even
linked in — it sits unused. Two ways to fix this:

| Option | What it means | Effort + risk |
|---|---|---|
| **Option A — give CI all the real parts**: build FFmpeg + jansson + mbedTLS + the OBS engine for Android inside CI, then build the full app (technical: new pinned build scripts like `tools/android-deps/build-mbedtls.sh`, one per part, installing into `third_party/android-deps/<abi>/`; cache the built parts between runs with `actions/cache` keyed by the scripts' hashes, or CI takes very long) | CI proves the *real* app compiles and links — including locked streaming. Best protection, catches real breakage before the owner ever sees it | **L** (large): FFmpeg and the OBS engine have no ready-made build script in this repo yet (they were built by hand on this computer), so scripts + cache keying + download pinning must be written and kept honest. Risk: slow/flaky CI (cache misses, download failures) can block every save |
| **Option B — cheap guard instead**: CI keeps building what it builds today, but must *say so out loud* and inspect the result: (1) read the build log line that says “full engine” vs “preview-only” and fail/label the artifact if it is preview-only when a full build was expected; (2) open the built app file and check the engine parts are inside it, that they ask for each other by the right names, and that they follow the Play Store size rule (technical: `readelf` audit on the APK in CI — `libobs.so` present, `DT_NEEDED`/`SONAME` name match with no build-machine paths, `LOAD` alignment `0x4000` = 16 KB) | CI can never again silently pass a stand-in app as if it were the real one, and the check catches the exact faults that crashed/could block release builds before (wrong library names at startup, Play Store size-rule rejection) | **S** (small): one audit script + one CI step, using the NDK's `readelf` already installed there. Risk: low. Honest limit: it does **not** compile the full engine, so compile breaks in camera/screen/locked-streaming code are still caught only on this computer and on the owner's tablet |

**Decision: do B now (S), schedule A next (L).** Owner-visible
benefit of B: a green check will mean "the app file is the real app,
with the right engine parts, correctly named and store-sized" — no
more surprise stand-in builds reaching your tablet labelled as
releases, and the startup-crash class of bug (rc.1) fails CI loudly
instead. Owners: Coordinator 🧭 adds the audit step to
`.github/workflows/ci.yml`; Tester 🧪 confirms it goes red on a
preview-only build and green on a full local build; Security 🔐
reviews nothing here beyond keeping the audit read-only. Until A
lands, sprint B's CI mbedTLS step stays inert — do not claim CI
tests locked streaming.

## Next three releases

### v0.4.1 — "Fix what the owner reported + locked live streaming"

- **Goal (one sentence):** the four "Now" fixes are in so nothing
  important on screen can be missed, and live streaming can use the
  padlocked (`rtmps://`) address instead of only the unlocked one.
- **Tasks:**
  - [ ] Bigger, clearer permission pop-up with Allow / Not now.
  - [ ] Test-pattern banner + plain reason when the camera fails.
  - [ ] Clear record Stop, frozen final timer, "Saved ✓" message.
  - [ ] "Screen is showing" tag + live dot during screen share.
  - [ ] Locked streaming: Legal gate → build mbedTLS 3.6.8 → flip
    `CRYPTO`+`USE_MBEDTLS` → Android certificate-list patch →
    Docker locked-server test → must-refuse fake-certificate test
    (sprint B above; technical: RTMPS enablement, effort M).
  - [ ] Re-test everything on the owner's tablet (portrait + landscape).
- **Done when (owner can test this):** tap Record, camera, and screen
  share one after another — every pop-up is impossible to miss, the
  timer clearly stops, and the screen-share tag is visible; then go
  live to Tester's locked test address for 60 s and play the
  recording back, and watch the fake-certificate address get refused.
  Owner says "yes" on the tablet.
- **Effort: M** (medium — screen fixes are small, locked streaming is
  Scout's M; technical: UI/status changes + RTMPS build/link/patch).

### v0.5.0 — "Keep streaming when the app is in the background"

- **Goal (one sentence):** going live keeps working when you leave the
  app, and recordings are easy to find in the phone's Videos/photos
  area (locked streaming itself ships earlier, in v0.4.1).
- **Tasks:**
  - [ ] Keep streaming/recording running in the background with a
    visible "live" notice you can tap to return (technical:
    foreground service, `mediaProjection`/`camera`/`microphone` types).
  - [ ] ~~Decide and build locked streaming~~ — moved to v0.4.1
    (sprint B); here only: keep the unlocked option clearly labelled.
  - [ ] Save recordings where the phone's gallery apps can find them,
    with a sensible file name (technical: MediaStore output).
  - [ ] Test: go live, leave the app for 1 minute, come back — stream
    still alive, timer still counting.
- **Done when (owner can test this):** start a live stream, press Home,
  wait a minute, reopen the app — still live, no freeze. Record a
  clip and find it in the tablet's Videos app without copying files.
- **Effort: L** (large — background running touches the whole app;
  technical: foreground-service lifecycle).

### v0.6.0 — "Ready for F-Droid (the free-software store); Play deferred"

- **Shipping target (owner decided 2026-12-15): F-Droid first,
  Google Play deferred.** F-Droid rebuilds the app themselves from
  our public source, so anyone can check the shipped app matches
  the code we publish.
- **Goal (one sentence):** a privacy-checked, rebuildable-from-source
  release that F-Droid can accept and ship.
- **Tasks:**
  - [ ] F-Droid metadata draft (the listing file: app name, source
    link, licence, build steps) and submit it as a merge request
    to F-Droid's app-list repository (technical: `fdroiddata` MR).
  - [ ] Reproducible builds: a clean build from public source only,
    using the repo's own dependency scripts (`tools/android-deps/`
    pattern — remaining engine/FFmpeg/jansson build scripts still
    to be added, overlaps CI Option A), proven by rebuilding and
    getting the same file fingerprint (checksum).
  - [ ] Privacy page matches what the app really does (what leaves the
    phone, what stays) (technical: `docs/PRIVACY.md` vs manifest).
  - [ ] Store assets: icon, screenshots, short description.
- **Play deferred — blockers parked, not forgotten:** your secret
  signing key (dashboard q2, still owner-only — agents never make
  or hold it) is **no longer on the critical path**; Play app
  enrolment, signed bundle upload, and Play's data-safety forms
  wait until you choose to revive Play.
- **Done when (owner can test this):** install the clean-source
  (F-Droid-style) build on the tablet over the old one — it opens,
  records, and goes live exactly as before, and the privacy
  wording matches what the owner sees the app do.
- **Effort: M** (medium — half paperwork, half build settings;
  technical: F-Droid metadata + reproducible-build proof).

## Paused / backlog — parked until the blocker is gone

| Idea | Why paused (blocker) |
|---|---|
| iPhone version (iOS) | Needs a Mac computer to build and test Apple code — we do not have one yet (technical: AVFoundation/VideoToolbox, needs Xcode). |
| Replay buffer ("save the last 30 seconds") | Needs a memory-heavy ring buffer and careful saving; do after background streaming (v0.5.0) is stable (technical: in-memory frame ring buffer). |
| New live-stream formats (SRT / WHIP) | Needs a server-side decision and testing against a real server first (technical: SRT, WebRTC-WHIP ingest). |
| Remote control from a computer/browser | Needs a secure local-network connection design and pairing flow; security review first (technical: local HTTP/WebSocket control channel). |
| Add media — IMAGE source: photo/logo overlay (Track 1) | **Not blocked — feasible now, effort M.** Still pictures need no video decoder: owner picks a photo → app decodes the still picture → converts it → shows it as a source over the camera (technical: Android Bitmap decode in Kotlin → NV12 → new obs image source). Schedule after v0.4.1 fixes. |
| Add media — VIDEO file source: play a clip file (Track 2) | **Decision adopted 2026-12-15 (Scout costing) — effort M, ~0 MB extra.** Use Android's built-in file reader + hardware decoder, convert pictures to NV12, feed the same source slot as Track 1 (technical: Option B — `AMediaExtractor` + `AMediaCodec` → NV12 → `obs_source_output_video`; `mediandk` already linked, no new libraries). Option A (FFmpeg decoders, L / +3–7 MB) rejected unless exotic containers are ever required. |

### Add media — owner request 2026-12-15, two tracks

- **Track 1 — picture/logo overlay (effort M, no blocker):** in
  simple words, add a button “Add media (picture)”, let the owner
  pick a photo or logo from the tablet, and show it on the preview
  on top of the camera picture. Plan adopted from Scout round 7
  picker precedents (`docs/SCOUT-REPORT.md` R7.1–R7.4):
  - **Steps + owners:** (1) **UI designer 🎨 — picker:** modern
    photo picker, no gallery permission needed (technical:
    `PickVisualMedia` contract, ImageOnly); (2) **Builder (native)
    — decode + convert:** still picture → fit/cut to size →
    picture format the engine uses (technical: Bitmap decode →
    resize/crop → NV12 via in-tree `libswscale` — libyuv is
    unnecessary for a still image; RootEncoder `YUVUtil` /
    `BufferVideoSource`, Apache-2.0, as reference/fallback);
    (3) **Builder — source:** show it as a picture source the
    engine can mix (technical: new `android_image` obs source
    feeding `obs_source_output_video`); (4) **Coordinator 🧭 —
    core:** frame slot already wired (F1/F2); (5) **Legal ⚖️ —
    borrow checklist:** if Keee7's `ObsStorageHost` file is
    borrowed for keeping the picked picture's address after app
    restart (technical: SAF persisted URIs, GPL-2.0-or-later
    per-file SPDX — keep header, pin exact commit, NOTICE entry
    before any copy).
  - **Done when (owner can test):** tap “Add media (picture)” (no
    permission pop-up) → pick a logo/photo → it appears over your
    camera preview → Record 10 seconds → the saved video has the
    logo in the corner → close and reopen the app → logo is still
    there → tap remove and it is gone. Portrait + landscape both
    work.
- **Track 2 — video clip file (effort M, decision adopted):** play a
  saved clip (e.g. a 10-second phone video) as a source beside the
  camera. **Decision (Scout costing, 2026-12-15): Option B** —
  Android's built-in file reader + hardware decoder (technical:
  `AMediaExtractor` + `AMediaCodec` → NV12 → obs source; patterns
  from HaishinKit BSD-3 and RootEncoder Apache-2.0, both
  license-safe; ~0 MB extra, no new libraries).
  - **Steps:** (1) Track 1 first defines the shared frame slot
    (technical: `obs_source_output_video` interface both sources
    use); (2) video-only first cut — read clip samples, decode with
    hardware, loop it (technical: `seekTo(PREVIOUS_SYNC)`,
    stride/crop handling, PTS = picture timestamps); (3) fast
    follow — add the clip's sound track the same way (technical:
    audio decode → `obs_source_output_audio`).
  - **Rejected unless needed:** Option A — FFmpeg decode parts
    (effort L, +3–7 MB, needs a brand-new FFmpeg build script;
    today the FFmpeg parts are demux/encode-only with zero
    decoders). Revisit only if exotic containers/codecs that
    Android cannot read become a hard requirement.
  - **Done when (owner can test):** pick a short clip → it plays
    (looping) beside the camera on the preview → Record 10 seconds
    → saved video shows camera + clip together.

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

## Next assignments — found by Planner, 2026-12-15 (UI designer had no work)

In simple words: the dashboard work is done, so the UI designer
moves to the app itself. These are the small leftovers already
listed in `docs/ISSUES.md` and the checker reports — no new ideas
invented. Priority order for the UI designer:

1. **Truthful screen-share tag (ISSUES #4):** the "SCREEN SHARE" tag
   turns on even if sharing failed to start. Only show it once real
   screen pictures arrive; until then say "waiting for screen…"
   (technical: `sharingScreen` set unconditionally, `MainActivity.kt:318`).
2. **Honest green camera dot + big size (ISSUES #2):** green must mean
   real pictures are flowing, not just "start told to run", and the
   picture size (e.g. 1280×720) should be big enough to read.
3. **Bigger Stop button in portrait (ISSUES #3):** still small/low.
4. **Settings button for "never ask again" (ISSUES #1):** when Android
   will not show the permission pop-up again, offer a button that
   opens tablet Settings so the owner is never stuck.
5. **Locked/unlocked server label (checker round 4):** the server box
   still says "(unencrypted)" even for locked `rtmps://` addresses —
   make the label follow the address typed
   (technical: `MainActivity.kt` server-URL label).

Other idle agents (done cards in `status.json`), next scoped jobs:
Explorer — settle the green-dot conflict (ISSUES says optimistic,
order board says frame-driven) in code + fix the SIGNING.md table
that still says key files are not ignored (`.gitignore:61-62` now
ignores them). Critic — rotation risk audit (ISSUES #5) + re-check
UI items 1–5 when landed. Security — record the sprint-B step-2
review (bad certificates refused loudly, secret key never logged)
and check the release build keeps the test-trust switch off
(q-trust option 3). Legal/Play — release-condition drafts: exact
mbedTLS version+hash pin text, in-app licence block, Play
data-safety wording once the lock is on. Marketing — screenshot
shot-list mapped to the ISSUES retest screenshots (2 s/5 s pattern,
REC timer) plus draft release-page lines; post nothing yet.
Instructions — add the RTMPS good/bad test steps (Tester lab
procedure) and q-trust default to the owner's instruction sheet.
GitHub reporter — mark in `docs/GITHUB.md` that green CI today means
a preview-only app build until CI Option B lands. Advisor — short
ship-order note for the Manager (commit the built RTMPS checkpoint,
then owner retest gate, then CI guard, then signing key decision q2).

Owner decision needed (Coordinator: add as dashboard question):
`q-plan-1` (from Planner 📐): "When Android says 'never ask again'
for camera permission, show a button that opens tablet Settings
(team pick), or a help page inside the app instead?" Note: "Reply:
Settings button / in-app help. Default: Settings button."

## How a release earns its version number

A release (technical: version tag in `CHANGELOG.md`) is only claimed
when: (1) its "done when" checks pass on a real device, (2) the
changelog entry is written in plain words, and (3) this roadmap gets a
new dated entry at the top saying what shipped and what is next.

## v0.4.1 ship gate — checklist in order (2026-12-15)

In simple words: v0.4.1 may be released only when every gate below
passes, in this order. “Owner” = you, on your tablet. “Agent” =
the team member named. No gate is passed by someone saying so —
each one needs the evidence written next to it. (Gates A–C wording
matches `docs/MARKETING.md` §9.1; this section adds the release
steps after them.)

**Current evidence snapshot — 2026-12-15 (Planner round 13):**
locked-streaming legal gate **OPEN** (allowed to proceed);
RTMPS **host half proven** by Tester (test servers run on this
computer: good locked server completes a TLS handshake, bad
hostname is refused — device half still pending, gates 6–7);
CI **Option B live** (automatic ELF audit in CI, gate 10);
x86 preview slice **in flight** (UI designer; not a ship gate);
gates 1–5 **awaiting your tablet retest on the v0.4.1-test build**;
q-trust and signing q2 have only short dashboard replies so far
(“ok” / “sure”) with no numbered pick / no key-made evidence —
treated below as **unanswered**, defaults apply. Statuses:
**OPEN** = not passed yet · **PASS-evidenced** = proof filed ·
**WAITING-OWNER** = ball is with you.

| # | Gate | Who | Status 2026-12-15 | Pass evidence needed |
|---|---|---|---|---|
| 1 | Owner retest #1 — permission (ISSUES #1) | Owner tests; Tester checks screenshots | **WAITING-OWNER** — retest on v0.4.1-test build | Deny → **Allow camera & mic** shows → tap → pop-up returns; Allow → real camera preview. Whole-screen screenshot + INSTRUCTIONS Task 2 answers |
| 2 | Owner retest #2 — test picture first, honest green (ISSUES #2) | Owner tests; Tester checks | **WAITING-OWNER** — retest on v0.4.1-test build (agent side: stall watchdog landed, UI round 20) | Screenshot at ~2 s shows test pattern, by ~5 s real camera; Camera label green with readable size after real frames; Restart camera recovers (Task 3) |
| 3 | Owner retest #3 — Record stop/timer (ISSUES #3) | Owner tests; Tester checks | **WAITING-OWNER** — retest on v0.4.1-test build | Record 10 s: timer counts, plain status line shows; **Stop** works; saved clip plays in Gallery with picture **and** sound (Task 4) |
| 4 | Owner retest #4 — screen share (ISSUES #4) | Owner tests; Tester checks | **WAITING-OWNER** — retest on v0.4.1-test build (screen-following was owner-confirmed earlier; tag-truth fix still to verify) | Preview follows your screen (not black/pattern only), tag says screen share only when true, still works after switching apps and back (Task 6) |
| 5 | Owner retest #5 — full turn (rotation, ISSUES #5) | Owner tests; Critic reviews | **WAITING-OWNER** — retest on v0.4.1-test build (Critic rotation code-risk audit done) | Slow 360° turn (portrait → landscape → upside-down → portrait) live **and** while recording: no black/frozen/stuck frame, quarter-turn named if it breaks (Task 7). **Fail ⇒** keep release possible, but delete the rotation bullet from the release text and keep “rotation retest pending” (MARKETING §9.1 Gate B) |
| 6 | RTMPS good smoke — locked stream works (sprint B step 4) | Tester 🧪 runs lab + Owner on tablet | **OPEN** — host half PASS-evidenced (Tester: good server up, TLS 1.3 handshake OK); device half pending | 60 s LIVE to test locked server (`rtmps://…`), timer counting, server-side recording plays back picture+sound, plain unlocked `rtmp://` still works. Tester report with log + Owner “playback OK” |
| 7 | RTMPS bad smoke — fake padlock refused (sprint B step 5) | Tester 🧪 + Security 🔐; Owner taps | **OPEN** — host half PASS-evidenced (Tester: bad hostname mismatch refused on host); in-app refusal still to prove | Bad/self-made certificate server refused loudly (“Cert verify failed”), **never** shows LIVE/unlocked. Log line + Owner screenshot of the refusal |
| 8 | q-trust answer — test trust choice | Owner picks (dashboard ❓ q-trust); Planner records | **WAITING-OWNER** — only a short “ok” so far, no numbered pick; **default: option 3** test-only switch at build time, release stays strict | Numbered answer (1/2/3) present, **or** default applied as just stated. Which path was used is written in the test report |
| 9 | F-Droid readiness — public source + rebuild proof (was: Play signing q2) | Coordinator 🧭 + Legal ⚖️ on evidence; Owner only for the deferred Play key | **OPEN** — shipping target is now F-Droid (owner decision 2026-12-15); q2 signing key still **WAITING-OWNER** but **no longer critical-path** (Play deferred); **default: F-Droid path** | Evidence: build recipe in repo from public source only (`tools/android-deps/` scripts + remaining engine/FFmpeg/jansson steps), clean rebuild proof (same APK fingerprint), F-Droid metadata draft + `fdroiddata` merge request ready. Key-made/backup evidence needed **only if Play is revived**; until then v0.4.1 ships on GitHub/F-Droid path as a clearly labelled test-signed download |
| 10 | CI note — which automatic check ran | Coordinator 🧭 / Tester 🧪 (agents) | **PASS-evidenced** — CI Option B live in `.github/workflows/ci.yml` (`llvm-readelf` ELF audit: no machine paths in `DT_NEEDED`, `libobs.so` SONAME/links, 16 KB `0x4000`; preview-only builds warned by name). Option A (full deps in CI) still future | CI log shows full-vs-preview mode + ELF audit result, **or** a dated accepted-risk note here. No “CI tested the full app” claim without it. (Legal gate for RTMPS: **OPEN**, evidence in `NOTICE.md` §7 — needed before any Block 2 claim) |

### Gate-evidence log — dated proof filed (newest first)

**Gate snapshot (2026-12-15):** owner tablet retests still pending
(gates 1–5 on the refreshed test build), the RTMPS device half is
still open (host side proven, tablet good/bad runs pending),
CI's first nightly proof lands tomorrow (2026-12-16 03:23 UTC),
Play legal/signing is parked deferred (RTMPS licence gate itself
already open), and the shipping path is now F-Droid first.

| Gate | Evidence | Date | Filed by |
|---|---|---|---|
| Gate 10 — CI | **CI churn fix landed** — docs-only changes no longer trigger full runs (paths-ignore), dependency cache decoupled, job timeouts added; Coordinator commit today | 2026-12-15 | Coordinator 🧭 |
| Gate 10 — CI nightly | **First nightly pending** — scheduled 2026-12-16 03:23 UTC; QA Automation watching for its result | 2026-12-15 (pending 2026-12-16 03:23 UTC) | QA Automation 🧪 |
| Dashboard (non-gate note) | **Drag decision recorded** — keep hand-rolled drag for v0.4.1, SortableJS at next touch, Gridstack only if resize needed (see decision note below) | 2026-12-15 | Planner 📐 (Scout costing) |
| Gates 1–5 — owner retests | **Test APK refreshed on the v0.4.0 release** (watchdog + MediaStore + DM + rotation + false-LIVE fixes); owner tablet retest still pending on this build | 2026-12-15 | Coordinator 🧭 |
| Legal/release condition — FFmpeg linked libs | **Proof filed:** avfilter is NOT shipped in the app; linked-libs evidence recorded in `NOTICE.md` §5 (Legal round 9) | 2026-12-15 | Coordinator 🧭 (Legal round 9) |
| RTMPS legal gate (precondition for gates 6–7 Block 2 claim) | **OPEN** — licence check passed, GPL election written in `NOTICE.md` §7; trial may proceed, release conditions still owed | 2026-12-15 | Legal/Play ⚖️ |
| Gates 6–7 host half — RTMPS TLS good/bad | **PASS (host only)** — good test server completes TLS handshake; bad-hostname certificate refused on host; device half still OPEN | 2026-12-15 | Tester 🧪 |
| Gate 10 — CI Option B | **PASS-evidenced, live** — ELF audit step in CI (`llvm-readelf`: library names, 16 KB rule, preview-only warning) | 2026-12-15 | Tester 🧪 / CI |
| Gate 4 — screen share (ISSUES #4) | **Owner PASS** — owner confirmed picture follows the screen (Dec 15); tag-truth fix still to verify on v0.4.1-test build | 2026-12-15 | Owner 🙋 (via Coordinator) |
| Gates 2–3 — camera/record (ISSUES #2–#3) | **Owner FAIL, pending** — camera chip text not yet right/readable; fixed build awaiting owner retest | 2026-12-15 | Owner 🙋 (via Coordinator) |
| Gate 5 — rotation (ISSUES #5) | **Code fixes landed, untested** — rotation code-risk fixes in, but no tablet full-turn evidence yet | 2026-12-15 | Critic 🧐 / Coordinator 🧭 |
| Gate 1 — ☐ ready to tick | Expected evidence: whole-screen screenshot `camera-chip-YYYYMMDD-HHMM.png` + INSTRUCTIONS Task 2 line (`Permission popup: appeared yes/no · after Allow: preview changed yes/no · after Deny+tap button again: popup returned yes/no · text I saw: …`) · **PASS condition:** popup appeared, returned after Deny+button, Allow changed preview to real camera | ☐ ______ | ☐ ______ |
| Gate 2 — ☐ ready to tick | Expected evidence: `camera-chip-YYYYMMDD-HHMM.png` at ~2 s and ~5 s (+ `logcat-camera.txt` only if camera still fails) + Task 3 line (`Camera chip: green/grey + text… · size shown: yes/no (…) · after Restart camera: back yes/no · portrait+landscape both OK: yes/no`) · **PASS condition:** pattern at 2 s, real camera by 5 s, chip green with size shown, back after Restart in both orientations | ☐ ______ | ☐ ______ |
| Gate 3 — ☐ ready to tick | Expected evidence: while-recording screenshot (`camera-chip-YYYYMMDD-HHMM.png`) + `recording-playback.mp4` of Gallery playback + Task 4 line (`Record: REC timer counting yes/no (…) · status line text: … · Stop worked yes/no · Gallery playback: picture OK yes/no, sound OK yes/no`) · **PASS condition:** timer counting, status line plain, Stop works, playback picture+sound OK | ☐ ______ | ☐ ______ |
| Gate 4 — ☐ ready to tick | Expected evidence: whole-screen screenshots after **Start now** (+5 s) and after switching apps and back (`camera-chip-YYYYMMDD-HHMM.png`) + Task 6 line (`Screen share: preview follows my screen yes/no · tag text: … · black/test-pattern instead: yes/no · after switching apps and back: still OK yes/no`) · **PASS condition:** preview follows screen, tag truthful, still OK after switch-back | ☐ ______ | ☐ ______ |
| Gate 5 — ☐ ready to tick | Expected evidence: whole-screen screenshot per quarter-turn + `recording-playback.mp4` of the record-through-turns file + Task 7 line (`Rotation 360: preview alive all 4 ways ✅/❌ · black gap >1s at: …/none · upright each way ✅/❌ · record-through-turns file: plays yes/no + shape OK/squashed · … background→turn→return: back by itself ✅/❌`) · **PASS condition:** alive + upright all 4 ways, no black gap >1 s, file plays with OK shape, returns by itself after background+turn | ☐ ______ | ☐ ______ |
| Gate 6 — RTMPS good ☐ ready to tick | Expected evidence: `good-cert-30s.png` + `good-cert-60s.png` + Task 9a line (`RTMPS good (:1933): LIVE yes/no · timer reached …s · cert/lock error: none/“…” · stopped OK yes/no`) · **PASS condition:** LIVE shown, timer reaches 60 s, no cert/lock error, stopped OK (server playback checked by Tester) | ☐ ______ | ☐ ______ |
| Gate 7 — RTMPS bad ☐ ready to tick | Expected evidence: `bad-cert-5s.png` + `bad-cert-60s.png` + Task 9b line (`RTMPS bad (:1934): refused fast yes/no (about …s) · LIVE shown yes/no · error text: …`) · **PASS condition:** refused fast with clear certificate error, LIVE **never** shown at 5 s or 60 s | ☐ ______ | ☐ ______ |

### Release steps — only after gates 1–10

1. **Bump the version in all four places** (`docs/CONFIG.md` bump
   steps): `CMakeLists.txt` project `VERSION 0.4.0 → 0.4.1`;
   `core/mobile-context.c:15` `MOBILE_VERSION "0.4.1"`;
   `platform/android/app/build.gradle.kts` `versionName "0.4.1"` and
   `versionCode 10 → 11` (code must rise on every uploaded build).
   No `-rc` suffix for this release.
2. **Write the release notes in the app record:** new `[0.4.1]`
   entry in `CHANGELOG.md`; update status/version lines in
   `README.md` (badge + “Current” line) (technical: PROCESS §4).
   If shipping with RTMPS claimed, also finish the stale-label
   sweep (unlocked wording, CONFIG/PLAYSTORE data-safety).
3. **Verify once more:** host build + tests
   (`cmake --build build` + `ctest`), build the APK, run the CI
   ELF audit on it (engine libraries present, names correct,
   16 KB rule OK).
4. **Commit on `main` and tag** (never tag a side branch):
   `git tag -a v0.4.1 -m "…"`, then `git push origin main --tags`.
5. **Pick the release variant — never mix them:** gates 6+7 passed
   *in full*, plus Legal's pin/licence checks done ⇒ **Block 2**
   (WITH RTMPS, `docs/MARKETING.md` §10 + §9.3 title). Anything
   less (pending, partial, failed) ⇒ **Block 1** (WITHOUT RTMPS
   claim, §10 + §9.2 title — the default). Fill `[release URL]` /
   `[repo URL]` (Gate D) before publishing.
6. **Publish:** `gh release create v0.4.1 --title "<chosen title>"`
   with the chosen block as the body and the APK attached.
   Never attach signing keys. If gate 9 (F-Droid readiness) is
   still open, the release text must keep its “GitHub download,
   F-Droid pending, not on Play Store (deferred)” limits — the
   Play signing key (q2) does not block this ship.
7. **Pin the first comment immediately** (`docs/MARKETING.md` §14):
   paste the §14 comment right after the release goes live, with
   the streaming line chosen *before* pasting (Block 2 wording if
   Block 2 shipped, otherwise the “unencrypted RTMP only” line) —
   never edit that line afterwards. Then announcements, and a
   dated entry at the top of this roadmap saying what shipped.

## v0.4.1 release runbook — exact steps in order (Coordinator, at ship time)

In simple words: when every ship gate above has passed, the
Coordinator runs these steps top to bottom. Tick each line off
with its evidence; do not skip ahead.

- [ ] 1. **Verify gates 1–10 evidence is filed** (screenshots, RTMPS logs, q-trust path used, gate-9 F-Droid state, CI mode) — Coordinator 🧭
- [ ] 2. **Bump version — place 1 of 4:** `CMakeLists.txt` project `VERSION 0.4.0 → 0.4.1` — Coordinator 🧭
- [ ] 3. **Bump version — place 2 of 4:** `core/mobile-context.c:15` `MOBILE_VERSION "0.4.1"` — Coordinator 🧭
- [ ] 4. **Bump version — place 3 of 4:** `platform/android/app/build.gradle.kts` `versionName "0.4.1"` — Coordinator 🧭
- [ ] 5. **Bump version — place 4 of 4:** same file `versionCode 10 → 11` (must rise every upload) — Coordinator 🧭
- [ ] 6. **CHANGELOG + README:** add `[0.4.1]` entry; update README status/badge lines; sweep stale “unencrypted-only” wording if claiming RTMPS — Coordinator 🧭
- [ ] 7. **Host tests:** `cmake -S . -B build -G Ninja -DOBS_MOBILE_TESTS=ON && cmake --build build && ctest --test-dir build --output-on-failure` all pass — Coordinator 🧭
- [ ] 8. **APK build + ELF audit:** build debug APK; confirm engine audit passes (libraries present, `DT_NEEDED`/`SONAME` names correct, 16 KB `0x4000`) — Coordinator 🧭
- [ ] 9. **Commit on `main`** with the version bump + notes (no keys, no binaries) — Coordinator 🧭
- [ ] 10. **Tag:** `git tag -a v0.4.1 -m "…"` on `main` only — Coordinator 🧭
- [ ] 11. **Push:** `git push origin main --tags` — Coordinator 🧭
- [ ] 12. **Pick variant:** Gate C (RTMPS good+bad) passed in full ⇒ Block 2 (WITH RTMPS); anything less ⇒ Block 1 (WITHOUT claim, default) — Coordinator 🧭 (Owner 🙋 only if Gate C evidence is disputed)
- [ ] 13. **Publish release:** `gh release create v0.4.1 --title "<chosen §10 title>"` with the chosen block as body (links filled) + APK asset attached; never attach signing keys (assets and Block 1/2 variant unchanged — store path is F-Droid, Play deferred) — Coordinator 🧭
- [ ] 14. **Pin first comment:** paste `docs/MARKETING.md` §14 comment immediately, streaming line chosen *before* pasting, then pin it — Coordinator 🧭
- [ ] 15. **Dashboard update:** set `latestRelease` in `status.json` to v0.4.1 (version, release URL, fixed list) + refresh `updated` line — Coordinator 🧭
- [ ] 16. **Notify:** tell the Owner 🙋 the release is live (link + “test it on your tablet”); forum/announcement posts only after step 14 — Coordinator 🧭

### v0.4.1 changelog draft — paste-ready, no version bump yet (2026-12-15)

Draft only, in `CHANGELOG.md` style. Coordinator: move this into
`CHANGELOG.md` at runbook step 6. Delete the **[Gate C]** bullet
unless the device smoke passes in full.

#### Fixed

- **Streaming could never connect:** the internet permission
  (`INTERNET`) was missing, so live streaming could never reach a
  server.
- **Black preview:** camera sizes now come from the list the camera
  reader really supports (YUV_420_888 sizes); the preview stays on
  the test pattern until the first real picture arrives
  (first-frame gate — never black by design); a watchdog notices a
  stalled camera (no new pictures) and fails loudly instead of
  hanging; turning the tablet (rotation) detaches and re-attaches
  cleanly instead of leaving a black or frozen preview.
- **Honest on-screen states:** the green camera dot and the
  screen-share tag now mean real pictures are flowing — not just
  “start was tapped”; Record/Go-live status lines say started,
  saved, stopped, or failed in plain words.

#### Added

- **Findable recordings:** recordings are saved through the
  phone's media library (MediaStore) into `Movies/recordings`, so
  clips show up in Gallery/Photos apps with no file copying.
- **Open Settings button:** if Android says “never ask again” for
  camera/mic permission, a button opens the tablet's app settings
  instead of leaving a dead end.
- **[Gate C — delete this bullet if the device smoke fails] Locked
  streaming built in:** `rtmps://` addresses now use the padlocked
  connection (technical: mbedTLS in librtmp, Android certificate
  stores) — claim “device-proven” only after the 60-second good
  test plays back **and** the fake-certificate test is refused.

### Block 1 vs Block 2 decision criteria — when may we claim RTMPS? (2026-12-15)

In simple words: Block 2 (release text that claims locked
streaming works) is allowed **only** when all of this proof is
filed — anything less means Block 1 (no RTMPS claim), which is
always the safe default:

- **Block 2 allowed iff ALL pass:** owner retests #1–#4 PASS
  (gates 1–4); device good smoke PASS — 60 s locked LIVE, timer
  counting, recording plays back picture+sound, plain unlocked
  streaming still works (gate 6); device bad smoke PASS — fake
  certificate refused loudly, never LIVE (gate 7); legal/pin
  release checks done (exact version + hash pinned, licence texts
  shipped); release links/version ready. Both smoke halves are
  required — one half alone is not enough.
- **Block 1 (default) if anything above is pending, partial, or
  failed** — including “code is built” or “host test passed”:
  that never counts as device proof.
- **Rotation bullet:** the “360° turn verified” line survives in
  either block **only if** gate 5's full-turn tablet test passes;
  if it fails, delete that bullet (and keep the “rotation retest
  pending” limit line) — this alone does not change Block 1 vs 2.

**Who decides:** the Coordinator 🧭, on filed evidence only — no
owner vote is needed, and an RTMPS claim never ships on a vote;
the Owner 🙋 is asked only if the Gate C evidence itself is
disputed.

## Post-v0.4.1 order — decision note (2026-12-15)

In simple words: after v0.4.1 ships, four candidate jobs compete.
Pick the order by what you can see and use soonest, with the
riskiest/biggest job not blocking the quick wins:

| Order | Job | Owner-visible payoff | Risk / effort |
|---|---|---|---|
| **1st — B. Media image (Track 1)** | Photo/logo overlay on the picture | You see it immediately: logo in recordings and live streams; you asked for “add media” | **Low risk, M.** Still pictures only; also builds the shared frame slot Track 2 needs |
| **2nd — C. Media video (Track 2, Option B decoder)** | Play a saved clip as a source | You see it immediately: clip beside camera, recorded together | **Medium risk, M.** Builds directly on B; watch decoder picture-format quirks and hardware sharing on weak tablets (technical: MediaCodec stride/crop, encoder contention) |
| **3rd — A. Background streaming** | Keep streaming/recording with the app closed (technical: foreground service) | Biggest single payoff: press Home / pocket the phone and the stream keeps going | **Highest risk, L.** Android version rules for keep-running services, battery/heat, store permission declarations; needs a careful security + store review first |
| **4th — D. CI Option A (full parts in CI)** | Automatic checker builds the real full app (technical: FFmpeg + jansson + mbedTLS + engine deps, cached) | **None directly** — you never see it; fewer broken releases reach your tablet | **L, flaky-CI risk.** No build scripts exist yet; slow/cache-miss runs can block every save. Do the caching groundwork opportunistically in parallel, but it must not block features |

**Recommendation: B → C → A → D.** B is a fast, visible win that
unblocks C; A is valuable but big and policy-sensitive, so it goes
after the media pair; D is worthwhile insurance, never a blocker —
Option B's cheap ELF guard (already live) covers the worst silent
failures until D lands.

## Dashboard drag decision — keep simple for v0.4.1 (2026-12-15, Scout costing)

In simple words: dragging dashboard cards works today, so do not
rebuild it for this release.

- **Keep hand-rolled drag for v0.4.1 — effort 0, low risk.** It
  already does mouse + touch + keyboard dragging, remembers your
  card order, and plays nicely with the live dashboard refresh
  (technical: dual HTML5/Pointer paths, `localStorage` order,
  sig-guarded renders never touch card order).
- **Adopt SortableJS at the next dashboard touch — effort S.**
  One small library replaces both drag paths, keeps the same
  saved order and layout, keeps our keyboard arrows
  (technical: MIT, ~45 KB, within-cluster groups only).
- **Gridstack only if resizing/free-form layout becomes a stated
  requirement — effort M.** It adds resize + free positions, but
  fights our current card layout and would need keyboard-access
  rework and a saved-layout migration. Muuri: not recommended
  (dormant, re-packs cards).
