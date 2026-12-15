# 🗣️ Plain Words — hard words in simple words

For the owner. If a report or the dashboard uses a hard word, find it here.
Ask the Explainer: *“What does ___ mean?”*

Last updated: **2026-12-15**

---

## A–Z glossary

### A

- **AAB (Android App Bundle)** — A kit of parts for the app shop, which makes the right-sized app for each phone from it.
  - *Like:* a flat-pack furniture kit — the shop sends you only the pieces your room needs.
  - *Where you'll hear it:* Play Store release talk. You do **not** install this on your tablet; you install an APK (below).

- **APEX store** — Android's own auto-updating list of trusted padlock ID cards (certificates) that locked streaming checks first, before an older built-in copy.
  - *Like:* your phone's contacts list for trusted senders, quietly refreshed overnight by the phone maker — you never type it in yourself.
  - *Where you'll hear it:* RTMPS trust reports (“APEX store primary, system list fallback”). Plain version: the app now checks the fresh official list first; if neither list loads, locked streaming refuses loudly instead of quietly streaming unlocked through a fake padlock.

- **APK** — The ready-to-install app file you tap to install on Android.
  - *Like:* a ready-made meal in a box — just open and eat, no cooking.
  - *Where you'll hear it:* “Install `obs-phone-v0.4.1-test.apk`.” That is the file to tap on the tablet.

### B

- **Bitrate** — How much picture data is sent or saved every second; bigger numbers = clearer picture but bigger files and needs faster internet.
  - *Like:* how wide a garden hose is — wider hose, more water per second.
  - *Where you'll hear it:* Go-live and Record settings (“bitrate”), and the stats line while live.

- **Build** — Turning the written instructions (code) into an actual app file you can install.
  - *Like:* baking a cake from a recipe — the recipe alone is not a cake.
  - *Where you'll hear it:* “The build failed/passed”, “test build”. A *test build* is a cake made to try today, before the final recipe is locked.

### C

- **Cache** — Saved copies kept so the computer does not have to fetch or remake them every time.
  - *Like:* sticky notes on the fridge so you don't re-read the whole cookbook.
  - *Where you'll hear it:* CI work (“cache the downloaded parts”) — the automatic checker reuses saved building blocks to go faster. If the cache is old, it can also hold stale junk, so we clear it sometimes.

- **Certificate (padlock certificate)** — An ID card a server shows to prove it really is who it claims to be, used by locked streaming.
  - *Like:* a driver's licence at the door — you check the photo before letting someone in.
  - *Where you'll hear it:* RTMPS tests. Our home test server has a *self-made* ID card that no official list trusts yet — that's the `q-trust` question you answered.

- **Chip (in the app)** — A small label/box on screen showing what is live right now (Camera / Screen / Pattern).
  - *Like:* a luggage tag that says which bag is on the belt.
  - *Where you'll hear it:* “Camera chip is green.” Green now means the camera really is sending pictures — not just “someone pressed Start”.

- **CI (Continuous Integration)** — An automatic checker on GitHub that rebuilds the app and runs the tests every time something changes, so breakage is spotted fast.
  - *Like:* a homework auto-grader that marks every page the moment you hand it in.
  - *Where you'll hear it:* “CI is green” = all automatic checks passed. “CI full build” (below) = the checker building the *whole real app*, not just the small preview.

- **Codec** — A matched pair: one part squeezes video down to send/save, the other part opens it back up to watch.
  - *Like:* a zip bag and the zip itself — squeeze in, unzip to use.
  - *Where you'll hear it:* “H.264 / HEVC codec” in settings — those are the squeezing styles our app offers.

- **Commit** — Saving a snapshot of the project files into the project's record book, with a short note saying what changed.
  - *Like:* taking a dated photo of your desk so you can always go back to how it looked.
  - *Where you'll hear it:* “Fixed in code — needs retest” means the fix is saved, but you still must tap-test it on the tablet before we call it proven.

- **Coroutine** — A tiny helper task inside the app that can pause while waiting for something (like the camera) and resume when it arrives, without freezing everything else.
  - *Like:* a waiter who takes another order while the kitchen is cooking, instead of standing frozen holding one tray.
  - *Where you'll hear it:* Android app code. You never tap a coroutine; a frozen app sometimes means one got stuck waiting forever.

### D

