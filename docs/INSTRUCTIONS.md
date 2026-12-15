# 🙋 Your instructions — what to do, what to look at, what to tell us

> 🆘 **Camera preview failed? Send me the tiny text under the Camera box (screenshot ok) — that one line is the key diagnostic.** 👉 [Send the 30-second evidence](#camera-failed-send-me-this-evidence-30-seconds)

Keeper file for everything the owner is asked to do or asked about.
Updated: **2026-12-15** · Sources: dashboard “Your tasks”, `docs/ISSUES.md` retests, `status.json` questions, `docs/ROADMAP.md` RTMPS steps 4–5 + `q-trust`.
Rule for every task below: **do it → look → copy the “👉 Tell me:” line, fill the blanks, send it back.** A whole-screen screenshot is perfect.

**Screenshot rule:** send the *whole* tablet screen (not cropped) so we can see the top line, the “ON PREVIEW …” tag, and the bottom Camera/Screen/Pattern labels. For Go-live screens, cover/hide your stream key first — never send it.

## 📥 Which APK do I install?

On the GitHub **v0.4.0** release page you will see two files — pick like this:

| File | What it contains | When to use it |
|---|---|---|
| `obs-phone-0.4.0.apk` | The stable v0.4.0 release — the version confirmed working on your tablet. | Use this for normal use, or to go back to the stable version. |
| `obs-phone-v0.4.1-test.apk` | **Refreshed 2026-12-15** — newer fixes in a test build (camera watchdog/retry fixes, rotation fix, Gallery recordings). It will be replaced by newer test builds as more fixes land. Same app signature, so it installs over the top (updates in place — no need to uninstall first). Stable `obs-phone-0.4.0.apk` above is unchanged. | Install this when the coordinator asks you to retest fixes (e.g. the ⭐ card below). |

## 💬 How to message an agent (DM)

1. Open the **dashboard** page in your browser.
2. Find the **💬 DM card** and tap an **agent’s name** — that agent’s conversation thread opens.
3. Type your message in the box and tap **Send**.
4. Replies from that agent appear in the same thread, right below your message.
5. If the server is offline it will say so, and it keeps your typed text so you don’t lose it. If you ask the coordinator something in the main chat instead, the coordinator relays the answers into the agents’ threads for you.

## 🔁 After you reply, what happens next

1. **You reply** — on the dashboard (DM / your-tasks / questions), in the forum, or in chat. Short “👉 Tell me:” lines + a screenshot are enough.
2. **The coordinator files it** — your result goes onto the order board, and any problem is written into `docs/ISSUES.md`, so nothing gets lost.
3. **Fixes land in the next test build** — the newer `obs-phone-v0.4.1-test.apk` on the GitHub release page (it replaces the previous test file; same signature, installs over the top).
4. **You retest** — install the new test build and repeat only the step(s) that changed, then send the same “👉 Tell me:” line again.
5. **Honest timings:** simple fixes are often turned around the same day; camera work (preview/session problems) can take days, because it may need diagnosis, a fix, a new build, and sometimes one more evidence screenshot from you. If it will take longer, the order board will say so rather than leaving you guessing.

## 🧭 One sitting retest script (~15 min, in order)

1. **Install + open:** install `obs-phone-v0.4.1-test.apk` over the top, open the app, wait 5s (pattern first, then real camera). 👉 Tell me: `Open: pattern@2s y/n · camera@5s y/n · text: …`
2. **Allow:** tap **Allow camera & mic** if shown → **Allow** on the pop-up. 👉 Tell me: `Popup: y/n · preview changed y/n · text: …`
3. **Camera chip/picture:** Camera box green + size? Tap **Restart camera**, wait 5s, turn portrait↔landscape. 👉 Tell me: `Camera chip: green/grey "…" · back after Restart y/n`
4. **Record + playback:** **Record** 10s (REC timer + status line?), **Stop**, play in Gallery (picture + sound?). 👉 Tell me: `Record: timer y/n · status: "…" · Gallery pic/sound y/n`
5. **Go live:** private/local server only (key hidden), 1 minute, LIVE timer counting? 👉 Tell me: `Go live: LIVE y/n · timer y/n · stopped OK y/n`
6. **Screen share:** **Share screen → Start now**, wait 5s, switch apps and back — preview still follows your screen? 👉 Tell me: `Screen share: follows y/n · stays pattern/black y/n`
7. **Rotation while recording:** record while turning through all 4 ways, stop, play the file (shape OK?). 👉 Tell me: `Rotation: alive all 4 y/n · file shape OK/squashed · broke at: …`
8. **Quick look:** whole-screen screenshot — purple gone? anything hard to tap/read? 👉 Tell me: `Look: purple gone y/n · hard to tap/read: …`
9. **RTMPS — gated (Task 9, only when coordinator says server ready):** GOOD `rtmps://…:1933/live` LIVE 60s, then BAD `rtmps://…:1934/live` refused fast, never LIVE. 👉 Tell me: `RTMPS good: LIVE 60s y/n · RTMPS bad: refused fast y/n "…"`
10. **Kill-stream — gated (Task 10, only when coordinator says server ready):** server killed mid-stream → LIVE drops ≤~1s + ERR line; then background+turn while recording → fresh preview. 👉 Tell me: `Kill: dropped in …s "…" · bg+turn: fresh/black/frozen`

---

## ⭐ v0.4.1 retest — one sitting (15 min)

> 🗺️ **Numbering map:** Dashboard “Your tasks” steps **1–4 = Tasks 1–4 here**; dashboard **step 5** (REC timer while recording) is part of **Task 4 here**; dashboard **steps 6–9 = Tasks 5–8 here**; dashboard gated step **9b** (whole RTMPS good+bad in one entry) = **Task 9 here** (below it splits into 9a GOOD / 9b BAD-only). Task 10 (kill-mid-stream) has no dashboard step yet — it is being added there, and is here-only for now (step 10 below).

Do these in order in one sitting (~15 minutes). Send each “👉 Tell me:” line as you finish that step, with a screenshot if you can. Install `obs-phone-v0.4.1-test.apk` first (see 📥 above; it updates in place). Steps 1–8 are the v0.4.1-test retest; **skip 9a–9b and step 10 until the coordinator says the RTMPS test server is reachable.**

1. **Open the app (Task 1):** open OBS Phone, wait 5 seconds (screenshot at ~2s and ~5s), then turn the tablet sideways and back.
   👉 Tell me: `Open/pattern: test picture at 2s: yes/no · real camera at 5s: yes/no · portrait: ___ · landscape: ___ · text I saw: …`
2. **Allow camera & mic (Task 2):** tap **Allow camera & mic** if shown, then tap **Allow** on the pop-up.
   👉 Tell me: `Permission popup: appeared yes/no · after Allow: preview changed yes/no · after Deny+tap button again: popup returned yes/no · text I saw: …`
3. **Camera chip (Task 3):** look at the bottom Camera label, then tap **Restart camera** and wait 5 seconds.
   👉 Tell me: `Camera chip: green/grey + text I saw: … · size shown: yes/no (…) · after Restart camera: back yes/no · portrait+landscape both OK: yes/no`
4. **Record 10 seconds (Task 4):** tap **Record**, wait 10 seconds, tap **Stop**, then play it in Gallery.
   👉 Tell me: `Record: REC timer counting yes/no (…) · status line text: … · Stop worked yes/no · Gallery playback: picture OK yes/no, sound OK yes/no`
5. **Go live 1 minute (Task 5):** private/local test server only (hide the key) — tap **Go live**, wait 1 minute, stop.
   👉 Tell me: `Go live: said live yes/no + text I saw: … · LIVE timer counting yes/no (…) · stopped OK yes/no`
6. **Share screen (Task 6):** tap **Share screen** → **Start now** → wait 5 seconds → switch to another app → switch back.
   👉 Tell me: `Screen share: preview follows my screen yes/no · tag text: … · black/test-pattern instead: yes/no · after switching apps and back: still OK yes/no`
7. **Turn the tablet round (Task 7):** slowly through all 4 ways, then tick these 5 checks:
   - [ ] Preview alive in all 4 ways (no black gap >~1 second).
   - [ ] Picture upright in each way (brief wrong-way while turning is OK; staying wrong is not).
   - [ ] Record while turning, stop, play the file — shape not squashed/stretched.
   - [ ] Screen-share while turning — brief test-pattern flash only, real screen comes back.
   - [ ] Home → turn tablet → return to app — preview back by itself, no Restart tap.
   👉 Tell me: `Rotation 360: preview alive all 4 ways ✅/❌ · black gap >1s at: …/none · upright each way ✅/❌ (wrong at: …) · record-through-turns file: plays yes/no + shape OK/squashed · screen-share while turning: brief pattern flash only ✅/❌ · background→turn→return: back by itself ✅/❌ (Camera small text then: "…")`
8. **Overall look (Task 8):** use the app normally for a minute; screenshot the whole screen.
   👉 Tell me: `Look/feel: purple gone yes/no · hard-to-tap button: … · hard-to-read text: … · screenshot attached: yes`
9. **Secure streaming — only when the coordinator says the RTMPS test server is reachable (Task 9, on `obs-phone-v0.4.1-test.apk`):**
   - **9a GOOD:** URL exactly `rtmps://…:1933/live` (Tester’s host/key, key hidden) → **Go live** → must stay LIVE, timer to 60s, no lock error.
     👉 Tell me: `RTMPS good (:1933): LIVE yes/no · timer reached …s · cert/lock error: none/“…” · stopped OK yes/no`
   - **9b BAD:** URL exactly `rtmps://…:1934/live` (change only the port) → **Go live** → must fail fast with a clear certificate error, **never** LIVE.
     👉 Tell me: `RTMPS bad (:1934): refused fast yes/no (about …s) · LIVE shown yes/no · error text: …`
10. **Kill the stream mid-way — gated (Task 10, only when the coordinator says the RTMPS test server is reachable):**
    - **Server killed mid-stream:** go live (Task 9a address), wait ~10s, then the server is stopped (by coordinator/tester, or you via your own server / Airplane mode). LIVE badge must drop ≤~1s with an ERR/status line — never stuck LIVE.
      👉 Tell me: `Kill-mid-stream: LIVE dropped in about …s · killed by: coordinator/me/airplane-mode · ERR/status line text: "…" · timer stuck yes/no · LIVE again after server restart: yes/no`
    - **Background + turn while recording:** press Home ~5s, turn 90°, return — preview fresh within ~1s, not stale black/frozen.
      👉 Tell me: `Background+turn while recording: preview after return: fresh-moving/black/frozen · REC/LIVE button+timer then: … · status line text: "…" · recording file plays: yes/no/not made`

---

## 📷 Camera failed? Send me this evidence (30 seconds)

Your v0.4.0 result: Allow button ✓ · camera preview FAILED (no green, no picture) · screen share works ✓ · record timer/file not seen. To find why the camera alone fails, do this once (30 seconds) and copy the words **exactly** — do not reword them:

**Where is the Camera line? (spot it first try)**
- At the **bottom of the screen** in the “Sources” deck (the row of boxes above the buttons): the **first box on the left, labelled “Camera”** (the Screen and Pattern boxes sit next to it). A small dot sits to the left of the word “Camera” — green = live, grey = not live.
- The line we need is the **tiny text directly underneath the word “Camera”** in that first box. In your screenshot, keep the bottom deck in frame (don’t crop the bottom off).
- **Healthy looks like:** green dot/box + `camera live 1280x720@30`.
- **Failure looks like:** grey dot/box + words such as `camera failed: stalled (no frames)`, `camera permission denied`, `camera session failed`, or `camera surface unavailable` — copy whichever exact wording yours shows.

1. Open the app, tap **Allow camera & mic** if shown, wait 5 seconds. Screenshot the whole tablet screen.
2. **Small text under the Camera box:** at the bottom of the screen, find the **Camera** box (next to Screen/Pattern). Copy the tiny line of text directly underneath the word “Camera” word-for-word (it usually starts with “camera …”). If there is no tiny line, write `blank`.
3. **Top status-bar text:** at the very top, under the words “OBS Phone …”, copy that small line of text word-for-word too.
4. **Optional, only if a computer + USB cable are handy:** plug the tablet into the computer, open the app and tap **Restart camera**, wait 5 seconds, then on the computer run `adb logcat -d > camera-failed-logcat.txt` and send that file. Skip this if USB/adb is not available — the two lines above + screenshot are enough.

👉 Tell me: `Camera failed evidence: under-Camera-box text: "…" · top status-bar text: "…" · screenshot attached: yes · portrait/landscape: … · logcat file: sent/not available`

**Name your evidence files like this:** `camera-chip-YYYYMMDD-HHMM.png` (screenshot) · `logcat-camera.txt` (log) · `recording-playback.mp4` (screen recording of the playback) — so evidence from different rounds doesn’t overwrite or get mixed up in chat.
RTMPS proof files (Security session):
- `bad-cert-5s.png` — ~5 seconds after tapping **Go live** to the bad-certificate server.
- `bad-cert-60s.png` — at 60 seconds on that same bad-certificate attempt (still in the app, hands off).
- `good-cert-30s.png` — ~30 seconds into the good-certificate live stream.
- `good-cert-60s.png` — at 60 seconds of the good-certificate stream.
- `kill-mid-stream.txt` — logcat excerpt the tester captures when the good server is killed mid-stream (the disconnect/drop proof).

### 🔍 If camera still fails — logcat lines to send (computer + USB only)

Only if the camera still fails on the test build **and** a computer + USB cable are handy (the screenshot/text above always comes first). Plug the tablet in, open the app, tap **Restart camera**, wait 5–10 seconds, then on the computer run:

```
adb logcat -d | grep android_camera
adb logcat -d | grep -E "fallback usage|no image after|camera live"
```

Send us every line those commands print (or the file from `adb logcat -d > camera-failed-logcat.txt`). The 3 phrases that matter most:

- **`fallback usage`** — the first way of opening the camera reader failed, the backup way worked.
- **`no image after`** — the camera session started, but no picture frames arrived (the camera hardware sent nothing usable).
- **`camera live`** — the camera session really started (usually with a size like `1280x720@30`); if it later stalls, the Camera box will say “camera failed: stalled”.

👉 Tell me: `Logcat: lines with "fallback usage": … · "no image after": … · "camera live": … · full log file sent: yes/no`

---

## 1. Current tasks (your tablet retests)

Do them in order on the coordinator-requested retest build (`obs-phone-v0.4.1-test.apk` unless told otherwise; `obs-phone-0.4.0.apk` is the stable one). Short answers are fine — use the templates exactly.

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
**Watch-list — tick each one ✅/❌ in your reply:**
- [ ] **Preview alive in all 4 ways round:** upright → sideways → upside-down → sideways the other way → upright again, pausing 2 seconds each way. No black gap longer than ~1 second.
- [ ] **Picture upright each way:** after it settles, the picture is the right way up in every position. A brief wrong-way moment while turning is OK; staying wrong/sideways is not — note which way round.
- [ ] **Record through the turns, then play the file:** start **Record**, turn 90° and again 90°, stop, then play the video in Gallery. The *file* picture must not look squashed or stretched (preview can look fine while the file shape is wrong).
- [ ] **Screen-share while turning:** tap **Share screen** → **Start now**, then turn slowly. A very brief test-pattern flash is OK, but your real screen must come back quickly — not stay on pattern/black.
- [ ] **Leave → turn → come back:** press Home, turn the tablet, then return to the app. The preview should come back by itself, without tapping **Restart camera**.
👉 Tell me: `Rotation 360: preview alive all 4 ways ✅/❌ · black gap >1s at: …/none · upright each way ✅/❌ (wrong at: …) · record-through-turns file: plays yes/no + shape OK/squashed · screen-share while turning: brief pattern flash only ✅/❌ · background→turn→return: back by itself ✅/❌ (Camera small text then: "…")`

### Task 8 — Overall look: hard to read, hard to tap, any purple left?
**Do:** Just use the app normally for a minute. Screenshot the whole screen.
**Look at:** Any purple anywhere? Any button too small/hard to tap, or text hard to read?
👉 Tell me: `Look/feel: purple gone yes/no · hard-to-tap button: … · hard-to-read text: … · screenshot attached: yes`

### Task 9 — Secure streaming (RTMPS) good-server vs bad-server test *(only when the coordinator says the RTMPS test server is reachable)*
**Do — GOOD server first:** Install `obs-phone-v0.4.1-test.apk`, then wait until the coordinator says the RTMPS test server is reachable (use that test build, not an old one). In the server-address/URL box, delete the old address and type exactly: `rtmps://…:1933/live` — replace `…` with the host/IP Tester gave you. Type the test stream key Tester gave you in the key box (never screenshot it). Tap **Go live** and count 60 seconds.
**Look at (GOOD — MUST happen):** It says LIVE (locked/secure), the LIVE timer counts all the way to 60 seconds, and there is **no** certificate/lock error. Tap stop.
👉 Tell me: `RTMPS good (:1933): LIVE yes/no · timer reached …s · cert/lock error: none/“…” · stopped OK yes/no`

**Do — BAD server second:** Change **only** the port — type exactly: `rtmps://…:1934/live` (same host and key as above). Tap **Go live**.
**Look at (BAD — MUST happen):** It **fails fast** (within a few seconds — you do not wait 60), shows a clear certificate / not-trusted error, and **never** shows LIVE or a counting timer. It must not quietly stream unlocked instead. Screenshot the error words.
👉 Tell me: `RTMPS bad (:1934): refused fast yes/no (about …s) · LIVE shown yes/no · error text: …`

**🔐 Security device script — exact tap order for Tasks 9b+10 (condensed; only when the coordinator/tester runs the servers):** Use only the fresh default build the coordinator/tester hands you for this session (Security-verified APK, sha256 `aae58818…b3d`) — if they gave you a different file name, use that file, not an older test file. You only tap on the tablet; the tester runs the servers and logs. Use the test canary key only, never a real key. Tap in this order, one line per pass/fail:
1. **🔒 label check:** clear the server box, type the BAD (bad-certificate) address exactly as given → ✅ PASS = label reads “🔒 RTMP server URL (secure)” · ❌ FAIL = 🔓 → stop, do **not** tap Go live, get the correct address.
2. **Canary key:** tap Stream key, type `CANARYKEY-R4-DO-NOT-USE` (this field clears after every Go live — retype it at step 4) → ✅ PASS = tester’s log contains that key **0 times** · ❌ FAIL = key appears in any log → stop and report to the coordinator at once.
3. **Bad-cert 60s must refuse:** tap **Go live once**, then hands off and stay in the app for 60 seconds (screenshot at ~5s and ~60s, note the exact screen words — the screen can lag, the tester’s logs/server decide) → ✅ PASS = refused, never really live, no unlocked retry · ❌ FAIL = it goes/stays live or streams unlocked.
4. **Stop → retype → good address:** tap **■ Stop**, wait 3s until the button is **Go live** again, clear/type the GOOD (system-trusted) address (🔒 check again), retype the canary key → ✅ PASS = all three done · ❌ FAIL = 🔓 label, or canary not retyped → restart this step.
5. **Good-cert 60s stream:** tap **Go live once**, stay in the app 60 seconds (screenshot at ~30s and ~60s) → ✅ PASS = “You are live”, red LIVE badge counting, full 60s without a certificate refusal · ❌ FAIL = refused or no media reaching the server within 60s.
6. **Kill-mid-stream drop ≤1s:** while still live, the tester kills the GOOD server — watch the screen, screenshot the instant the badge drops, tap nothing → ✅ PASS = LIVE badge gone + ERR/status line within ~1 second · ❌ FAIL = LIVE badge still there after 2 seconds, or no drop within 5 seconds (later reconnect retries alone don’t fail this step). Finish by tapping **■ Stop** if it still shows Stop.

👉 Tell me: `Security script: 🔒 label seen y/n · canary retyped y/n · BAD 60s screen @5s: "…" @60s: "…" · GOOD 60s LIVE y/n · kill drop: …s, ERR text: "…" · screenshots sent: bad 5s/60s, good 30s/60s, kill` *(tester separately sends the log/server evidence + canary-count-0 check)*

### Task 10 — Kill the stream mid-way: does LIVE drop fast? *(gated test build + reachable server)*
**Only do this when the coordinator says both are ready:** (1) you have `obs-phone-v0.4.1-test.apk` with the false-LIVE fix already landed (not an old build), and (2) a local test server you can reach is running. If either is missing, skip this task.

**A. Kill-mid-stream:**
1. Go live to the local test server — same address/key as Task 9a (`rtmps://…:1933/live`, Tester’s host/key, key hidden in screenshots). Wait ~10 seconds: LIVE badge showing, timer counting up.
2. Kill the server mid-stream: either the coordinator/tester stops it and tells you “stopped now”, **or** — if the server is your own — you stop it yourself / turn **Airplane mode ON** for a few seconds to cut the connection. Start counting seconds from that moment.
3. **Look at (MUST happen ≤~1 second, aim ≤1–2s):** LIVE badge drops, timer stops and the button goes back to “Go live” (no stuck timer), the red frame clears, and the status/ERR line shows it stopped/errored. Screenshot it. *(Fail signs: LIVE/timer keeps running more than ~5 seconds, or the app hangs/crashes.)*
4. If the server is restarted, tap **Go live** again — LIVE should return cleanly, without restarting the app.
👉 Tell me: `Kill-mid-stream: LIVE dropped in about …s · killed by: coordinator/me/airplane-mode · ERR/status line text: "…" · timer stuck yes/no · LIVE again after server restart: yes/no`

**B. Background + turn while recording (stale-picture check):**
1. Start **Record** (or be in a live session) and let it run ~10 seconds.
2. Press **Home** (leave the app) for ~5 seconds, turn the tablet 90°, then come back into the app.
3. **Look at (MUST happen):** recording/stream stopped cleanly when backgrounded (no phantom REC/LIVE timer still counting), and the preview is **fresh** within ~1 second — moving test pattern or camera, the right way up — **not** a stale black/frozen picture. The “ON PREVIEW” tag must match what you actually see. Screenshot it, and play the recording file if one was made.
👉 Tell me: `Background+turn while recording: preview after return: fresh-moving/black/frozen · REC/LIVE button+timer then: … · status line text: "…" · recording file plays: yes/no/not made`

---

## 2. Open questions for you

Answer in chat, short is fine. “Default if unanswered” = what we’ll safely assume so work isn’t blocked.

| # | Question — please answer in this shape | Why we ask | Default if unanswered |
|---|---|---|---|
| Q1 | After installing `obs-phone-v0.4.1-test.apk`: **does the Camera chip turn green with a size like 1280x720?** → `Camera chip: green/grey + size text: …` | Green must mean *real frames are flowing*, not just “camera told to start” (ISSUES #2). | Assume **not confirmed** — Issue #2 stays “needs retest”. |
| Q2 | **Is the test pattern visible before you allow the camera?** → `Pattern before Allow: yes/no` | Proves the “pattern until first real frame, never black” fix works (ISSUES #2/#4). | Assume **not confirmed** — keep the black-preview retest open. |
| Q3 | **When recording, do you SEE the red REC timer counting on the picture?** → `REC timer: counting yes/no` | A failed record start was easy to miss before; the timer + status line are the fix (ISSUES #3). | Assume **not confirmed** — Record stays “needs retest”. |
| Q4 | **Does pressing “Allow camera & mic” show the system permission pop-up?** → `Popup: yes/no` | The original P0 was a dead-end with no re-ask (ISSUES #1). | Assume **not confirmed** — permission fix stays “needs retest”. |
| Q5 | **Is the purple gone everywhere? Any button hard to tap?** → `Purple: gone/still there · hard buttons: …` | You already rejected purple (see log); this checks the new build really removed it and buttons are tappable. | Assume **purple stays banned**; no purple reintroduced. |
| Q6 | **Release signing decision:** OK to prepare your own private signing key (a file only you keep) for real releases? → `Signing: OK to prepare / not yet` | Current test builds use a public debug seal — anyone could fake an update that inherits camera/mic permission. Guide: `docs/SIGNING.md`. | Assume **prepare instructions only — create no key, share nothing**. Tablet testing continues as-is. |
| Q7 *(new)* | **OK for the coordinator to add key files (`*.jks`, `keystore.properties`) to `.gitignore` before any key is made?** → `Gitignore fix: OK / wait` | Security flagged these are *not* ignored yet — a private key could be uploaded by accident. | Assume **yes, and make no key until it’s fixed**. |
| Q8 *(new)* | **OK to record a 30-second demo on your tablet (green Camera chip + counting REC timer) and send the file to the coordinator?** (not posted publicly without your OK) → `Demo recording: OK / skip` | Marketing needs one short clip showing the green chip + timer working. | Assume **skip it** — nothing recorded, nothing posted. |
| Q9 *(new)* | **Go-live tests: private/local server only, and never send your stream key in chat/screenshots?** → `Live tests: private only OK / other` | A stream key is like a password; public/unencrypted streaming also exposes picture + key. | Assume **private/local only, key always hidden** (see Tasks 5, 9 + 10). |
| Q10 `q-trust` *(new)* | **How should the test build learn to trust our home test server’s padlock?** → `q-trust: test-only switch / emulator-only / pin-in-app` — **(a) Test-only switch (recommended):** only the test build also trusts Tester’s test padlock file, so you can test on your real tablet, while the released app stays strict and trusts only real padlocks. **(b) Emulator-only:** only the fake phone trusts the test server, so you could not test secure streaming on your real tablet at all. **(c) Pin in the app:** the app trusts only that one test server forever until removed, which is dangerous if a test build is ever released by mistake. | A locked stream only works if the app trusts the server’s padlock certificate, and our home test server uses a self-made one that is on no trusted list yet — this choice also decides what the GOOD test in Task 9 needs (the BAD server at `:1934` must still be refused under every choice). | Assume **(a) test-only switch for test builds, release stays strict** (Planner’s recommendation): test builds accept the test padlock file, released builds trust only the system trusted list, and Security checks the test switch is off before release. |

---

## 3. Answered log (already decided — no need to re-answer)

- **2026-12-15 — v0.4.0 works on your tablet** (Redmi Pad SE): the app installs and launches. *Note:* launching OK ≠ all retests passed — Tasks 1–8 above are still the checks on the v0.4.1-test build, plus gated Tasks 9–10 once the coordinator says the RTMPS test server is reachable.
- **2026-12-15 — iPhone version (Phase 3) paused:** no Mac available. Code is saved for later; nothing needed from you until a Mac exists.
- **2026-12-15 — Purple rejected:** do not use purple anywhere. If you spot any in the new build, tell us via Task 8 / Q5.

## 📥 Evidence received log

One row per batch of evidence the owner sends. The coordinator appends new rows here (dated, newest last) and never edits old rows.

| Date | From | What was sent | Filed to |
|---|---|---|---|
| 2026-12-15 | Owner (tablet retest, v0.4.0) | Screen share works ✓ · camera preview failed (no green, no picture) · no REC timer seen | `docs/ISSUES.md` (camera + record issues) + “📷 Camera failed?” section above |

## 📩 DM reply templates (for Coordinator to paste)

_Dated 2026-12-15. When the owner DMs one of these, the coordinator pastes the matching reply into that message’s `status.json` `inbox[].reply` field._

| When the owner says… | Paste this reply |
|---|---|
| Camera failed / no picture / no green | Sorry the camera picture didn’t come. Please send the small text under the Camera box and the top status line word-for-word, plus a whole-screen screenshot (see “📷 Camera failed?” above) — that exact wording tells us where it failed. |
| Recording works, thanks | Great — thanks for checking! Please keep that test build for now, and if recording stays good after an update just reply “Record: still OK”. |
| Timer question (no REC/LIVE timer seen, or “where is the timer?”) | The REC/LIVE timer only counts (top of the preview) while recording/streaming is really running. If you don’t see it counting, send a whole-screen screenshot and copy the status-line words underneath word-for-word. |
| Screen-share question | After you tap “Start now”, your own screen should appear in the preview within a few seconds. If it stays on the test pattern or black, send a whole-screen screenshot and tell us the “ON PREVIEW” tag text word-for-word. |
| General thanks | You’re welcome — thanks for testing! Just reply here with any “👉 Tell me:” line from your next check whenever you’re ready. |

## 📩 Retest starter DM (Coordinator: paste when the test build is ready)

_Copy-paste as-is once the refreshed test build is on the GitHub release page:_

```
Hi! The new test build is ready — please install obs-phone-v0.4.1-test.apk over the top (no need to uninstall first).
When you have ~15 minutes, please follow the 🧭 One sitting retest script at the top of INSTRUCTIONS.md, in order, and send each 👉 Tell me: line as you go.
If the camera picture still fails, use the 📷 spotter guide in the camera-evidence section: screenshot the first box at the bottom-left labelled “Camera” and copy its tiny line word-for-word.
Please name evidence files like camera-chip-20261215-1430.png, logcat-camera.txt, and recording-playback.mp4, so different rounds don’t overwrite or mix up in chat.
Thank you! Reply here (or DM any agent) — whole-screen screenshots are very welcome.
```

---
*Keeper: Instructions agent ✍️ — this file is the single list of owner tasks + questions. When the coordinator changes a task or question, update it here first, in simple words, with a “👉 Tell me:” template.*

---

## 🧪 Test button — send me the app's health note

The **Test** button makes a small health note about the app (saved as `repo.txt` in the app) and copies it for you — you don’t have to type anything.

**Do this:**
1. Install the refreshed test APK (`obs-phone-v0.4.1-test.apk` — it installs over the top, no need to uninstall first).
2. Open the app.
3. Tap **Test**.
4. The text copies itself — you should see a message saying the test results were copied.
5. Come here to this chat and **paste** it: tap-and-hold the message box → **Paste** → **Send**.

👉 Tell me: `Test button: tapped yes/no · copied message seen yes/no · pasted here yes/no`

**What is in the health note (`repo.txt`) — one line each:**
- The date and time the note was made.
- Which version of the app you have.
- Your tablet name and Android version.
- How much memory the app is using right now.
- Whether the app’s engine is running, and for how long.
- The picture size and speed (frames per second) the app is using.
- Which picture is on screen — camera, screen share, test pattern, or none.
- Each source on or off, and how many pictures it has sent — camera, screen share, test pattern, picture file, video file, and microphone.
- Whether recording is on or off, and for how long.
- Whether streaming (Go live) is on or off, for how long, and how many frames were dropped.
- The last error message, if there was one.
- Whether camera and microphone permission are allowed.

**What should never be in it:** your stream key or any password should never be in this note — Security still has to do its final check of this. If you ever spot your stream key or a password in the pasted text, **do not send it** — tell the coordinator instead.

**If paste does not work:**
1. Tap **Test** again, then try pasting again in this chat.
2. The same note is also saved on the tablet as a file called `repo.txt` in the app’s own folder: `Android/data/com.technocraft27.obsphone/files/repo.txt` — open it (e.g. via the Files app or a computer + USB cable) and copy/send its text instead.
3. If the app shows an error instead, screenshot the whole screen so we can see its exact words.

👉 Tell me: `Test button: copied yes/no · paste worked yes/no · screen words: "…" · repo.txt file sent: yes/no`
