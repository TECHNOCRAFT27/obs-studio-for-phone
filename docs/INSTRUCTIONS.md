# 🙋 Your instructions — what to do, what to look at, what to tell us

Keeper file for everything the owner is asked to do or asked about.
Updated: **2026-12-15** · Sources: dashboard “Your tasks”, `docs/ISSUES.md` retests, `status.json` questions.
Rule for every task below: **do it → look → copy the “👉 Tell me:” line, fill the blanks, send it back.** A whole-screen screenshot is perfect.

**Screenshot rule:** send the *whole* tablet screen (not cropped) so we can see the top line, the “ON PREVIEW …” tag, and the bottom Camera/Screen/Pattern labels. For Go-live screens, cover/hide your stream key first — never send it.

---

## 1. Current tasks (your tablet retests)

Do them in order on the newest build. Short answers are fine — use the templates exactly.

### Task 1 — Open the app: test picture first, then real camera?
**Do:** Install/open OBS Phone. Wait 5 seconds without tapping anything. Take a screenshot at ~2 seconds and again at ~5 seconds. Hold the tablet upright (portrait), then turn it sideways (landscape) and wait 3 seconds.
**Look at:** At 2s — colour-bar/test picture or black? At 5s — your real camera or still test picture/black?
👉 Tell me: `Open/pattern: test picture at 2s: yes/no · real camera at 5s: yes/no · portrait: ___ · landscape: ___ · text I saw: …`

### Task 2 — “Allow camera & mic”: does the pop-up really come back?
**Do:** (a) Open the app. If you see the yellow message / red **Allow camera & mic** button, tap it. (b) If a pop-up asks, tap **Allow**. (c) Extra check, only if you’re happy to: tablet **Settings → Apps → OBS Phone → Permissions** → turn Camera (and Mic) off → reopen the app → tap **Allow camera & mic** again.
**Look at:** Did a system pop-up appear for camera/mic? If you tapped Deny, did the red button stay so you could tap it again?
👉 Tell me: `Permission popup: appeared yes/no · after Allow: preview changed yes/no · after Deny+tap button again: popup returned yes/no · text I saw: …`

### Task 3 — Camera chip: green, and does it show the size?
**Do:** With the real camera showing, look at the bottom Camera label. Then tap **Restart camera** and wait 5 seconds.
**Look at:** Is the Camera chip/box green or grey? Does it show a size like `1280x720`? After Restart, does your real camera come back?
👉 Tell me: `Camera chip: green/grey + text I saw: … · size shown: yes/no (…) · after Restart camera: back yes/no · portrait+landscape both OK: yes/no`

### Task 4 — Record 10 seconds: timer, stop, and playback
**Do:** Tap **Record**. Screenshot at once, then again after 10 seconds. Tap **Stop**. Open Gallery and play the video.
**Look at:** Red REC timer counting up? A plain status line (“Recording… saved…” or a red failure line)? Video plays with picture **and** sound?
👉 Tell me: `Record: REC timer counting yes/no (…) · status line text: … · Stop worked yes/no · Gallery playback: picture OK yes/no, sound OK yes/no`

### Task 5 — Go live for 1 minute (private/local test only)
**Do:** Only to your own private/local test server — never a public stream, and hide the stream key in any screenshot. Tap **Go live**, wait 1 minute, tap stop.
**Look at:** Does it say you are live? Does the LIVE timer count up?
👉 Tell me: `Go live: said live yes/no + text I saw: … · LIVE timer counting yes/no (…) · stopped OK yes/no` *(no stream key in the screenshot, please)*

### Task 6 — Share screen: does the preview follow your screen?
**Do:** Tap **Share screen** → tap **Start now** on the Android pop-up → wait 5 seconds → screenshot. Then switch to another app, wait 3 seconds, switch back.
**Look at:** Does the preview show your actual screen (not black, not just test pattern)? What does the tag say (“ON PREVIEW · SCREEN SHARE”?)?
👉 Tell me: `Screen share: preview follows my screen yes/no · tag text: … · black/test-pattern instead: yes/no · after switching apps and back: still OK yes/no`