- **Dirty tree (“dirty working tree”)** — The project folder has changes that are written but **not yet saved** into the record book.
  - *Like:* pencil edits on a draft page that haven't been filed away yet — they're real, but easy to lose.
  - *Where you'll hear it:* “Built, but uncommitted”, “in the working tree”. Translation: someone made it on this computer; it's not safely filed on GitHub yet.

- **dmReply** — The one-line plain-words answer an agent must write for you, which the Coordinator pastes into your message thread with that agent.
  - *Like:* the subtitle under a long report — the short version in your language, right where you'd look.
  - *Where you'll hear it:* In agent cards/reports (`dmReply` field). HR rule from 2026-12-15: every agent now includes one, so you never get only jargon. If a report has none, ask “Where's my dmReply?”

### E

- **Emulator** — A fake phone/tablet running on this computer, used for practice tests when no real device is handy.
  - *Like:* a flight simulator — same controls, no real plane leaves the ground.
  - *Where you'll hear it:* “Emulator blocked” today means this computer couldn't download the fake phone (network trouble), so your real tablet's taps are the main proof.

- **Encoder** — The part that squeezes the huge raw camera picture down into a small stream/file that internet and storage can handle.
  - *Like:* squeezing oranges into juice — the oranges are too big to send, the juice fits in a bottle.
  - *Where you'll hear it:* “Hardware encoder”, “encoder failed”. Phone hardware doing this job is why recording and going live work at all on a tablet.

- **Engine (libobs)** — The real OBS heart of the app: it mixes your scenes, camera, screen and sound, then records or sends them out.
  - *Like:* the kitchen everything flows through — ingredients in, finished dish out.
  - *Where you'll hear it:* “libobs 33.0.3 engine”, “engine build”. Our app borrows the proven desktop OBS engine instead of reinventing it.

- **Exact-key cache** — Saved building blocks the automatic checker reuses *only* when today's recipe label matches the saved label exactly; otherwise it rebuilds fresh.
  - *Like:* a labelled freezer box — you only use it if the label says exactly today's dish and date, never an old unnamed box that “might be similar”.
  - *Where you'll hear it:* CI Option A work (“exact-key deps cache, no restore-keys”). Plain version: no stale, half-matching parts are ever quietly reused — a cache miss just means a slower (but honest) rebuild.

### F

- **Frame** — One single still picture; video is many frames flipped very fast (e.g. 30 per second).
  - *Like:* one page of a flip-book cartoon.
  - *Where you'll hear it:* “First real frame”, “no frames for 5 seconds”. If frames stop arriving, the picture freezes — that's what the camera watchdog (below) watches for.

### G

- **GitHub release / tag** — A named, dated copy of the app put on GitHub for downloading, like `v0.4.0`.
  - *Like:* putting a labelled jar on the shelf — “this one, from this date, is the one we tested”.
  - *Where you'll hear it:* “v0.4.0 shipped”, “rc” = a *release candidate*, a near-final jar we test before the final label. “Nothing tags before evidence” = we won't label a new version until your tablet tests prove it.

### H

- **Hash / pinned** — A short fingerprint made from data; “pinning” means fixing one exact version (or one exact padlock ID) and refusing substitutes.
  - *Like:* a thumbprint for a file — same file, same print; change one letter, completely different print. Pinning a version is like taping the recipe card so nobody swaps in a different recipe.
  - *Where you'll hear it:* (1) *Golden hash test* — the test picture must produce the exact same fingerprint every time, proving nothing changed. (2) “Pinned libobs 33.0.3” — we locked that exact engine version. (3) *Certificate pinning* (an option we did **not** pick for the test server) would mean trusting only one exact padlock forever.

- **Host test** — A test run on this computer (not on your tablet).
  - *Like:* checking the car's lights in the garage instead of on the road.
  - *Where you'll hear it:* “Host tests 13/13 passed.” Good news, but garage checks don't prove it drives — your tablet retest does that.

### J

- **JNI (the bridge)** — The translator bridge between the Android-facing part of the app (Kotlin buttons and taps) and the engine part written in C.
  - *Like:* a bilingual waiter carrying orders between you and a kitchen that only speaks another language.
  - *Where you'll hear it:* “JNI bridge”, file names like `jni-bridge.cpp`. If the bridge drops a message, taps do nothing — that's a whole category of our early bugs.

### L

