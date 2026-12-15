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

## Acceptance checklist — round 2 (one row per gate)

One row per gate: ISSUES #1–#5 plus RTMPS good/bad (7 gates). Build for the owner
steps: `obs-phone-v0.4.1-test.apk` (INSTRUCTIONS one-sitting script); the two RTMPS
rows are gated — only run them when the coordinator says the RTMPS test server is
reachable. **A gate PASSes only if every item in its PASS cell is in the proof you
send** (screenshot showing it and/or the exact log/status words copied into your
“👉 Tell me:” line, word-for-word). Missing any item = not PASS yet, not a new
failure story: the clerk logs a fresh row per attempt and never edits an old one.
Hide/cover the stream key in every shot.

| ☐ Gate | Tap / do this (owner) | PASS — only if this proof arrives | Send |
|---|---|---|---|
| **#1 Permission pop-up comes back** (P0, Task 2) | Tablet **Settings → Apps → OBS Phone → Permissions**: turn Camera (and Mic) off → reopen the app → on the pop-up tap **Deny** if asked → tap the red **Allow camera & mic** button → tap **Allow** on the pop-up that returns. | Screenshot of the pop-up on first open **and** the yellow message/red **Allow camera & mic** button after Deny; pop-up returns after tapping the button; after **Allow** the preview has changed to the real camera. 👉 `Permission popup: appeared yes · after Allow: preview changed yes · after Deny+tap button again: popup returned yes · text: "…"` | Whole-screen shots at the Deny-button moment and after Allow + that 👉 line |
| **#2 Pattern first, then green chip + big size** (P0, Tasks 1+3) | Open the app, tap nothing: screenshot at ~2s and again at ~5s. Leave it running 60s and turn the tablet. Tap **Restart camera**, wait 5s. | 2s shot shows the colour-bar/test pattern (**not black**); 5s shot shows the real camera; Camera chip is **green** with the size **big in the top-left “ON PREVIEW” tag** (e.g. `1280x720`) and the tiny text under the Camera box reads `camera live 1280x720@30` (your size may differ); after 60s + turn + **Restart** the chip is still green with **no flicker/off-on** (no grey gap, no `camera failed…` words). Optional USB log proof: a logcat line containing `camera live`. | 2s pattern shot + `camera-chip-YYYYMMDD-HHMM.png` at 5s (whole screen, bottom deck in frame) + 👉 `Camera chip: green/grey + text I saw: … · size shown: yes/no (…) · after Restart camera: back yes/no · portrait+landscape both OK: yes/no` |
| **#3 Record: timer, stop, playback** (P1, Task 4) | Tap **Record** → screenshot at once → wait 10s → screenshot again → tap **Stop** → play the clip in Gallery. | Both shots show the red **REC timer counting** (10s shot visibly past 0:00); status line reads `Recording… saved to Movies/recordings` while recording and `Recording stopped — saved…` after Stop — a red `Recording failed — see status ERR line` is a FAIL; **Stop** worked; Gallery playback has **picture OK and sound OK**. | Whole-screen shots (start + 10s) + `recording-playback.mp4` of the Gallery playback + that 👉 line |
| **#4 Screen share preview follows your screen** (P1, Task 6) | Tap **Share screen** → **Start now** → wait 5s → screenshot → switch to another app ~3s → switch back → screenshot. | **Both** screenshots show your **actual screen** in the preview following what you do — not black, not only the test pattern. The tag text alone is **not** proof (known still-open: the “ON PREVIEW · SCREEN SHARE” tag can claim share while the pattern shows — ISSUES #4), so the real-screen picture itself must be in frame after 5s and after switching back; copy the tag words exactly into the 👉 line. | Whole-screen shots after 5s and after switch-back + 👉 `Screen share: preview follows my screen yes/no · tag text: … · black/test-pattern instead: yes/no · after switching apps and back: still OK yes/no` |
| **#5 Full 360° turn, preview + recording** (P1, Task 7; black/stuck becomes P0) | With preview live, turn slowly portrait → landscape → upside-down → portrait, pausing ~2s each way; screenshot anything black/stuck. Repeat the turns once while **Record**ing, stop, play the file. | Preview **alive all 4 ways** — **no black gap over ~1s** at any quarter-turn (name the exact turn in your 👉 line if one happens); picture settled **upright each way** (a brief wrong-way while turning is OK, staying wrong is not); the recorded **file plays with shape OK, not squashed/stretched**. Task-7 extras in the same 👉 line: screen-share while turning shows only a brief pattern flash then your real screen back; Home → turn → return brings the preview back **by itself, fresh-moving** (no Restart tap). | Screenshot of any black/stuck moment (say which way round) + `recording-playback.mp4` of the record-through-turns file + that 👉 line |
| **RTMPS GOOD (:1933) stays LIVE 60s** (gated, Task 9a) | Only when the coordinator says the server is reachable. URL box: type exactly `rtmps://…:1933/live` (Tester’s host + test key, key hidden) → check the label reads **🔒 RTMP server URL (secure)** → tap **Go live** → stay in the app, count 60s → tap Stop. | `good-cert-30s.png` shows the **LIVE badge + timer counting at ~30s, no lock/certificate error**; `good-cert-60s.png` shows it **still LIVE at the full 60s** with no certificate refusal, and the screen words “You are live” are visible/copied. | `good-cert-30s.png` + `good-cert-60s.png` (key hidden) + 👉 `RTMPS good (:1933): LIVE yes/no · timer reached …s · cert/lock error: none/“…” · stopped OK yes/no` |
| **RTMPS BAD (:1934) refused, never LIVE** (gated, Task 9b) | Only when the coordinator says the server is reachable. Change **only the port**: `rtmps://…:1934/live` (same host/key) → check the **🔒** label (if 🔓: stop, do not tap Go live, get the correct address) → tap **Go live once** → hands off, stay in the app 60s. | `bad-cert-5s.png` (~5s) shows a **fast refusal with clear certificate/not-trusted error words, LIVE never shown, no counting timer**; `bad-cert-60s.png` (60s, hands off) shows it **still refused** — never LIVE and **no quiet unlocked retry/stream**. (The screen can lag; the tester’s log is the decider.) | `bad-cert-5s.png` + `bad-cert-60s.png` + 👉 `RTMPS bad (:1934): refused fast yes/no (about …s) · LIVE shown yes/no · error text: …` |