### Task 7 — Turn the tablet all the way round (preview, then while recording)
**Do:** With live preview: turn slowly portrait → landscape → upside-down → portrait. Screenshot anything black/stuck. Repeat the turns once while recording.
**Look at:** Black screen, frozen picture, or crash? At which turn did it happen?
👉 Tell me: `Rotation: broke at portrait/landscape/upside-down/none · black/frozen/crash: … · while recording: OK yes/no`

### Task 8 — Overall look: hard to read, hard to tap, any purple left?
**Do:** Just use the app normally for a minute. Screenshot the whole screen.
**Look at:** Any purple anywhere? Any button too small/hard to tap, or text hard to read?
👉 Tell me: `Look/feel: purple gone yes/no · hard-to-tap button: … · hard-to-read text: … · screenshot attached: yes`

---

## 2. Open questions for you

Answer in chat, short is fine. “Default if unanswered” = what we’ll safely assume so work isn’t blocked.

| # | Question — please answer in this shape | Why we ask | Default if unanswered |
|---|---|---|---|
| Q1 | After installing the newest build: **does the Camera chip turn green with a size like 1280x720?** → `Camera chip: green/grey + size text: …` | Green must mean *real frames are flowing*, not just “camera told to start” (ISSUES #2). | Assume **not confirmed** — Issue #2 stays “needs retest”. |
| Q2 | **Is the test pattern visible before you allow the camera?** → `Pattern before Allow: yes/no` | Proves the “pattern until first real frame, never black” fix works (ISSUES #2/#4). | Assume **not confirmed** — keep the black-preview retest open. |
| Q3 | **When recording, do you SEE the red REC timer counting on the picture?** → `REC timer: counting yes/no` | A failed record start was easy to miss before; the timer + status line are the fix (ISSUES #3). | Assume **not confirmed** — Record stays “needs retest”. |
| Q4 | **Does pressing “Allow camera & mic” show the system permission pop-up?** → `Popup: yes/no` | The original P0 was a dead-end with no re-ask (ISSUES #1). | Assume **not confirmed** — permission fix stays “needs retest”. |
| Q5 | **Is the purple gone everywhere? Any button hard to tap?** → `Purple: gone/still there · hard buttons: …` | You already rejected purple (see log); this checks the new build really removed it and buttons are tappable. | Assume **purple stays banned**; no purple reintroduced. |
| Q6 | **Release signing decision:** OK to prepare your own private signing key (a file only you keep) for real releases? → `Signing: OK to prepare / not yet` | Current test builds use a public debug seal — anyone could fake an update that inherits camera/mic permission. Guide: `docs/SIGNING.md`. | Assume **prepare instructions only — create no key, share nothing**. Tablet testing continues as-is. |
| Q7 *(new)* | **OK for the coordinator to add key files (`*.jks`, `keystore.properties`) to `.gitignore` before any key is made?** → `Gitignore fix: OK / wait` | Security flagged these are *not* ignored yet — a private key could be uploaded by accident. | Assume **yes, and make no key until it’s fixed**. |
| Q8 *(new)* | **OK to record a 30-second demo on your tablet (green Camera chip + counting REC timer) and send the file to the coordinator?** (not posted publicly without your OK) → `Demo recording: OK / skip` | Marketing needs one short clip showing the green chip + timer working. | Assume **skip it** — nothing recorded, nothing posted. |
| Q9 *(new)* | **Go-live tests: private/local server only, and never send your stream key in chat/screenshots?** → `Live tests: private only OK / other` | A stream key is like a password; public/unencrypted streaming also exposes picture + key. | Assume **private/local only, key always hidden** (see Task 5). |

---

## 3. Answered log (already decided — no need to re-answer)

- **2026-12-15 — v0.4.0 works on your tablet** (Redmi Pad SE): the app installs and launches. *Note:* launching OK ≠ all retests passed — Tasks 1–8 above are still the checks.
- **2026-12-15 — iPhone version (Phase 3) paused:** no Mac available. Code is saved for later; nothing needed from you until a Mac exists.
- **2026-12-15 — Purple rejected:** do not use purple anywhere. If you spot any in the new build, tell us via Task 8 / Q5.

---
*Keeper: Instructions agent ✍️ — this file is the single list of owner tasks + questions. When the coordinator changes a task or question, update it here first, in simple words, with a “👉 Tell me:” template.*