- **Live / Go live** — Sending your picture and sound to a server right now so other people can watch as it happens.
  - *Like:* a phone call where everyone you invited can listen in live.
  - *Where you'll hear it:* The red **Go live** button + LIVE timer. The timer counting = it really is sending.

### M

- **MediaProjection** — Android's official permission system for sharing your screen — the button where Android asks “Start now?” before anything is shown.
  - *Like:* asking the house owner before pointing a camera at their screen.
  - *Where you'll hear it:* “Share screen → Start now”. You confirmed this path works on your tablet ✓.

- **MediaStore / Gallery publishing** — Android's official catalogue where recordings are filed so Gallery (and other apps) can find and play them; “publishing” is the finishing step that announces *“this recording is complete”* once saving ends.
  - *Like:* the library's card catalogue — a book on a shelf nobody can find might as well not exist, and a book still being written shouldn't be listed as ready yet.
  - *Where you'll hear it:* “MediaStore (Gallery) fix” for Record — without the publishing step a recording can look lost, unfinished or unplayable in Gallery even though the file secretly exists on the tablet.

- **MP4** — The common video file shape recordings are saved in; plays in Gallery and everywhere.
  - *Like:* a standard shoebox size that every shelf accepts.
  - *Where you'll hear it:* “Record writes an MP4 to Movies/recordings”. Recording to a file is the private option: nothing leaves the tablet.

### O

