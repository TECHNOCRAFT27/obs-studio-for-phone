# GitHub Report — OBS Studio for Phone

Living report from read-only GitHub checks. Newest report first.
Repo: https://github.com/TECHNOCRAFT27/obs-studio-for-phone

---

## 2026-12-15

Checked: 2026-12-15 (UTC). Short version: **CI is green. Latest release is v0.4.0. No open issues. No open pull requests.**

### Repo basics

- Link: https://github.com/TECHNOCRAFT27/obs-studio-for-phone
- What it is: Native mobile streaming studio built on libobs: OBS scenes, filters and RTMP, Android first. GPL-2.0-or-later.
- Default branch: `main`
- Created: 2026-12-10
- License: GPL-2.0 (GNU General Public License v2.0)
- Stars: 0
- Forks: 0
- Watchers: 0
- Topics: android, camera, gles, ios, libobs, livestream, mediaprojection, obs, obs-studio, rtmp, kotlin, librtmp, livestreaming, open-source, streaming

Source: `gh repo view`

### Latest CI runs

`gh run list -L 5` — all 5 passed. In simple words: every job below passed (✅).

1. **Passed** — `feat(dashboard): KFC-style live order board + RTMPS roadmap sprint`
   - When: 2026-12-15 07:39 UTC, took 1m51s
   - Jobs: host build and tests — passed; android APK build — passed; android toolchain wiring — passed
   - Link: https://github.com/TECHNOCRAFT27/obs-studio-for-phone/actions/runs/49489909495

2. **Passed** — `feat(ui): wide dashboard grid, agent table, camera-live chip honesty`
   - When: 2026-12-15 07:35 UTC, took 1m42s
   - Jobs: host build and tests — passed; android APK build — passed; android toolchain wiring — passed
   - Link: https://github.com/TECHNOCRAFT27/obs-studio-for-phone/actions/runs/49489366436

3. **Passed** — `fix(round3): failStop teardown, frame-counter resets, ERR lifecycle`
   - When: 2026-12-15 07:21 UTC, took 1m50s
   - Jobs: host build and tests — passed; android APK build — passed; android toolchain wiring — passed
   - Link: https://github.com/TECHNOCRAFT27/obs-studio-for-phone/actions/runs/49487300545

4. **Passed** — `feat(round2): permission CTA, attach retry, record statuslines, scree…`
   - When: 2026-12-15 07:10 UTC, took 2m2s
   - Jobs: host build and tests — passed; android APK build — passed; android toolchain wiring — passed
   - Link: https://github.com/TECHNOCRAFT27/obs-studio-for-phone/actions/runs/49485579912

5. **Passed** — `docs(research): scout report — 11 repos license-checked for reuse`
   - When: 2026-12-15 06:31 UTC, took 1m53s
   - Jobs: host build and tests — passed; android APK build — passed; android toolchain wiring — passed
   - Link: https://github.com/TECHNOCRAFT27/obs-studio-for-phone/actions/runs/49479992080

No failed jobs in these 5 runs.

### Releases

`gh release list` — latest first.

**Latest release: v0.4.0**

- Name: v0.4.0 — capture, recording, streaming + black-preview fixes
- Published: 2026-12-15 06:24 UTC
- Type: full release (not a pre-release)
- Link: https://github.com/TECHNOCRAFT27/obs-studio-for-phone/releases/tag/v0.4.0
- File attached: `obs-phone-0.4.0.apk` — 27,114,675 bytes (about 27 MB), **2 downloads**
  - Download link: https://github.com/TECHNOCRAFT27/obs-studio-for-phone/releases/download/v0.4.0/obs-phone-0.4.0.apk

Recent releases before that:

| Version | Date (UTC) | Type | Downloads shown |
|---|---|---|---|
| v0.4.0-rc.2 — OBS-style UI, capture indicators, timers | 2026-12-13 | Pre-release | `obs-phone-0.4.0-rc.2.apk` — 1 download |
| v0.4.0-rc.1 — Phase 2 capture, recording and streaming | 2026-12-13 | Pre-release | `obs-phone-0.4.0-rc.1.apk` — 2 downloads |
| v0.3.5 — renders on device, rotation redraw fixed | 2026-12-11 | Release | 2 downloads |
| v0.3.4 — installs on older phones (J7 Prime) + EGL init fix | 2026-12-11 | Release | 1 download |
| v0.3.3 — fix: surface attach failed | 2026-12-11 | Release | 1 download |
| v0.3.2 — Phase 1 device gate passed | 2026-12-11 | Release | 1 download |
| v0.3.1 — Phase 1 preview you can install | 2026-12-11 | Release | 2 downloads |
| v0.3.0 — Phase 1: Android core | 2026-12-11 | Release | No file listed |
| v0.2.1 — REA/Ghidra deep analysis | 2026-12-10 | Release | No file listed |

### Open issues and pull requests

- Open issues: **none** (0 open). `gh issue list` returned nothing.
- Open pull requests: **none**. `gh pr list` returned nothing.

As expected — nothing waiting there.

### What happened on GitHub this week

- 10 Dec: Repo created. First listed release v0.2.1.
- 11 Dec: Fast run of releases v0.3.0 to v0.3.5 — Phase 1 Android core, install fixes, and on-device rendering fixes.
- 13 Dec: v0.4.0 release candidates rc.1 and rc.2 — Phase 2 capture, recording and streaming, plus OBS-style UI.
- 15 Dec morning: v0.4.0 full release published with the APK file (2 downloads so far).
- 15 Dec later that morning: 5 more CI runs on `main` — research docs, round 2 fixes, round 3 fixes, dashboard UI work, and the KFC-style live order board. All 5 passed, all 3 jobs in each run passed.

So code on `main` has moved after v0.4.0 was published (runs at 06:31, 07:10, 07:21, 07:35 and 07:39 UTC, release was at 06:24 UTC).

### Needs owner / coordinator action?

- **Red CI? No.** Latest 5 runs are all green.
- **Open issues/PRs waiting? No.** None open.
- **New release needed? Not urgent, but owner may want one.** `main` is ahead of v0.4.0 by today's later commits. If those changes should be installable by people, cut a new release (or a new rc) when ready. Nothing is broken, so this is a timing choice, not a fix-it-now problem.