Notes the clerk keeps with this checklist (from ISSUES/INSTRUCTIONS, so a gate is
not failed unfairly): #2 green means “camera session live” (`camera live` sent),
not yet “first real picture seen”, and the owner cannot force a real stall —
covering the lens still sends black frames — so the stall-restart itself is a
tester test, not an owner gate (ISSUES #2). #1’s small still-open item: under
Android “never ask again” there is no “open tablet Settings” button yet. #3’s
small still-open item: the Stop button text is still small/low in portrait.
Kill-mid-stream (Task 10) is **not** a row above: it stays gated separately,
proved by `kill-mid-stream.txt` in the mini-guide above.

## Tester intake log format

One row per tester per step per report. Append only; a retest is a new row.
This adds who reported it and the GitHub issue it became — map "filed issue"
onto that log's evidence cell when merging, never rewrite an old row.

| Tester | Build | Step | Result | Evidence file | Filed issue |
|---|---|---|---|---|---|
| [name/handle] | [e.g. v0.4.1-test, 2026-12-15] | [step name / Task N] | PASS / FAIL / BLOCKED / UNCLEAR | [exact filename sent, or "none sent yet"] | [#issue or link, or "not filed yet"] |

Rules (plain words, paste under the table):
- **Tester** = who sent it. **Build** = exact file/number they ran, never "latest".
- **Step** = one thing only ("Camera preview", not "everything worked").
- **Result**: PASS = saw it work · FAIL = saw it not work · BLOCKED = couldn't try
  (no camera/server/build) · UNCLEAR = report missing the exact words/screenshot.
- **Evidence file** = the exact filename received (e.g. `camera-chip-20261215-1430.png`).
  Never invent a name; "none sent yet" is a valid entry.
- **Filed issue** = GitHub issue number/link once filed, else "not filed yet".
- Never copy a stream key into this log — if one appears in a screenshot, ask the
  tester to resend it covered before filing/sharing the file anywhere.

### Tester reply templates

#### Template 1 — "It works, thanks!"

> Thank you — that's logged as a pass for [step] on [build] on your [device model].
> If you have a whole-screen screenshot saved, sending it (named as in the test
> steps) would be the proof we keep with the result — no rush, and please cover
> any stream key first. If anything odd happens later, just reply here with the
> exact words on screen; screenshots help most. Thanks again for testing!

#### Template 2 — camera failed, chip text received

> Thank you — I've logged [build] camera as failed and kept your exact words:
> "[paste the tiny text under the Camera box, word-for-word]". That exact text
> tells us where it stopped, so please don't retype it from memory next time —
> a whole-screen screenshot (bottom deck visible, stream key covered), named
> `camera-chip-YYYYMMDD-HHMM.png`, is the best proof.
> Next that helps, only if easy: your device model + Android version, and whether
> the on-screen size text (like `1280x720@30`) was shown. No need to redo the
> whole test — we'll tell you when a new test build is ready and only ask you to
> recheck this one step. Sorry it failed, and thank you for sending the exact words.

#### Template 3 — crash or black screen report

> Thank you for reporting this — sorry the app crashed/black-screened. I've logged
> it on [build] as failed for [step]. To pin it down, please send (only what you
> have, no need to make it happen again):
> 1. Your device model + Android version.
> 2. What you tapped last, in order, before it happened.
> 3. The exact last words on screen, word-for-word if you remember them — or a
>    whole-screen screenshot if you took one (cover any stream key first).
> 4. Only if it's easy and you have the computer/USB handy: the log file
>    (`adb logcat -d` output) — otherwise skip it, the three items above help most.
> Please don't retry streaming/recorded Go Live until we've had a look. We'll
> reply here when a new test build is ready and ask only for this one recheck —
> no promised date, but you won't have to explain it twice. Thank you!

## Owner device proof — repo.txt paste (2026-12-15 17:01 IST)

Owner tapped Test on Xiaomi 23073RPBFG (xun), Android 15, SDK 35, arm64-v8a and pasted the full block (first successful repo.txt paste).

- Permissions: camera granted ✓, microphone granted ✓ (record/screen = unknown by design v1).
- Engine: not created at tap time, last_error none — Test handler does not call ensureEngine first (UI fix queued: start engine, then collect). Re-tap after app fully opens / camera asked.
- App version fields: unknown/unknown — reflective BuildConfig fallback broken (Builder fix queued: PackageManager version).
- Heap healthy (5MB used / 256MB max).

Verdict: Test button + paste path PROVEN on real device. Gates 1-5 still need camera frames > 0 evidence via re-tap after engine start.