- **Option A / Option B** — The team's labels for two rival plans; always ask *which* Option A/B (the words get reused for different choices).
  - *Like:* “Plan A / Plan B” on a whiteboard — A usually means “do the whole job properly”, B means “the cheaper honest shortcut”.
  - *Where you'll hear it:* (1) *Checker plans:* **Option A** = GitHub's checker builds the *whole real app* with all its parts inside CI. **Option B** (already live) = cheaper guard: the checker openly labels preview-only builds and inspects the app file, without building the full engine. (2) *Video-file plan:* Option B (use Android's built-in reader) was chosen over Option A (extra downloaded reader parts). Same letters, different decision — the sentence around them tells you which.

### P

- **Permission** — Your allow/deny choice (camera, microphone, internet) that Android asks about before the app may use something.
  - *Like:* handing someone a key to one room of your house — you choose which rooms.
  - *Where you'll hear it:* “Allow camera & mic” pop-up. Missing Internet permission once meant live streaming could *never* connect (now fixed ✓).

- **Preview** — The small live picture on screen showing what the camera/screen is sending right now, before it's recorded or sent out.
  - *Like:* the viewfinder on a camera — what you see is what you'd get.
  - *Where you'll hear it:* “ON PREVIEW · CAMERA” tag, test pattern showing until the first real frame (so you never see black by design).

- **Preview slice** — A small practice slice of the app (the preview-only build, e.g. on a fake phone) proving parts work — deliberately *not* the whole app.
  - *Like:* one rehearsal scene or a tasting spoonful — it proves the recipe direction, it is not dinner.
  - *Where you'll hear it:* “x86 preview slice in flight; not a ship gate”, “CI green = preview-only, full engine NOT exercised”. Plain version: green on a preview slice must never be sold to you as “the real app passed”.

### R

- **Record (REC)** — Saving picture and sound to a file on the tablet (MP4), nothing sent to the internet.
  - *Like:* a tape recorder in the same room — only you press play later.
  - *Where you'll hear it:* Red **Record** button + REC timer. Timer counting + a playable file in Gallery = it truly worked.

- **Relink bundle** — A spare-parts zip published with a release so anyone can rebuild the app with a *replacement* video library part swapped in and everything bolted back together.
  - *Like:* a flat-pack's spare screw bag plus instructions, kept so you can legally swap a broken part instead of throwing the whole furniture away.
  - *Where you'll hear it:* `NOTICE.md` licence section and the v0.4.0 release (`relink-v0.4.0-arm64-v8a.zip`, published and checked 2026-12-15, offer valid at least three years). Plain version: this is paperwork-proof, kept for the video-library licence — nothing for you to install or tap.

- **RTMP** — The *unlocked* live-streaming language: picture, sound and your secret key travel readable by anyone in between.
  - *Like:* sending a postcard — anyone handling it can read it.
  - *Where you'll hear it:* The server box labelled “unencrypted”. Fine for home-network testing only; never paste a real key into a public/unlocked stream.

- **RTMPS** — The *locked* version of the same live streaming (the “S” is for Secure): everything travels inside a padlock the server must prove with its ID card (certificate).
  - *Like:* a sealed, tamper-proof envelope instead of a postcard.
  - *Where you'll hear it:* The next release (v0.4.1) work. Your approved plan: *test builds* trust our home test server's self-made padlock (the “test-only switch”); the *released* app stays strict and refuses unknown padlocks.

### S

- **Scene / Source** — A *source* is one ingredient (Camera, Screen, Mic, Test pattern); a *scene* is the arranged stack viewers actually see.
  - *Like:* instruments (sources) vs. the band's stage layout (scene).
  - *Where you'll hear it:* “Scene editor”, “capture chips”. Our app keeps the real OBS scene system inside, even though the phone screen shows a simpler control deck.

- **Stall** — The camera stops sending new pictures while still claiming to be live — the tap is open but no water comes out.
  - *Like:* a garden hose kinked shut: the tap is on, the handle says “flowing”, and nothing reaches the end.
  - *Where you'll hear it:* “Camera stalled”, “stall watchdog”. Our guard treats about 5 seconds with no new pictures as a stall, shows the test pattern again, and restarts the camera (max 3 tries) — covering the lens does *not* cause this, since black pictures still count as flowing.

- **Shader / GLES / EGL** — The phone's graphics-chip helpers: EGL opens the drawing window, GLES is its drawing language, and a shader is a tiny program the chip runs to colour each pixel.
  - *Like:* EGL = opening the paint box; GLES = the brushes; shader = the exact mixing recipe for each colour.
  - *Where you'll hear it:* “GLES backend”, “shader translation”. Plain version: this is the plumbing that lets the desktop OBS engine draw on a phone screen at all.

- **Signing key** — Your private secret seal proving “this app really came from me” — the app shop checks it before trusting an update.
  - *Like:* your house key / wax seal on a letter — copies of the shape are useless without the real one.
  - *Where you'll hear it:* Play Store prep. Test builds today use a *public test seal* anyone could copy, so a real seal (kept only by you — you said “sure” ✓) is needed before the shop accepts us. Never send this key to anyone, including us.

- **Stream key** — The secret password that proves “this live stream belongs to my channel” to the server.
  - *Like:* the password to your own TV channel — whoever holds it can broadcast as you.
  - *Where you'll hear it:* The key box on Go-live. It is *never saved* by the app and must be hidden in every screenshot.

### T

- **Test pattern** — The coloured bars and moving box shown before any real camera picture arrives.
  - *Like:* a TV station's “please stand by” card.
  - *Where you'll hear it:* “Pattern first, then camera” in your retest list. Pattern-forever = the camera never delivered a single frame; black-forever was the old bug we fixed.

### W

- **Watchdog** — A timer-guard inside the app that counts incoming camera frames and, if they stop for about 5 seconds, declares the camera stuck and restarts it automatically (up to 3 tries).
  - *Like:* a night guard who walks the corridor every minute — silence too long means go check the doors.
  - *Where you'll hear it:* ISSUES #2, “stall watchdog” — blueprint written 2026-12-15 and now reported landed in the test build, awaiting your tablet retest: you'd see green turn grey, the test pattern return, then green come back only when real pictures flow again.

---

## This week's team activity in plain words

**Week of 2026-12-15** — newest first. Each line: what the team did, in words with no homework attached.

- **2026-12-15 — update: the fake-phone check is now really running in GitHub's checker, still booting.** I checked run `49505165494` just now: the computer checks, the phone-tools check, and the preview-app build all passed, and the pretend-phone job is the only one still running — **still booting**, no pass/fail verdict yet. So the earlier “drafted, not switched on” line below is already overtaken by events; your tablet still decides the real pass/fail.
- **Locked live streaming is being fitted for testing (RTMPS test-switch).** You approved the safest plan: only the *test* app will trust our home test server's self-made padlock, while the real released app stays strict and refuses unknown padlocks. The builder has already proven the fitting clicks onto a completely clean copy of the streaming code. Next step is your tablet: the good test server must stay LIVE for a full minute, and the bad one (wrong padlock) must be refused fast — never LIVE.
- **The automatic checker is being taught to build the whole real app (CI full build).** Until now GitHub's checker only proved the small preview parts. The Release Engineer is wiring it to assemble the *complete* app — engine, camera, recording, streaming and all — from scratch each time, reusing saved building blocks so repeat checks stay quick. His first full run is how he'll be graded.
- **A guard is being planned for a freezing camera (camera watchdog).** The Explorer wrote the exact blueprint: count the camera's incoming pictures every second; if none arrive for 5 seconds, show “camera failed”, bring back the test pattern, and restart the camera by itself — at most 3 tries. A related small win is already made (not yet filed): while the Camera label is green it will also show the picture size big and clear, like `1280x720`.
- **Your message threads on the dashboard now leave you alone while reading (DM dashboard).** The designer fixed the scrolling fight: new messages only pull the page to the bottom if you were already at the bottom, just switched conversation, or just sent a message yourself. Scrolling up to read old messages is no longer interrupted. The new dashboard look (v5) is judged by your eyes — tell us what still looks bad.
- **A plan for a fake-phone automatic test is drafted, not yet switched on.** The Tester wrote and checked the step-by-step plan for running the app on a pretend phone inside GitHub's checker. The main checker is untouched by it so far, and since downloading the fake phone keeps stalling on this network, your real tablet remains the main proof.
- **Your tablet retest is now the team's bottleneck — in a good way.** The fixes for the camera permission pop-up, pattern-instead-of-black, honest green light, and clear Record/Live status lines are saved in the test app (`obs-phone-v0.4.1-test.apk`, installs over the old one). Nothing new gets its final “released” label until your one-sitting checklist (tasks 1–8, about 15 minutes) says they work on the real tablet.
- **Recording and picture-rotation checks are queued next.** The team is sorting why recordings can be hard to find/play in Gallery (they must be properly catalogued) and will ask you to turn the tablet all four ways — upright, sideways, upside-down — while recording, to be sure files never come out squashed or black.

*Ask me any hard word — “What does ___ mean?” — and I'll add it above.*

---

## Dashboard jargon audit (2026-12-15)

**How I checked:** every visible string in `dashboard.html` (161 text/label strings, code hidden) plus the `status.json` texts the page shows word-for-word (agent job/status lines, issues, questions, orders, HR board, recent activity, planner panel, picture labels).
**Headline:** the page's own labels are mostly plain already. The hard words arrive because agents' raw `status.json` sentences are pasted onto the page untouched. Code-only names (CSS/JS variable names) the owner never sees are not listed.

For the UI agent: “Covered?” = whether this file already explains the word. “Say instead” = one-line plain replacement to show the owner (details can stay in a “show technical details” fold).

| Hard word | Where the owner hits it | Covered here? | Say instead |
|---|---|---|---|
| watchdog | `status.json` Explorer job line; orders (“watchdog + chip-detail next”); HR board | ✅ Yes — *Watchdog* | “camera guard” |
| APEX / conscrypt store | Repo Scout's status line (“APEX conscrypt store → system fallback”) | ✅ Yes — *APEX store* | “phone's trusted padlock list” |
| stall / stalling | Explorer line; Tester question (“keeps stalling on this network”) | ✅ Yes — *Stall* (note: download-stuck sense here, camera sense there) | “stuck / stopped moving” |
| cache / exact-key cache | Tester line (“emulator/image cache”); Release Engineer job (“Option A CI run (cache/timing)”) | ✅ Yes — *Cache*, *Exact-key cache* | “saved building blocks” |
| emulator | Top tests line (“Emulator blocked…”); Tester lines; orders; issues card | ✅ Yes — *Emulator* (issues card already glosses it inline — keep that habit) | “fake test phone” |
| AAB | Legal line: “Tester TODO6 release-AAB PASS” | ✅ Yes — *AAB* | “app-shop kit check passed” |
| widget | Nowhere visible in dashboard/status (2026-12-15 scan) | ❌ No entry | If a widget is added: “small box on this page” |
| CI / “GitHub CI green on main” | Top badge — live text overwrites the plain offline label (“Auto-checks on GitHub: all green”) | ✅ Yes — *CI*, but the badge itself shows the raw code | Badge should always read “Automatic checks on GitHub: passed ✓” |
| host (“Host tests 13/13”, “host checks”) | Top line + progress tile subtitle | ✅ Yes — *Host test*, but no gloss on the page itself | “checks on this computer” |
| RTMP / RTMPS / chip / MediaStore / engine (libobs) / MP4 / permission / stream key / signing / certificate / relink bundle / Option A·B / dmReply / preview slice | Picture labels, issues, questions, orders, agent lines throughout | ✅ Yes — all have glossary entries | Keep as-is; add “(see Plain Words)” link on first use per card |
| q-trust | Coordinator line (“q-trust already answered”), secure-streaming order, Planner question | ❌ No — it's a code-name; the question card explains it, the chips don't | “padlock-trust choice” |
| spike | Coordinator view (“RTMPS spike”); Android Builder job (“Track 1 spike”) | ❌ No | “quick try-out build” |
| specced / persistent | Explorer job (“residuals specced: stall watchdog + persistent size”) | ❌ No | “planned in detail / size stays shown” |
| working tree / uncommitted | Explorer, Legal, Project Manager, Builder, UI lines (“not yet filed”, “uncommitted”) | ⚠️ Partly — *Dirty tree* covers “uncommitted” | “made here, not yet saved on GitHub” |
| smooth-scroll fight / momentum / poll | UI designer job + status lines (“DM smooth-scroll fight fix”, “Momentum scrolling during polls”) | ❌ No (the page's own “refreshed every 3 seconds” is the good example) | “page gliding while you scroll” / “auto-refresh” |
| YAML, KVM, udev, AVD, headless, screencap, logcat | One long Tester status sentence (15 steps…) shown in the table/DM | ❌ None covered | Show only “fake-phone test steps written”; hide the rest under “technical details” |
| x86_64 / device-half / full-engine | Tester job/view, HR board, Release Engineer line | ⚠️ Partly — *Engine* yes; the phrases no | “this computer's fake phone / real-tablet half / whole real app” |
| SurfaceView / swapchain / canvas staleness / driver-dependent | Critic job + status (rotation audit) | ⚠️ Partly — *Shader/GLES/EGL* yes; these no | “drawing window / picture area / phone's drawing helper” |
| Block 1/2, iff, gates, PASS | Planner job (“Block2 iff gates1-4 … all PASS”) | ❌ No | “release group 1/2 — only if every check passes” |
| ship order / smoke / evidence | Planner view, Project Manager wants (“evidence rows”), orders (“tablet evidence”) | ⚠️ Partly — *tag* yes (in *GitHub release/tag*); smoke/evidence no | “release order / quick try-out on your tablet / proof screenshots” |
| canary sweep / grep / playpath / pass-through | Security job + status (secret-leak check report) | ❌ No (*JNI* in that sentence is covered) | “secret-leak check / search — nothing found” |
| Marker / parity / digest-verified / TODO6 | Legal status line (longest sentence on the board) | ⚠️ Partly — *Relink bundle* yes; these no | “warning label / rebuild matches / fingerprint checked” |
| § / gated / pinned comment | Marketing status (“§14 … pinned-first-comment”); Instructions status (“9-10 gated”) | ⚠️ Partly — *Hash/pinned* yes, but “pinned comment” is a different sense | “section 14 / waits until ready / stuck-on-top comment” |
| CA trust bundle, mbedTLS, librtmp, LGPL, fork, Track 1, decoder route B | Repo Scout job/status/wants/view | ⚠️ Partly — *Certificate/APEX* yes; the rest no | “padlock ID list / lock library / copied version / first job” |
| standby (×12), probation, triggers, clear bars | HR view + HR board rows (“Standby pool wakes on triggers”) | ❌ No — “standby” is used everywhere, defined nowhere | “waiting helpers / new helpers on trial / wake-up signs” |
| bottleneck, B0–B5, est., tracker | Project Manager status (“retest is the bottleneck … B0-B5 ~56% est.”) | ❌ No | “waiting on your tablet test / about halfway” |
| dependency-ordered | Instructions status | ❌ No | “in the right order” |
| PRs / thresholds | GitHub reporter status; HR board (“Watch list + thresholds”) | ❌ No | “change requests / alarm levels” |
| async, mutex, stride, NV12, tick, obs_source names | Android Builder job + status (file/function names) | ❌ No | Show only “new still-picture source built”; hide the rest |
| P0 / P1 / P2 / P3 | Orders board priority chips | ❌ No (defined in `docs/ISSUES.md`, not here) | “blocks everything / important / later / whenever” |
| served / quality / received (order stages) | Orders board stage words | ❌ No | “done and sent / being polished / just arrived” |
| SONAME | Orders title (“Startup crash SONAME fix”) | ❌ No | “startup name-tag fix” |
| 720p | Orders title (“Green capture light (720p indicator)”) | ❌ No | “picture-size light (720p)” |
| diagnostics / truthful states | Orders notes (permission order, record order) | ❌ No | “fault-finding tests / honest labels” |
| YUV, 0x4000, LAN, rc.1 | Known-issues cards (YUV and LAN are glossed inline ✓; `0x4000` and `rc.1` are not) | ⚠️ Partly — *rc* yes (in *GitHub release/tag*); YUV/LAN/hex no | Keep inline glosses; write “16 KB spacing rule (Play Store)” with no hex code |
| background (streaming) | Planner question (“stream or record while the app is closed”) | ⚠️ Partly — glossed inline in the question; no glossary entry | Keep the inline gloss “while the app is closed” |
| debug key | Signing question (“public test seal (debug key = test key anyone can copy)”) | ⚠️ Partly — *Signing key* yes; glossed inline ✓ | “public test seal anyone can copy” |
| blessings ⭐ | Page hint (“stars (⭐ blessings)”), every HR-board row, agent table | ❌ No | “praise stars ⭐” |
| verdict / stale | “your tablet verdict on v5 look” (UI wants, HR board); “no stale labels” | ❌ No | “your decision / out-of-date” |
| fallback / union | HR board (“offline fallback names fixed”, “agent-table union”) | ❌ No (dashboard code words named “fallback” are not visible — ignored) | “backup copy / combined list” |
| submodule / clone / dual-patch | HR board Android Builder row | ❌ No | “borrowed copy / exact copy / two small repair changes” |
| SPDX | HR board Legal row (“release conditions + SPDX checklist”) | ❌ No | “licence checklist” |
| a11y / 48dp / TalkBack semantics / KPI / ELF / chmod / udev | Recent-activity feed (commit-style lines) | ❌ No | “buttons big enough to tap / screen-reader labels / score boxes / checker inspects the app file” |
| skeleton / UI | Release timeline notes (“skeleton + test picture”, “new UI + crash fix”); “UI designer” name everywhere | ❌ No | “basic frame + test picture / new screen look”; spell out “screen designer” in notes |
| offline | Page footer/hints (“Works offline too”, “server offline — answer in chat instead”) | ⚠️ Everyday word, but never glossed | “works without internet / the page's saved copy” |

**Biggest wins for the UI agent (no new glossary needed):**
1. Stop copying raw agent `say` sentences onto the board — shorten each to one plain line (the `dmReply` style) and fold the full text under “technical details”. This alone fixes the YAML/KVM, SurfaceView, canary, mbedTLS and async rows.
2. Keep the top badge/offline labels plain: live `status.json` text (“GitHub CI green on main”, “Host tests 13/13”) overwrites friendlier built-in labels.
3. Add a “Plain Words” link on first use of covered terms (watchdog, APEX, emulator…) per card, instead of relying on the owner opening this file separately.
4. Replace the uncovered code-words above in `status.json` authoring (q-trust → “padlock-trust choice”, P0 → “blocks everything”, blessings → “praise stars”) so future boards are plain at the source.

*Ask me any hard word — “What does ___ mean?” — and I'll add it above.*

---

## Naming rule (2026-12-15)

**Owner order:** every name you can see must be **unique, meaningful, and simple**. No two names may look the same — if they do, you cannot tell which one to tap.

### 1. Release names on GitHub

All 13 releases were renamed on 2026-12-15. The format is:

**`<number> — <simple words about what is inside>. <Install this one. / Do not install.>`**

Three examples:
- `0.4.1 — New test app inside. Install this one.`
- `0.4.2 — New fixes inside. Install this one.`
- `0.4.0 — Old app. Do not install.`

### 2. Rule for future updates

- Start with the number, so every name is unique and new-to-old is clear.
- Use a few simple words to say what is inside.
- End with a plain instruction: **“Install this one”** or **“Do not install” / “Ignore this one.”** Only the one file we want you to use may say “Install this one.”
- Never put jargon in a name you can see — no `rc`, `pattern`, `ENGINE`, `build`, `preview`, or `snapshot`. Technical names may stay in code for engineers, but anything owner-visible follows this rule.

### 3. Same rule on the dashboard

- **Card titles** say what the card is for, in simple words: “Pick a file here”, “Do this now”, “Questions for you”.
- **Button names** say which file it is and what happens when you tap it: “New test app”, “Old safe app”, “Not an app — do not tap”.
- Never reuse a card or button name for a different thing.
