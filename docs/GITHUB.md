# GitHub Report — OBS Studio for Phone

Living report from read-only GitHub checks. Newest report first.
Repo: https://github.com/TECHNOCRAFT27/obs-studio-for-phone

---

## 2026-12-15

Checked: 2026-12-15 ~10:05 UTC (`gh run list -L 5`). Short version: **Option A Android job passed twice in full mode — but whole CI runs are not finished green yet, so the preview-only caveat stays (see verdict below). Latest release is v0.4.0. No open issues. No open pull requests.**

> ⚠️ **TODAY'S VERDICT (simple words) — Option A has run for Android, full CI run is NOT green yet, so keep the preview-only caveat.**
> - **Yes, Option A ran.** `.github/workflows/ci.yml` now builds the real deps (FFmpeg + jansson + mbedTLS, arm64, cache-backed) and the audit step now *requires* `libobs.so` in the APK — a preview-only Android build would fail.
> - **First Option A run** ([49509647835](https://github.com/TECHNOCRAFT27/obs-studio-for-phone/actions/runs/49509647835), 2026-12-15 ~09:55 UTC): android APK build **passed in 2m41s** — cache **MISS** (deps built from source, cache saved), far under the 45-minute cap.
> - **Second Option A run** ([49509730963](https://github.com/TECHNOCRAFT27/obs-studio-for-phone/actions/runs/49509730963), ~09:58 UTC): android APK build **passed in 1m43s** — cache **HIT** (deps build and save skipped), also far under 45 minutes.
> - **ELF audit (full mode): passed both times.** That means `libobs.so` was in the APK and the ELF checks passed (no absolute dev paths in `DT_NEEDED`; `libobsphone.so` needs `libobs.so`; `libobs.so` SONAME correct; 16KB `0x4000` LOAD).
> - **STATUS advisory: present, as a warning only** — “full-engine STATUS not in gradle log (AGP may discard CMake STATUS) — audit step APK assertion is the gate.” It does not fail the job; the audit step above is the real proof.
> - **Why the caveat stays:** both runs as a whole were still `in_progress` when checked (emulator preview smoke job still running), and the newest 5 runs were all `queued` (backlog). **Preview-only caveat stays until one complete CI run — every job — finishes green.**
>
> (History: before Option A, green CI meant preview-only — the Android job built only mbedTLS (§“Option B guard” audit). That old warning is superseded for the Android job by the verdict above, but not yet for a whole green run.)

**Round 4 refresh — latest runs (`gh run list -L 5`, checked 2026-12-15 ~10:05 UTC):** newest 5 all **queued** (49514719671, 49514435499, 49514085540, 49513960311, 49513854964 — see links via run IDs). The two Option A runs above are the newest with a finished android APK job: **android APK build passed (full mode) in both**; host build and toolchain wiring also passed; emulator smoke still running in both.

**Release downloads (last re-checked round 2, unchanged then):** v0.4.0 — `obs-phone-0.4.0.apk` **2 downloads**; v0.4.0-rc.2 — 1 download; v0.4.0-rc.1 — 2 downloads. Still no open issues or pull requests.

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

- **Red CI? No — but green is preview-only** (see warning at top; full engine not exercised until CI Option A lands). Latest completed run above passed all jobs; 2 newer runs were still in progress when checked.
- **Open issues/PRs waiting? No.** None open.
- **New release needed? Not urgent, but owner may want one.** `main` is ahead of v0.4.0 by today's later commits. If those changes should be installable by people, cut a new release (or a new rc) when ready. Nothing is broken, so this is a timing choice, not a fix-it-now problem.

---

## Watch list (standing — checked every round)

What I look at each round, and exactly when I raise an alert. Baseline last checked 2026-12-15: CI latest completed run passed (preview-only — see warning at top); v0.4.0 APK = 2 downloads, v0.4.0-rc.2 = 1, v0.4.0-rc.1 = 2; stars 0, forks 0; open issues 0, open PRs 0.

| Signal I monitor | How I check | Exact alert threshold → action |
|---|---|---|
| 🔴 CI red on `main` | `gh run list -L 3` + `gh run view <id>` jobs | **Any completed run on `main` with a failed job = alert Manager in the same round** (run title, failed job name, link). A run `in_progress` is not an alert; if it stays in progress >30 min, note it to Manager same round as “stuck?” |
| 🟡 CI still preview-only | `.github/workflows/ci.yml` Android job + audit step | Until Option A lands (FFmpeg/jansson deps in CI, `libobs.so` in APK): repeat the preview-only warning in every weekly summary. **If Option A lands = alert Manager same round as a milestone** (full engine now exercised) |
| ⬇️ Download count changes | `gh release list` + release assets (`download_count`) | Record counts every round. **+10 downloads in 7 days on any single asset (or +10 total) = note in weekly summary “People” bullet.** +50 in 1 day on one asset = alert Manager same round (possible spike/share event) |
| 🐛 New issues / pull requests | `gh issue list`, `gh pr list` (baseline: 0 / 0) | **Any new open issue or PR (count ≥1) = alert Manager same round** with title, author, link, and age. A PR merged/closed = note in weekly summary, no same-round alert unless Manager asked |
| 📦 Release / asset changes | `gh release list` + assets: name, size, download count | **Any of these = alert Manager same round:** new release or pre-release; tagged release changes Latest/pre-release status; asset added, removed, renamed, resized, or replaced under an existing tag. Routine download-count-only rise follows the download rule above |
| ⭐ Stars / forks (weekly only) | `gh repo view` | **+5 stars or +1 fork in 7 days = note in weekly summary “People” bullet.** Below that, just record the numbers; no alert |

Rule of thumb: red CI, new issue/PR, or a release/asset change = tell Manager **this round**. Download/star growth = save it for the **weekly summary** unless it crosses the big-spike line above.

### Weekly summary template (one page — copy, fill, keep it to 3 bullets)

```markdown
## Week of YYYY-MM-DD to YYYY-MM-DD — GitHub weekly summary
Repo: https://github.com/TECHNOCRAFT27/obs-studio-for-phone

- **Builds:** <CI on main: green/red, runs passed/failed, link to worst/latest run. Repeat preview-only warning until CI Option A lands.>
- **Releases:** <new releases this week: tag, date, link; asset name+size; downloads now vs last week (alert if +10/week).>
- **People:** <stars/forks now vs last week; new issues/PRs: title+link+status; anything needing owner action, or “none”.>
```
