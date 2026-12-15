# Retest log — filed evidence, in order

> Keeper: Device QA Engineer (test-evidence clerk). One row per step/result.
> **Append-only:** never edit an old PASS/FAIL — a retest is a new row (new date/build).
> PASS means *only that step, on that build, on that machine* — not the whole app.
> Source script for every owner step: `docs/INSTRUCTIONS.md` (Tasks 1–10, “👉 Tell me:” lines).

## Log

| Date | Build | Step/Task | Result | Evidence file | Filed order |
|---|---|---|---|---|---|
| 2026-12-15 | v0.4.0 (`obs-phone-0.4.0.apk`, owner tablet) | Screen share — Task 6 / Gate 4: preview follows the screen | PASS | Owner report filed in `docs/INSTRUCTIONS.md` § Evidence received log (2026-12-15); no evidence filename was recorded for this row | 1 |
| 2026-12-15 | v0.4.0 (`obs-phone-0.4.0.apk`, owner tablet) | Camera preview/chip — Task 3 / Gate 2: green chip + picture | FAIL | Owner report filed in `docs/INSTRUCTIONS.md` § Evidence received log (2026-12-15) + § 📷 Camera failed (no green, no picture); no evidence filename was recorded for this row | 2 |
| 2026-12-15 | v0.4.0 (`obs-phone-0.4.0.apk`, owner tablet) | Record — Task 4 / Gate 3: REC timer seen, file saved/plays | FAIL | Owner report filed in `docs/INSTRUCTIONS.md` § Evidence received log (2026-12-15) (no REC timer seen); no evidence filename was recorded for this row | 3 |
| 2026-12-15 | Local emulator (x86_64, preview slice) | Emulator preview — install + launch + test pattern + screencap, no crash (local run of the CI emulator sequence) | PASS | Local proof reported by QA Automation (screencap 130352B, no crash); job definition “emulator preview smoke (x86_64)” in `.github/workflows/ci.yml` — **local pass only**: the GitHub CI emulator job itself had 0 green boots at seeding, so this is not a CI-green or real-device claim | 4 |
| 2026-12-15 | RTMPS host half (Tester’s lab, not the tablet) | RTMPS host half — Gates 6–7, computer side only: good server TLS handshake OK, bad-hostname cert refused on host | PASS | Gate-evidence log in `docs/ROADMAP.md` (“Gates 6–7 host half — RTMPS TLS good/bad”, 2026-12-15, Tester); device half still OPEN — this row does **not** prove the tablet | 5 |

**Filed order** = the sequence rows were entered in this log. **Evidence file** names the
file/log that carries the proof; where the seeded report recorded no filename, the row says
so instead of inventing one — the next retest’s filename goes here when it arrives.

## How to send evidence (mini-guide)

Naming convention is from `docs/INSTRUCTIONS.md` § 📷 Camera failed / RTMPS proof files.
Send the **whole tablet screen** (do not crop the bottom deck off), copy your step’s
“👉 Tell me:” line **word-for-word**, and **never send a stream key** (hide/cover it in any
Go-live screenshot). Send each step as you finish it, so a later step can’t overwrite it.

| File to send | What it proves |
|---|---|
| `camera-chip-YYYYMMDD-HHMM.png` | Whole-screen shot at ~5s: Camera chip/dot green or grey, size shown (e.g. `1280x720@30`), the tiny text **directly under the Camera box**, the top status-bar line, and the “ON PREVIEW …” tag — the key camera diagnosis. The date+time in the name stops rounds overwriting each other. |
| `logcat-camera.txt` | Optional, computer + USB only (`adb logcat -d > camera-failed-logcat.txt`, then send it under this name): lines containing `fallback usage` (backup camera way worked), `no image after` (session started, no frames arrived), or `camera live` (camera really started). Only needed if the camera still fails and USB/adb is handy. |
| `recording-playback.mp4` | Screen recording of playing the saved clip in Gallery: proves the **file** (not just the preview) has picture + sound, and the right shape after recording/turning — preview can look fine while the file is squashed. |
| `bad-cert-5s.png` | ~5 seconds after tapping **Go live** to the bad-certificate server (`:1934`): refused fast / error words visible, never LIVE. (The screen can lag — Tester’s log is the decider.) |
| `bad-cert-60s.png` | At 60 seconds on that same bad-certificate attempt, hands off: still refused, never LIVE, no quiet unlocked retry. |
| `good-cert-30s.png` | ~30 seconds into the good-certificate stream (`:1933`): LIVE badge + timer counting mid-stream, no padlock error. |
| `good-cert-60s.png` | At 60 seconds of the good-certificate stream: full minute LIVE with no certificate refusal — the sustained locked-stream proof. |
| `kill-mid-stream.txt` | Tester-captured logcat/server excerpt when the good server is killed mid-stream: proves LIVE dropped (aim ≤~1s) with an ERR/status line, never stuck LIVE. (Tester sends this; the owner screenshots the instant the badge drops.) |

### When you send a batch

1. Use the exact filenames above (camera shot carries the date+time).
2. Include the filled “👉 Tell me:” line for that step — exact on-screen words, not a rewording.
3. Keep the stream key out of every screenshot and message.

The clerk then appends one row per step above: date, build, step, PASS/FAIL, the filename
you sent, and the next filed-order number. Old rows are never rewritten.
