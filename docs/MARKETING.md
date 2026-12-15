# Marketing plan — OBS Studio for Phone

> Honest launch plan, before anything is posted. Nothing in this plan
> has been posted yet. The owner ticks items off in order (§3).

**What we can honestly say today** (from `README.md`, `docs/PROJECT.md`,
`docs/PRIVACY.md`):

- Free, open-source Android app, GPL-2.0-or-later, on GitHub as `v0.4.0`.
  Independent project — **not** an official OBS product.
- Android 10 or newer (`minSdk 29`), `arm64-v8a` builds.
- Camera (Camera2), microphone, and screen share (MediaProjection) as inputs.
- **Record** saves MP4 files on the device (`Movies/recordings/`).
- **Go live** streams RTMP (`rtmp://`) to a server address and stream
  key the user enters. The stream key is never saved on the phone.
- Limits, always stated: **unencrypted RTMP only** (`rtmps://` does not
  work yet) and **foreground only** (leaving the app stops capture).
- Limits, never claimed: no iOS, no Play Store listing yet, no
  background streaming/recording.

Before posting anything, check the live GitHub release page says
`v0.4.0`. If it still says `-rc`, change the version word in every text
in §4 to match the real tag.

## 1. Who wants this app?

| Person | Why they want it (one line) |
|---|---|
| Small streamers | They can go live from the phone they already own, with no computer or capture card. |
| Teachers and churches | They can record a class or service on a phone or tablet and keep the file, or stream it to their own server. |
| Phone-only creators | Their phone/tablet is their only camera and computer, so a Record button on the device itself replaces borrowing a PC. |
| OBS fans | They know OBS scenes/sources from desktop OBS and want the same idea — and the real libobs engine — running on Android. |

## 2. Where to announce, in order

Do these in this order. Each step gives the next step something real to
link to (a polished release, then a demo video, then a draft page).

### 2.1 GitHub release polish — first, always

This is the home page every other post links to. No announcement can
work until this is done.

- [ ] Release title and notes for `v0.4.0`: what is new (camera, screen,
      mic, Record to MP4, Go live RTMP), what does not work yet
      (foreground only, `rtmp://` not `rtmps://`, no iOS, not on the
      Play Store), and how to install (download `obs-phone-*.apk`,
      allow installs, grant camera/mic permissions).
- [ ] Attach the `arm64-v8a` APK and state the phone/tablet it was
      tested on, if any. Never attach signing keys.
- [ ] Repository topics (short tags under the repo name), e.g.:
      `android`, `libobs`, `live-streaming`, `rtmp`, `camera`,
      `screen-capture`, `mp4`, `gpl`, `open-source`. (Topics help
      people searching GitHub find it; they are not ads.)
- [ ] Keep the "independent project, not an official OBS product"
      line visible in the README (it is already there — do not remove).
- [ ] README GIF idea (15–20 seconds, under ~5 MB, loops):
      1. Open the app — test pattern shows, chips at the bottom dark.
      2. Grant camera — preview swaps to the real camera, Camera chip
         turns green.
      3. Tap **Record** — red REC timer starts. Tap again to stop.
      4. Play the MP4 back in the phone's gallery (proves the file works).
      5. Freeze on the preview with the status line naming the live
         source and GPU.
      Record it on a real phone with Android's built-in screen recorder;
      crop tightly; add captions burned in ("Camera → Record → playback").
      Do not use a fake stream key or a real server address in any shot.
- [ ] Three clean screenshots for the release/PR: preview live,
      recording (REC timer visible), Go live screen (server field
      labelled unencrypted, stream key field empty/masked).

### 2.2 Reddit — r/obsstudio and r/androiddev (help first, disclose)

Rules that save the post: read each subreddit's pinned rules first;
say "I made this" in the first line; help people before linking.

- **r/obsstudio** (end users, OBS fans):
  1. Do not drop a launch link on day one. Answer a few questions
     helpfully first (you are allowed to be a community member).
  2. If the rules allow a self-made-tools post (check, or ask the
     moderators by modmail first), post the forum text in §4.2:
     why you built it, what it does, the honest limits, and one
     specific question ("does screen+camera preview look right on
     your phone?").
  3. Reply to every comment the same day. Post bugs found into GitHub
     issues, and say so publicly.
- **r/androiddev** (developers, not end users): post the dev text in
  §4.3 — the interesting part is *how*: libobs + a GLES3 backend,
  Camera2 rotation, MediaCodec encoders, MediaProjection consent.
  Ask for technical feedback, not downloads. Link the repo, not just
  the APK.
- One subreddit at a time, on different days. Never the same text
  pasted into many subreddits in one hour — that is spam and gets
  accounts banned.

### 2.3 OBS forums and Discord

- Ask first: post in the correct "third-party tools / projects" place
  the forum lists, or ask a moderator which channel fits. Do not
  assume a showcase thread is allowed.
- Use the forum text in §4.2. Say clearly: independent project, not
  official, not endorsed by the OBS team.
- Offer to take bug reports in GitHub issues (not in chat threads,
  where they get lost) and report back what was fixed.

### 2.4 Product Hunt — draft first, launch later

Checked rules: the current Product Hunt Launch Guide (help centre,
"Build your product page" + "How to promote your launch"). Basics:

- Required page fields: name (≤40 characters, no tagline/emoji in the
  name), tagline (≤60 characters), description (≤500 characters),
  logo (240×240 px), at least 1 gallery image (recommended
  1270×760 px; 3+ is much stronger), up to 3 launch tags, and your
  role ("I made this"). Pricing: mark **Free**. Link the direct
  GitHub release URL (no link shorteners).
- A video/demo and the pinned first Maker comment (≤5,000 characters)
  are optional but strongly recommended. Maker comment structure:
  who you are → why you built it → the 2–3 things it does → who it
  is for → what feedback you want. Use §4.5.
- Save as **draft** until the demo video (§2.5) exists, then schedule
  (dates can be picked up to 30 days ahead; a launch runs one day,
  midnight Pacific Time). Scheduled launches are reviewed — an
  unfinished page can be removed, so schedule only when ready.
- Hard rules: **never ask for upvotes** (ask for feedback/comments),
  no paid/like-for-like upvotes or comments, no contests tied to
  upvotes, no mass DMs or scraped email lists, no fake/extra accounts.
  Votes bought or begged can get the launch removed and the account
  banned.

Suggested draft fields:

| Field | Draft text |
|---|---|
| Name | `OBS Studio for Phone` |
| Tagline (≤60) | `Record and stream live from Android, OBS-style` |
| Description (≤500) | `Free, open-source Android app (GPL-2.0) built on libobs: camera, screen and mic capture, MP4 recording, and RTMP live streaming — all from your phone or tablet. Android 10+, arm64. Honest limits: foreground only, unencrypted RTMP. Not on the Play Store yet; download the APK from GitHub.` |
| Tags (pick 3) | `Android`, `Live Streaming`, `Open Source` |

### 2.5 YouTube / TikTok demo — the 60-second shot-list

One video, shot on a real phone. Vertical (9:16) for TikTok/Shorts;
the same file works on YouTube. Show real taps, no mock-ups.

| Time | Shot | On-screen text | Voiceover / caption |
|---|---|---|---|
| 0:00–0:05 | Person holds phone up, wants to stream; closed laptop in background | `No PC. Just this phone.` | "No computer spare? You can still go live — from this." |
| 0:05–0:12 | Open app, tap camera permission OK; preview swaps test pattern → real camera, chip turns green | `Camera + mic in seconds` | "Grant camera and mic. The preview is live." |
| 0:12–0:20 | Tap **Share screen**, accept Android prompt; screen shows above camera | `+ screen share` | "Share your screen too, if you want." |
| 0:20–0:35 | Tap **Record**; REC timer runs ~5 s of real talking; tap Stop | `Tap Record → MP4 saved` | "Tap Record. That's it — a video file on your phone." |
| 0:35–0:45 | Open the saved MP4 in the gallery and play 3 s (sound audible) | `Playback works 🔊` | "And here it is, playing back with sound." |
| 0:45–0:55 | Back in app, type a **test** server URL + fake key (never a real key), tap **Go live**; LIVE timer starts | `Go live → your RTMP server` | "For live: type your server, tap Go live." |
| 0:55–1:00 | End card over the live preview | `Free + open source · Android 10+ · link below` | "Free and open source. Link below — honest limits in the description." |

Video description (paste-ready): the limits list from the top of this
file, install steps, "independent project, not official OBS", and the
GitHub link. Pin a comment disclosing "I made this; bug reports on
GitHub please". Never show a real stream key, a real server address,
or anyone who did not agree to be filmed.

### 2.6 F-Droid — the slow, high-trust channel

F-Droid is a free/open-source Android store. This app fits its mission
well — GPL-2.0-or-later, and (per `docs/PRIVACY.md`) no accounts, no
analytics, no ads, no trackers. That fit is real, but inclusion is
work, not a button. Checked rule source: F-Droid Inclusion Policy
(`https://f-droid.org/en/docs/Inclusion_Policy/`).

What F-Droid requires, and what it means here:

1. **Free licence, verified from source.** GPL fits. Reviewers check
   that the published source really builds the app. FFmpeg is built
   LGPL-2.1+ only (no `--enable-gpl`, no x264/x265) — keep that true.
2. **No proprietary tracking/ads.** No Google Play Services, Firebase,
   Crashlytics or ad/analytics SDKs in the build. Today: none
   (`docs/PRIVACY.md`). Keep it that way; additions need a FOSS
   alternative or a flavour without them.
3. **Build transparency.** F-Droid rebuilds apps from public source
   with a free toolchain. The whole build — libobs, FFmpeg, native
   libraries — must be buildable from source in the submission
   metadata (`fdroiddata`), or from trusted, freely licensed
   prebuilt sources. This is the biggest engineering item: budget
   days, not hours, and test-build from a clean checkout first.
4. **Unique app ID, own domain preferred.** The Android application
   ID must be unique and not collide with another app's. Check the
   current ID before submitting.
5. **Actively maintained and functional.** The app must work as
   described, have ongoing maintenance, and have been **in public
   development for at least 6 months** — unless it already has proven
   users, or the author maintains other F-Droid apps. If the project
   is younger than that, the honest move is to build public users
   first (GitHub releases, then the posts above) and apply when
   eligible, rather than pad the history.
6. **No trademark trouble.** Apps must not infringe third-party
   trademarks. "OBS" is an OBS Project trademark and this is an
   independent project — the listing must keep the "not an official
   OBS product" framing, and expect reviewers to look at the name.
7. **Submission path:** prepare build metadata in the `fdroiddata`
   repo and open a merge request; reviewers inspect licences,
   dependencies and anti-features (labels, not automatic rejection).
   Rejection can be appealed/re-filed after fixes. If main-repo
   inclusion is refused, a separate self-hosted F-Droid repo is the
   fallback — do not promise main-repo listing dates to anyone.

## 3. Launch checklist (tick in order; S < 1 h · M ≈ half day · L ≈ 1–2 days)

- [ ] 1. Confirm the GitHub release really says `v0.4.0` (or fix every
      text in §4 to the real tag) — **S**
- [ ] 2. Polish release notes: new / not-yet / install steps / limits — **S**
- [ ] 3. Add repo topics; check README keeps "not official OBS" line — **S**
- [ ] 4. Record the README GIF (pattern → camera → Record → playback) — **M**
- [ ] 5. Take 3 screenshots (live preview, REC timer, Go live screen) — **S**
- [ ] 6. Shoot the 60-second demo (§2.5) on a real phone — **M**
- [ ] 7. Upload video (YouTube + TikTok), description with limits, pin
      the "I made this" comment — **S**
- [ ] 8. Write all 5 texts from §4 with real links filled in — **S**
- [ ] 9. Read r/obsstudio + r/androiddev rules; help in threads first — **M**
- [ ] 10. Ask r/obsstudio moderators / post forum text (§4.2) — **S**
- [ ] 11. Post r/androiddev dev text (§4.3) on a different day — **S**
- [ ] 12. Ask in OBS forum/Discord for the right place, then post — **S**
- [ ] 13. Reply to every comment same day; log bugs as GitHub issues — **M**
- [ ] 14. Build the Product Hunt **draft** (fields in §2.4) — **M**
- [ ] 15. Do NOT schedule Product Hunt yet; note the earliest good
      date (after video + first feedback) — **S**
- [ ] 16. Post the short social text (§4.4) once, with the video — **S**
- [ ] 17. F-Droid prep: clean-source build test, check app ID + licence
      chain, check the 6-months-public rule honestly — **L**
- [ ] 18. If eligible, open the `fdroiddata` merge request — **L**
- [ ] 19. Publish a one-week-later update post: fixes made from real
      reports, with device models named — **S**
- [ ] 20. Schedule Product Hunt only when the page, video and Maker
      comment are complete — **S**

Success = real device test reports and fixed bugs, not star counts.

## 4. Ready-to-paste announcement texts

Replace `[release URL]`, `[repo URL]`, `[video URL]`,
`[device model]` before posting. Keep the limits in — they are why
people will trust the post.

### 4.1 Short version (GitHub Discussion / release announcement)

> I built this: **OBS Studio for Phone v0.4.0** — a free, open-source
> (GPL-2.0) Android app built on libobs, the real OBS engine. Camera,
> screen and mic capture, MP4 recording, and RTMP live streaming from
> your phone. Android 10+, arm64.
>
> Honest limits: foreground only, and RTMP is unencrypted
> (`rtmp://`, not `rtmps://`). Not on the Play Store yet, no iOS yet.
> Independent project, not an official OBS product.
>
> Download: [release URL] · Source: [repo URL]
> Tested so far on: [device model]. Bug reports with a screenshot
> help most — thank you!

### 4.2 Forum version (OBS forums / r/obsstudio, with permission)

> **Disclosure:** I am the developer of this project. Mods, please
> remove this if it does not belong here — I asked before posting.
>
> OBS Studio has no official mobile app, so I built an independent,
> free, open-source one (GPL-2.0) on the real libobs engine:
> **OBS Studio for Phone v0.4.0**.
>
> What it does today (Android 10+, arm64):
> - Camera (Camera2), microphone and screen share (MediaProjection)
>   as sources, with an OBS-style live preview and source chips.
> - **Record** saves an MP4 to the phone (`Movies/recordings/`).
> - **Go live** streams RTMP to a server URL/key you enter. The key
>   is never saved on the device.
>
> What it does not do yet — please read before trying:
> - Foreground only: leaving the app stops recording/streaming.
> - RTMP is unencrypted (`rtmps://` not supported), so use a private
>   or trusted server/network.
> - Not on the Play Store, and there is no iOS version yet.
> - This is not an official OBS product and is not endorsed by the
>   OBS team.
>
> Short demo (60 s, real phone): [video URL]
> Download + source: [repo URL]
>
> I would love device reports: phone/tablet model, Android version,
> and a screenshot of the status line if something fails. What
> devices should I test next?

### 4.3 Developer version (r/androiddev)

> **Disclosure:** I built this. Looking for technical feedback, not
> downloads.
>
> I ported desktop OBS's engine (libobs 33.0.3) to Android — no
> rewrite of the scene graph, just the platform seams: a GLES3
> backend for libobs effects, Camera2 + AAudio capture with NV12
> rotation so portrait frames stay upright, MediaCodec H.264/HEVC +
> AAC feeding OBS's own MP4/RTMP outputs, and MediaProjection screen
> share behind Android's consent prompt.
>
> Current release: v0.4.0, Android 10+ (minSdk 29), arm64-v8a,
> GPL-2.0-or-later. Honest limits: capture is foreground-only, RTMP
> is unencrypted (`rtmp://` only). No Play Store listing yet — APK is
> on the GitHub release.
>
> Source + build notes: [repo URL]
>
> Questions for other Android devs: how do you handle encoder surface
> limits on tablets, and MediaProjection token renewal on Android 14?
> Concrete bug reports welcome in the repo issues.

### 4.4 Social version (Mastodon / X / Bluesky, with the demo)

> No PC spare? **OBS Studio for Phone** lets an Android phone record
> (MP4) and go live (RTMP) — camera, screen + mic, built on the real
> libobs engine. Free, open-source (GPL-2.0), Android 10+.
>
> Honest limits: foreground only · unencrypted RTMP · not on Play
> Store / iOS yet · indie project, not official OBS.
>
> 60-second demo 👇 [video URL] · Get it: [release URL]

### 4.5 Product Hunt Maker comment (first comment, pinned)

> Hi, I'm the developer — I made this in the open (GPL-2.0):
> **OBS Studio for Phone**.
>
> Why: OBS Studio is desktop-only, and plenty of people only have a
> phone — teachers, churches, small streamers — but still need to
> record a class or go live without borrowing a computer.
>
> What it does (v0.4.0, Android 10+, arm64): camera, screen and mic
> capture with a live OBS-style preview; **Record** writes MP4 files
> on the device; **Go live** streams RTMP to a server you choose
> (your stream key is never saved on the phone).
>
> Honest limits: it runs in the foreground only, RTMP is not
> encrypted yet, and it is not on the Play Store or iOS yet — the APK
> is on GitHub. It is an independent project, not an official OBS
> product.
>
> Feedback wanted: which phone/tablet models should I test next,
> and what breaks first for you? Trial reports with a screenshot of
> the in-app status line help the most. Thank you for trying it!

## 5. What NOT to do

- **No spam.** No mass DMs, no scraped email lists, no identical
  copy-paste into many communities/subreddits in one day, no dropping
  links into threads that did not ask for them.
- **No fake engagement.** No bought followers, stars, upvotes,
  comments or reviews; no extra/alt accounts pretending to be happy
  users (astroturfing); never ask for upvotes on Product Hunt or
  Reddit. These get posts removed and accounts banned — and they
  keep real bugs hidden.
- **Always disclose.** "I made this" in the first line of every post.
  Never pose as a neutral user recommending your own app.
- **No over-claiming.** Never say iOS, Play Store, `rtmps://`, or
  background streaming exists before it ships. Never say "official
  OBS app" or imply OBS Project endorsement.
- **No secrets in public.** Never post a real stream key, server
  address, or a recording of someone who did not consent to be filmed.
- **No launch-day-only behaviour.** Join communities days before
  posting, answer questions, and reply after posting. A link dropped
  into a community you never visit is spam, even if the app is free.
- **No vanity-chasing.** Do not delete critical comments, hide limits,
  or reply defensively. Log bugs as GitHub issues and report fixes —
  that record is what earns the next post's credibility.

## Sources checked

- Product claims and limits: `README.md`, `docs/PROJECT.md`,
  `docs/PRIVACY.md`, `docs/PLAYSTORE.md`, `CHANGELOG.md`.
- Product Hunt Launch Guide (help centre, Nov 2026): page fields and
  sizes, Maker comment, draft-vs-schedule, and the no-upvote-begging /
  no-paid-engagement / no-spam rules.
- F-Droid Inclusion Policy (f-droid.org): FLOSS licence, tracking ban,
  build reproducibility, app-ID/trademark rules, and the 6-months
  public-development rule with its exceptions.

---

## 6. Round 2 update — 2026-12-15

Round 2 changes the evidence, not the rules. The owner has now tested
on a real Redmi Pad SE tablet (named in the live `v0.4.0` release
notes), and the plain-words feedback from that device — above all
*"I want to SEE what is capturing, with timers, like OBS"* — is now
the strongest marketing material we have, because every fix below can
be pointed at on screen. Everything still claimed must stay inside:
**Android 10+, `arm64-v8a` engine builds; RTMP is unencrypted
(`rtmp://` only); capture is foreground-only** (leaving the app stops
it). No iOS, no Play Store listing, no `rtmps://`, no background
capture — never imply any of these exist.

### 6.1 Stories from our first real-device tester

How to use: one story per post or video segment. The tester is
anonymised (no name, no photo, no invented quote beyond the owner's
own words above); the device model is already public in the
`v0.4.0` release notes. Disclose "I made this" as always (§5) —
these stories are the maker's device reports, not a pretend user's
review. Wording is paraphrased plainly, as the tester put it.

**Story 1 — "Where's my camera? The screen is black."**
Surprise: first camera attempt gave a black preview — the worst
possible first impression, because a black screen looks broken even
when the cause is a camera-size mismatch. Asked for: never show
black; show *something* honest and say what state the camera is in.
Fixed in `v0.4.0`: the preview now stays on the test pattern until
the first real camera frame arrives, camera sizes come from the
`YUV_420_888` list the reader supports, failures show on the Camera
chip/status line, and **Restart camera** recovers instead of
sticking forever.
*Post line: "Our tester got a black screen. Now the preview holds
the test pattern until real frames arrive — and the chip tells you
why."*

**Story 2 — "I want to SEE what is capturing, with timers, like
OBS."** (the owner's own words — reuse verbatim, with permission,
in the demo video and posts)
Asked for, in plain words: visible proof of what is live, and
elapsed timers, exactly like desktop OBS. Fixed (`0.4.0-rc.2`,
carried into `v0.4.0`): Camera/Screen/Pattern chips with live dots
(green = capturing), per-source status lines, and pulsing REC/LIVE
badges with elapsed time on screen and on the buttons while active.
*Post line: "'I want to SEE what is capturing, with timers, like
OBS' — so we made the chips and timers the whole point of the
screen."*

**Story 3 — "A popup stopped my recording, and the tablet was too
big for the encoder."**
Surprise: permission/consent dialogs could kill a recording, and
tablet panels exceeded hardware-encoder limits, failing silently.
Fixed in `v0.4.0`: dialogs are exempt from the background stop, the
camera needs only the camera permission (mic optional), the surface
is re-pushed on return, the encoder canvas is capped at
1080p-class sizes (1920px), and failures now surface in the status
line (`ERR: …`) instead of hiding.
*Post line: "Real tablets break assumptions. Recording now survives
popups, and encoder errors show on screen instead of vanishing."*

**Story 4 — "Go live did nothing."**
Surprise: streaming could never connect — the `INTERNET` permission
was missing. Caught in review before real users hit it; fixed in
`v0.4.0`. The stream-key field now clears after going live and the
server field is labelled "unencrypted". Same honesty as always:
**RTMP stays unencrypted and foreground-only** — this fix makes the
documented feature reachable, it does not upgrade it.
*Post line: "'Go live did nothing' was true — a missing permission.
Fixed before launch, and the limits below are still the limits."*

Video use: Stories 2 and 1 pair naturally with §6.2 shots 3 and 4
(chip turns green, REC timer counts). Story 4 pairs with shot 6,
with the unencrypted label left in frame — never crop it out.

### 6.2 60-second demo — REVISED shot-list v2 (supersedes §2.5)

Shoot on the real tablet with Android's built-in screen recorder
plus a phone filming the tablet only where it helps (same framing
rule as §2.5: real taps, no mock-ups, no real stream key, no real
server address, nobody filmed without consent). Burn the caption
text in exactly as written. The required journey is: **install from
GitHub → permission → green Camera chip → REC timer counting →
playback → Go live timer.**

| Time | What to film | Caption text on screen |
|---|---|---|
| 0:00–0:08 | Tablet browser on the GitHub `v0.4.0` release; tap `obs-phone-0.4.0.apk`, allow installs, open **OBS Phone**. Freeze 1 s on the release title so `v0.4.0` is readable. | `1 · Get it free on GitHub — v0.4.0 · Android 10+, arm64` |
| 0:08–0:16 | App opens on the test pattern, chips dark. Tap through the Android camera/mic permission dialog(s); preview swaps from test pattern to the real camera. | `2 · Grant camera + mic — the preview goes live` |
| 0:16–0:24 | Hold on the preview: **Camera chip turns green**, status line names the live source. Point the tablet at something recognisable so the swap is obvious. | `Camera chip green = really capturing — like OBS` |
| 0:24–0:37 | Tap **Record**. Let the REC badge and button timer count (`00:01…00:08`) while speaking a test sentence; tap Stop. Keep the app in the foreground the whole time (foreground-only is visible, not hidden). | `3 · Tap Record — the timer proves it's running` |
| 0:37–0:46 | Gallery: open the newest MP4 in `Movies/recordings/`, play ~4 s with sound audible. | `Playback — a real file on this device` |
| 0:46–0:56 | Back in the app (still foreground): enter a **dummy/test** RTMP server (`rtmp://` label visible) and a fake key you then blur/crop — never a real key. Tap **Go live**; let the LIVE timer count for ~4 s, then stop. | `4 · Go live — RTMP, unencrypted · foreground only` |
| 0:56–1:00 | End card over the still-live preview with chips and timers in frame. | `Free + open source · Android 10+, arm64 · link below — limits in the description` |

Description (paste-ready): limits block from the top of this file,
install steps, "independent project, not official OBS", GitHub
release link, and this line: "Shot-list v2 — every shot is one real
device; the REC/LIVE timers you see are the app's own." Pin the
disclosure comment ("I made this; bug reports on GitHub please").
Freeze-frames from shots 3, 4 and 6 also fulfil checklist item 5
(screenshots) — export them at full resolution before cropping.

### 6.3 Weekly devlog — dashboard + announcement cadence

Cadence: **once a week, same day** (suggested: Fridays, 15 minutes).
Update `status.json`/`dashboard.html` first, then paste the template
below into a GitHub Discussion (or the channel you already use —
one place, linked everywhere; never the same text blasted into many
communities at once, §5). One-week-later launch post (checklist
item 19) is simply the first devlog, led by a §6.1 story.

```markdown
📣 OBS Studio for Phone — weekly devlog [YYYY-MM-DD] · I made this.

Shipped this week:
- [shipped: version/tag + one line]

Fixed from real-device reports:
- [fix] — reported on [device model]; see Story-style note in
  docs/MARKETING.md §6.1 if reused publicly.

Next up:
- [next, honest status: shipped / in progress / not yet]

Please test: [one specific ask — device model, Android version,
what to tap; a screenshot of the status line helps most.]

Honest limits: Android 10+, arm64 · foreground only ·
unencrypted RTMP (rtmp:// only) · not on Play Store / iOS yet ·
independent project, not an official OBS product.

Get it: [release URL] · Source: [repo URL]
```

Rules for every devlog: name the device a fix was verified on;
never paste a real stream key or server address; "next" items are
labelled honestly (a paused iOS build is "paused", not "coming
soon"); if a week ships nothing, say what was learned instead of
going silent.

### 6.4 Launch checklist — statuses updated at v0.4.0 (2026-12-15)

Verified against the live GitHub release and this repo on
2026-12-15. This supersedes the tick states in §3; §3's order and
estimates still apply to whatever remains.

- [x] 1. Release really says `v0.4.0` — live release `v0.4.0`
      ("capture, recording, streaming + black-preview fixes") with
      `obs-phone-0.4.0.apk` attached; notes state "Phase 2 confirmed
      working on a Redmi Pad SE (owner-tested)".
- [x] 2. Release notes polished — What's fixed / Also new / Install,
      with Android 10+ arm64 and unencrypted-RTMP limits inline;
      mirrors `CHANGELOG.md` `[0.4.0]`.
- [x] 3. Repo topics + README line — topics present (`android`,
      `camera`, `gles`, `libobs`, `livestream`, `mediaprojection`,
      `obs`, `obs-studio`, `rtmp`); README keeps "independent
      project, not an official OBS product". Caution: an `ios`
      topic also exists — iOS is not built; never claim it.
- [ ] 4. README GIF — not yet; §6.2 shots 2–5 are the source material.
- [ ] 5. Screenshots — not yet on the release (APK only); export
      freeze-frames during the v2 shoot (§6.2).
- [ ] 6. 60-second demo — not shot; use revised shot-list v2 (§6.2).
- [ ] 7. Video upload — pending item 6.
- [x] 8. Announcement texts drafted (§4) — fill `[device model]` →
      Redmi Pad SE and real URLs at posting time; recitals of
      "tested so far on" are now honest.
- [ ] 9–13. Read rules, ask mods, post, reply same day — unchanged,
      still to do, in order.
- [ ] 14–16, 20. Product Hunt draft/schedule, social post — not yet;
      draft only after the v2 video exists (§2.4 rules unchanged).
- [ ] 17–18. F-Droid prep/submission — not started; 6-months-public
      rule (§2.6) still applies, count honestly from first public
      release.
- [ ] 19. One-week-later update — now scheduled as the first weekly
      devlog (§6.3), led by a §6.1 story.

New Round 2 ticks: real-device testing is done and public (Redmi
Pad SE, `v0.4.0`); tester feedback themes are written up for reuse
(§6.1); the demo journey now starts at the GitHub install and ends
on the LIVE timer (§6.2); a weekly cadence exists so "no launch-day
burst then silence" (§5) has a concrete alternative (§6.3).
Success is still real device reports and fixed bugs — now with one
device's worth of proof already in hand.

---

## 7. Round 3 update — 2026-12-15

Small, safe, reversible actions only: GitHub topics applied and the
release-page polish gaps written down. Nothing was posted anywhere
public in this round.

### 7.1 GitHub topics applied (verified)

Command run by the marketing agent:

```sh
gh repo edit TECHNOCRAFT27/obs-studio-for-phone \
  --add-topic android,obs-studio,streaming,librtmp,rtmp,open-source,livestreaming,kotlin
```

Verified with `gh repo view --json repositoryTopics`: **15 topics**
now — `android`, `camera`, `gles`, `ios`, `libobs`, `livestream`,
`mediaprojection`, `obs`, `obs-studio`, `rtmp`, `kotlin`, `librtmp`,
`livestreaming`, `open-source`, `streaming`. Of the requested eight,
`android`, `obs-studio` and `rtmp` were already present; `streaming`,
`librtmp`, `open-source`, `livestreaming` and `kotlin` are new. This
is fully reversible (`gh repo edit … --remove-topic <name>`) and
changes no claims — topics are search tags, not features.

Caution carried over from §6.4: an `ios` topic is still present, but
iOS ships nothing today (Phase 3 paused, per the release notes).
Do not claim iOS in any post; removing the `ios` topic is a
one-line owner/manager decision left for later, not done here.

### 7.2 Release page polish — status at v0.4.0

Checked against the live `v0.4.0` release on 2026-12-15. Already
good (keep, do not rewrite):

- [x] Stable tag and title: `v0.4.0 — capture, recording, streaming
      + black-preview fixes` (no `-rc`), opening with "Phase 2
      confirmed working on a Redmi Pad SE (owner-tested)".
- [x] "What's fixed since rc.2" — missing `INTERNET` permission,
      black-preview fix, dialogs exempt from background-stop,
      1080p-class encoder cap, 16 KB alignment, stream-key field
      clearing after going live.
- [x] "Also new" — dashboard, plain-words guide, privacy/Play Store
      docs, and an honest "iOS paused" line.
- [x] Install steps in plain words (download APK, grant camera +
      mic, green **Camera** chip = capturing, MP4s to `Movies/`).
- [x] Limits inline where they matter: **Android 10+ arm64**
      (`armeabi-v7a` preview-only) and RTMP **unencrypted**
      (home/LAN use). APK asset attached: `obs-phone-0.4.0.apk`.

Missing / still to do (in priority order):

- [ ] **README GIF (checklist item 4)** — none in the README or the
      release assets (APK only). This is the single next asset;
      exact steps in §7.3.
- [ ] **Device screenshots (item 5)** — none on the release/README;
      the only repo image is the host `docs/images/phase-0-frame.png`.
      Freeze-frames from the §7.3 recording (preview live, REC timer)
      are the cheapest source — no separate shoot needed.
- [ ] **"Foreground only" is not stated in the release-notes body**
      (it is in the README and §1 of this plan). Add one line on the
      next release-notes edit: "Foreground only: leaving the app
      stops recording/streaming." Do not silently rewrite history —
      add it with the next version's notes.
- [ ] Demo-video link (items 6–7) — §6.2 shot-list v2 not shot yet;
      link from the release only once the video really exists.

### 7.3 The single next asset: 30-second screen recording of the REC timer

One asset, shot by the owner on the Redmi Pad SE in about
30 seconds of recording (plus ~2 minutes of prep), using only
Android's built-in screen recorder — no other app, no editing, no
posting. The point is proof, like the tester's request in §6.1
Story 2: **green Camera chip + REC timer visibly counting.**

Prep (before you press record):

1. Charge/away from chargers, lens clean, point the tablet camera
   at something recognisable (a room, a poster — a moving subject
   proves the preview is real, not the test pattern).
2. Swipe down once from the top and turn on **Do Not Disturb**, so
   no notification covers the preview mid-shot.
3. Open **OBS Phone**, grant camera/mic if asked, and wait until
   the preview swaps from the test pattern to your camera and the
   **Camera chip is green**. This is your starting frame — do not
   start the screen recording before the chip is green.
4. Put the screen-recorder tile within reach: swipe down twice
   from the top to open Quick Settings; if there is no
   **Screen recorder** tile, tap the pencil/edit icon and add it.

Recording (30 seconds, keep OBS Phone in the foreground the whole
time — capture is foreground-only, so do not leave the app):

5. Tap **Screen recorder**, then **Start recording**. On Xiaomi/
   HyperOS a short countdown may run — switch straight back to
   OBS Phone so the countdown is not in shot.
6. Seconds 0–5: hold still on the live preview. Green Camera chip
   and status line in frame.
7. Tap **Record**. Let the REC badge/button timer count for at
   least 8–10 seconds — speak one sentence or wave once so the
   timer visibly advances. Do not rush this; a counting timer is
   the entire asset.
8. Tap **Record** again to stop the in-app recording, hold 1 second
   on the preview, then stop the screen recorder (swipe down and
   tap **Stop**, or tap the recorder pill's stop button).

Check and send (do not post publicly yourself):

9. Open Gallery/Photos → your screen recording and play it back.
   Self-check: green chip visible? REC timer readable and counting
   (`00:01…`)? No notification, stream key or server address in
   frame anywhere? (This asset never touches **Go live**, so there
   should be none.)
10. If any check fails, delete and re-shoot — it takes 30 seconds.
    If it passes, send the recording file to the manager/dev as-is.
    Cropping to a <5 MB looping GIF for the README/release page is
    the dev side's job, not a phone step.

---

## 8. Round 4 update — 2026-12-15

Planner assignment: one filming session that is both the 60-second
demo (§6.2 v2) **and** the owner retest evidence for
`docs/ISSUES.md` items #1–#5 — every item there is currently
"Fixed in code — needs owner retest" (except #5, still open), so
nothing below may be published as "fixed on device" until the owner
actually films it passing. Send, per `docs/ISSUES.md` §How to
report: uncropped whole-screen screenshots at the marked moments,
orientation (portrait/landscape), buttons tapped in order, and
expected-vs-seen in your own words — alongside the screen recording.

### 8.1 Shot table — demo shots that double as retest evidence

Core public-demo sequence is shots 1–5, then 8. Shots 6–7 are
same-session retest inserts: film them always, include them in the
public cut **only if they pass on camera** (conditional captions).

| Shot | What owner films (exact screen state) | On-screen caption | Doubles as bug evidence for |
|---|---|---|---|
| 1 · 2s pattern (0:00–0:05) | Fresh open, permission already handled or before any prompt: full-screen test/colour pattern held for a full 2 seconds, chips dark, top line + ON PREVIEW tag in frame. Export a still at 2s. | `Pattern first — never black` | **#2** — pattern shows before any real frame (ISSUES #2 retest still) |
| 2 · Allow (0:05–0:15) | Start permission-off (removed in Settings → Apps → OBS Phone, per ISSUES #1 retest). Yellow message + red **Allow camera & mic** button held 2s → tap it → Android pop-up re-appears → tap **Allow** (mic pop-up too, if shown). Deny-first pass is even stronger evidence if time allows. | `No prompt? Tap Allow camera & mic — it asks again` | **#1** — re-ask + explanation, no dead end (ISSUES #1 retest) |
| 3 · Green chip + size (0:15–0:24) | Preview swaps pattern → real camera moving in frame. Hold 2s with the bottom Camera label readable in shot: chip green and size text (e.g. `1280×720`) legible. Export a still here (the ISSUES #2 "after 5s / does it say the size?" frame). | `Camera green + size = live preview` | **#2** — green sign + size shown; also completes **#1** (Allow → real camera) |
| 4 · REC timer at 5s (0:24–0:37) | Tap **Record** and keep filming until the on-screen timer reads ~5s — ideally through 10s (ISSUES #3 asks for stills at once + after 10s). REC badge/button counting, Stop button and the plain status line ("Recording… saved to Movies/recordings") all in frame. | `Record — timer counting at 5s` | **#3** — counting timer, visible Stop, started/saved status line (ISSUES #3 retest) |
| 5 · Gallery playback (0:37–0:46) | Tap Stop → status line switches to "Recording stopped — saved…" (hold 1s) → open Gallery → newest MP4 in `Movies/recordings/` → play 3–4s, picture + sound audible. | `Playback — saved on this device, plays in Gallery` | **#3** — stoppable and playable (plays-or-P0 test, ISSUES #3) |
| 6 · Screen share *(retest insert)* | Tap **Share screen** → Android consent → **Start now** → wait 5s: does the preview follow your own screen, and what does the ON PREVIEW tag say? Then switch to another app and back. Export a still after consent. | `Share screen — consent, then your screen on preview` *(only if it works on camera)* | **#4** — consent-aftermath preview + tag honesty (ISSUES #4 retest) |
| 7 · Rotation *(retest insert)* | With preview live, turn slowly portrait → landscape → upside-down → portrait, ~2s each way. Second pass while recording if the first pass is clean. Screenshot any black/stuck frame and the exact quarter-turn. | `Turn slowly — preview follows` *(only if no black frame; if black occurs, keep the clip as evidence, never as an ad)* | **#5** — full 360° turn, still open pending this film (ISSUES #5 retest) |
| 8 · Go live timer (0:46–1:00, demo close) | Dummy/test RTMP server + fake key (never a real key), `rtmp://` unencrypted label in frame → tap **Go live** → LIVE timer counts ~4s → stop. Keep the app foreground throughout. | `Go live — RTMP, unencrypted · foreground only` | Demo only — no ISSUES #1–#5 item; reuses #3's started/failed status-line pattern |

### 8.2 Draft release-page lines — "New in v0.4.1" (do not publish yet)

Publish gate: publish only after shots 1–5 pass on the owner's
film (and shots 6–7 wording only if they pass too). Until then the
honest status for every bullet is `docs/ISSUES.md`'s own words:
**fixed in code, needs owner retest**. No RTMPS claim appears
below, and none may be added until encrypted RTMP is proven on a
real device.

> ## New in v0.4.1
>
> - **Camera permission no longer dead-ends (#1):** if permission
>   is off, a large message and an **Allow camera & mic** button
>   explain and re-ask; **Restart camera** re-asks instead of
>   failing quietly.
> - **Pattern first, never black by design (#2, #4):** the preview
>   holds the test pattern until the first real camera/screen
>   frame arrives, camera attach retries on failure, and the green
>   Camera chip + size label show what is live.
> - **Recording tells you what happened (#3):** after **Record** /
>   **Go live** the status line says started, saved to
>   `Movies/recordings/`, stopped, or failed (`ERR: …`) — a failed
>   start is no longer silent.
> - **[Only if shot 6 passes on device] Screen share preview
>   (#4):** after consent, your screen appears on the preview
>   (pattern held honestly until the first screen frame).
> - **[Only if shot 7 passes on device] Rotation (#5):** preview
>   survives a full slow 360° turn.
>
> ### Known limits in v0.4.1 — still true, please read
>
> - Android 10+, arm64 engine builds (armeabi-v7a preview-only);
>   foreground only — leaving the app stops capture.
> - **RTMP is unencrypted (`rtmp://` only). Encrypted RTMP
>   (`rtmps://`) is not claimed in v0.4.1** — it will only be
>   announced once proven on a real device.
> - Small known items: Android "never ask again" still needs the
>   tablet Settings app (no in-app Settings button yet); the
>   camera size label is small; the Stop button text is small in
>   portrait; the screen-share tag may claim share before frames
>   arrive (#4 sub-item). Rotation stays "untested" until shot 7
>   passes.
> - Not on the Play Store, no iOS build yet. Independent project,
>   not an official OBS product.

---

## 9. Round 5 update — 2026-12-15

# DRAFT — DO NOT POST

Everything in §9.2–§9.4 is paste-ready **draft text only**. `v0.4.1`
is not released (latest live release is still `v0.4.0`, checked
2026-12-15). Nothing in this section may be posted until the
publish gates in §9.1 pass, and the RTMPS variant is chosen by
evidence, never by optimism.

Corrections this round makes to §8.2 (evidence in `docs/ISSUES.md`
as updated 2026-12-15, `docs/ROADMAP.md` sprint B, `docs/CONFIG.md`):

- **Green/size truth (#2):** the chip no longer turns green merely
  because the camera was told to start — green now means the camera
  session is live — but the size text is replaced by "camera live"
  once green, so size cannot be read while live, and a stalled
  camera can still hold green (no watchdog yet).
- **Rotation (#5):** as of the last committed check, *no dedicated
  rotation fix had landed since v0.4.0* (the new attach retry helps
  a failed attach after a turn). Uncommitted working-tree rotation
  work exists but is not device-proven. The rotation bullet below
  is therefore conditional text — delete it unless retest passes.
- **RTMPS:** the secure-streaming code is built (librtmp
  `CRYPTO=1` + `USE_MBEDTLS=1`, pinned mbedTLS 3.6.8 per
  `docs/CONFIG.md`) and the host/server half is proven, but the
  **device smoke test is still pending**. No public RTMPS claim
  exists until §9.1 Gate C passes in full.

### 9.1 Publish gates (internal — do not post this table)

- **Gate A — owner retest filmed (§8 shots 1–5):** #1 permission
  button re-asks after deny; #2 pattern at 2s, camera by 5s;
  #3 REC timer counting + status line, Stop works, Gallery
  playback picture+sound OK. Fail any item → fix first, keep draft.
- **Gate B — rotation filmed (§8 shot 7):** slow 360° turn, preview
  live and again while recording, no black/stuck frame. Pass →
  keep the rotation bullet. Fail → delete the bullet and keep the
  "rotation retest pending" limit line.
- **Gate C — RTMPS device smoke (chooses the variant):** on a real
  device with the v0.4.1 build — (1) good `rtmps://` test server
  (tester-supplied address/key, never published): LIVE for a full
  60s with timer counting, server-side recording plays back with
  picture+sound, plain `rtmp://` still works; **and** (2) negative
  control: bad/self-made certificate server is refused loudly with
  a clear certificate error and never shows LIVE/unlocked. Both
  halves pass → **Variant WITH-RTMPS** (§9.3). Anything less →
  **Variant WITHOUT** (§9.2, the default). Also confirm the
  release legal/pin checks (`docs/PLAYSTORE.md` §9) before
  uploading any RTMPS-enabled build.
- **Gate D — links filled:** replace `[release URL]`/`[repo URL]`,
  confirm the real tag says `v0.4.1` and the APK is attached.

### 9.2 GitHub release — Variant WITHOUT RTMPS (default until Gate C passes)

**Release title (paste exactly):**

```text
v0.4.1 — permission button, REC timers, pattern-first preview
```

**Release body (paste exactly, replacing the bracketed links):**

```markdown
## v0.4.1 — permission button, REC timers, pattern-first preview

Tested so far on a Redmi Pad SE (owner-tested). This update is
about not leaving you guessing: what the app asks for, what is
capturing, and whether Record actually started.

### What's fixed

- **Permission button (#1 fix):** if camera/mic permission is off,
  a large message and an **Allow camera & mic** button explain and
  re-ask — no more silent dead end. **Restart camera** re-asks too.
- **Pattern first, honest green (#2):** the preview holds the test
  pattern until the first real camera (or screen) frame arrives —
  never black by design — camera attach retries on failure, and
  the Camera chip turns green when the camera session is live.
- **Timers + plain status (#3):** REC/LIVE elapsed timers keep
  counting on screen, and after Record/Go live a plain line says
  started, saved to `Movies/recordings/`, stopped, or failed
  (`ERR: …`) — a failed start is no longer silent.
- **[KEEP ONLY IF GATE B PASSED — DELETE THIS BULLET OTHERWISE]
  Rotation fix verified:** a slow full turn (portrait → landscape
  → upside-down → portrait), live and while recording, keeps the
  preview upright with no black screen on the test tablet.

### Streaming in this release — no RTMPS claim yet

Secure-streaming (`rtmps://`) code is built into this build's
groundwork, but it is **not a claimed or supported feature of
v0.4.1**: it will only be announced after it passes an on-device
smoke test (60 seconds LIVE to a good locked server with playback
checked, and a bad-certificate server refused). Until then please
use plain `rtmp://` — **unencrypted**, for home/LAN/trusted servers.

### Install

Download the APK from this release, allow installs when Android
asks, open **OBS Phone**, and grant camera/mic. Green Camera chip
= camera session live. **Record** writes MP4s to `Movies/`;
**Go live** streams to the server URL/key you enter (the key is
never saved on the phone).

Requires Android 10+ (arm64 engine).

### Known limits — still true

- Foreground only: leaving the app stops recording/streaming.
- Green means "camera session live," not yet "first picture seen"
  (a stalled camera can hold green); the size text shows in the
  "opening…" line and is replaced while live.
- If Android says "never ask again," permission must be re-enabled
  in tablet Settings (no in-app Settings button yet). The Stop
  button text is still small in portrait.
- Not on the Play Store, no iOS build yet. Independent project,
  not an official OBS product.

### Please report

Device model + Android version + a whole-screen screenshot (not
cropped), the orientation, the buttons you tapped in order, and
expected vs seen. Get it: [release URL] · Source: [repo URL]
```

### 9.3 GitHub release — Variant WITH RTMPS (only if Gate C passes in full)

**Release title (paste exactly):**

```text
v0.4.1 — permission button, REC timers, pattern-first preview + proven RTMPS
```

**Release body (paste exactly, replacing the bracketed links):**

```markdown
## v0.4.1 — permission button, REC timers, pattern-first preview + proven RTMPS

Tested so far on a Redmi Pad SE (owner-tested), including the
secure-streaming smoke test described below. This update is about
not leaving you guessing: what the app asks for, what is capturing,
whether Record actually started — and now, locked live streaming
that has been proven on the device, not just in code.

### What's fixed

- **Permission button (#1 fix):** if camera/mic permission is off,
  a large message and an **Allow camera & mic** button explain and
  re-ask — no more silent dead end. **Restart camera** re-asks too.
- **Pattern first, honest green (#2):** the preview holds the test
  pattern until the first real camera (or screen) frame arrives —
  never black by design — camera attach retries on failure, and
  the Camera chip turns green when the camera session is live.
- **Timers + plain status (#3):** REC/LIVE elapsed timers keep
  counting on screen, and after Record/Go live a plain line says
  started, saved to `Movies/recordings/`, stopped, or failed
  (`ERR: …`) — a failed start is no longer silent.
- **[KEEP ONLY IF GATE B PASSED — DELETE THIS BULLET OTHERWISE]
  Rotation fix verified:** a slow full turn (portrait → landscape
  → upside-down → portrait), live and while recording, keeps the
  preview upright with no black screen on the test tablet.

### Secure streaming is now a claimed feature — device-proven

- **Encrypted RTMP (`rtmps://`) works on device:** enter an
  `rtmps://` server address and the connection is TLS-encrypted
  with the server certificate verified (mbedTLS). Proven on the
  test tablet: 60 seconds LIVE with the timer counting, the
  server-side recording played back with picture + sound, and a
  bad-certificate test server was refused loudly — it never went
  live unlocked.
- Plain `rtmp://` still works exactly as before and **remains
  unencrypted** — use it only on home/LAN/trusted networks. For
  `rtmps://`, use a server with a certificate your tablet trusts;
  self-signed certificates are refused unless their CA is trusted.

### Install

Download the APK from this release, allow installs when Android
asks, open **OBS Phone**, and grant camera/mic. Green Camera chip
= camera session live. **Record** writes MP4s to `Movies/`;
**Go live** streams to the server URL/key you enter (the key is
never saved on the phone).

Requires Android 10+ (arm64 engine).

### Known limits — still true

- Foreground only: leaving the app stops recording/streaming.
- Green means "camera session live," not yet "first picture seen"
  (a stalled camera can hold green); the size text shows in the
  "opening…" line and is replaced while live.
- If Android says "never ask again," permission must be re-enabled
  in tablet Settings (no in-app Settings button yet). The Stop
  button text is still small in portrait.
- Not on the Play Store, no iOS build yet. Independent project,
  not an official OBS product.

### Please report

Device model + Android version + a whole-screen screenshot (not
cropped), the orientation, the buttons you tapped in order, and
expected vs seen. **Never screenshot or paste a real stream key.**
Get it: [release URL] · Source: [repo URL]
```

### 9.4 Short forum version (default: WITHOUT RTMPS)

> **Disclosure:** I made this. Mods, please remove this if it does
> not belong here — happy to move it to the right thread.
>
> **OBS Studio for Phone v0.4.1** (free, open-source GPL-2.0,
> built on the real libobs engine; Android 10+, arm64):
>
> - No more permission dead-end: an **Allow camera & mic** button
>   re-asks with an explanation, and **Restart camera** re-asks too.
> - Preview holds the test pattern until real frames arrive (never
>   black by design); green Camera chip = session live; REC/LIVE
>   timers and a plain started/saved/failed status line.
> - **[Keep only if Gate B passed:]** rotation verified through a
>   full slow 360° turn, live and while recording.
> - Streaming: plain `rtmp://` only in this announcement —
>   unencrypted, foreground only. (Encrypted `rtmps://` code is
>   built but we are not claiming it until the on-device smoke
>   test passes; a follow-up post will say so plainly if it does.)
> - Not on the Play Store, no iOS yet; independent project, not an
>   official OBS product. Tested so far on a Redmi Pad SE.
>
> Download: [release URL] · Source: [repo URL]
> Tested it? A whole-screen screenshot with device model + Android
> version helps most — thank you!

**Forum WITH-RTMPS swap (only if Gate C passes — replace the
Streaming bullet above with this one bullet):**

> - Streaming: plain `rtmp://` (unencrypted) **and** encrypted
>   `rtmps://` with certificate verification — both device-proven
>   on the test tablet (60s LIVE + playback checked; bad
>   certificate refused, never live unlocked). Foreground only.

---

## 10. Round 6 — 2026-12-15 — FINAL copy blocks (launch day)

Compressed from §9 only — no new claims. Each block is paste-ready
exactly as written **once its gate passes** (§9.1). If Gate B
(rotation filmed clean) fails, delete the one rotation bullet in
Blocks 1–2 (and the rotation clause in Block 3) before pasting,
per §9.1; if Gate C fails or is still pending, Block 1 is the only
release variant to use.

### Block 1 — GitHub release, WITHOUT RTMPS (default)

**Unlocks when:** Gates A + B + D pass (§9.1) and Gate C has not
passed in full. Replace `[release URL]` / `[repo URL]` (Gate D).

```text
Title: v0.4.1 — permission button, REC timers, pattern-first preview

## v0.4.1 — permission button, REC timers, pattern-first preview

Tested so far on a Redmi Pad SE (owner-tested): no more guessing
what the app asks for, what is capturing, or whether Record started.

### What's fixed

- **Permission button:** if camera/mic permission is off, a large
  message and **Allow camera & mic** explain and re-ask; **Restart
  camera** re-asks too — no silent dead end.
- **Pattern first, honest green:** preview holds the test pattern
  until the first real camera/screen frame (never black by
  design), attach retries on failure, green chip = session live.
- **Timers + plain status:** REC/LIVE timers keep counting;
  after Record/Go live a plain line says started, saved to
  `Movies/recordings/`, stopped, or failed (`ERR: …`).
- **Rotation fix verified:** a slow full 360° turn, live and
  while recording, keeps the preview upright, no black screen.

### Streaming — no RTMPS claim yet

Secure-streaming (`rtmps://`) code is built in, but it is **not a
claimed/supported v0.4.1 feature** until it passes the on-device
smoke test. Use plain `rtmp://` — **unencrypted**, home/LAN/trusted
servers only. Foreground only.

### Install / limits

Download the APK here, allow installs, open **OBS Phone**, grant
camera/mic. **Record** → MP4 in `Movies/`; **Go live** → your
server/key (key never saved). Android 10+, arm64. Green means
"session live" (size text is replaced while live; a stalled camera
can hold green). "Never ask again" needs tablet Settings (no
in-app Settings button yet); Stop text is small in portrait.
Not on Play Store, no iOS yet; independent, not official OBS.

Please report: device + Android version + whole-screen screenshot,
orientation, buttons tapped, expected vs seen.
Get it: [release URL] · Source: [repo URL]
```

### Block 2 — GitHub release body, WITH RTMPS proven

**Unlocks when:** Gates A + B + C + D all pass (§9.1) — Gate C =
60s good-server LIVE with playback checked and plain `rtmp://`
still working, **and** bad-certificate server refused loudly,
never LIVE unlocked (plus §9.1 legal/pin checks). Title: use the
§9.3 title. Replace `[release URL]` / `[repo URL]`.

```text
## v0.4.1 — permission button, REC timers, pattern-first preview + proven RTMPS

Tested so far on a Redmi Pad SE (owner-tested), including the
secure-streaming smoke test below.

### What's fixed

- **Permission button:** if camera/mic permission is off, a large
  message and **Allow camera & mic** explain and re-ask; **Restart
  camera** re-asks too — no silent dead end.
- **Pattern first, honest green:** preview holds the test pattern
  until the first real camera/screen frame (never black by
  design), attach retries on failure, green chip = session live.
- **Timers + plain status:** REC/LIVE timers keep counting;
  after Record/Go live a plain line says started, saved to
  `Movies/recordings/`, stopped, or failed (`ERR: …`).
- **Rotation fix verified:** a slow full 360° turn, live and
  while recording, keeps the preview upright, no black screen.

### Secure streaming — now device-proven

- **Encrypted RTMP (`rtmps://`) works on device:** TLS-encrypted
  with server certificate verified (mbedTLS). Proven on the test
  tablet: 60s LIVE, timer counting, server playback picture +
  sound checked, bad-certificate server refused loudly — never
  live unlocked.
- Plain `rtmp://` still works and **remains unencrypted** (home/
  LAN/trusted only). Use a trusted certificate for `rtmps://`;
  self-signed certs are refused unless their CA is trusted.

### Install / limits

Download the APK here, allow installs, open **OBS Phone**, grant
camera/mic. **Record** → MP4 in `Movies/`; **Go live** → your
server/key (key never saved). Android 10+, arm64, foreground
only. Green means "session live" (size text is replaced while
live; a stalled camera can hold green). "Never ask again" needs
tablet Settings (no in-app Settings button yet); Stop text is
small in portrait. Not on Play Store, no iOS yet; independent,
not official OBS.

Please report: device + Android version + whole-screen screenshot,
orientation, buttons tapped, expected vs seen. Never screenshot
or paste a real stream key.
Get it: [release URL] · Source: [repo URL]
```

### Block 3 — Forum post (one paragraph, WITHOUT RTMPS)

**Unlocks when:** Gates A + B + D pass (§9.1) and the community's
rules/mods allow it (§9.4). Gate C passing does not change this
block — add no RTMPS wording here.

```text
Disclosure: I made this — OBS Studio for Phone v0.4.1 (free, open-source GPL-2.0, built on libobs; Android 10+, arm64; tested so far on a Redmi Pad SE) now re-asks for camera/mic permission with a clear Allow button instead of dead-ending, holds the test pattern until real frames arrive with a green session-live chip and counting REC/LIVE timers plus a plain started/saved/failed status line, and keeps the preview upright through a verified full 360° rotation; streaming in this post is plain rtmp:// only — unencrypted and foreground-only, with encrypted rtmps:// built but not claimed until its on-device smoke test passes — not on the Play Store, no iOS yet, independent and not an official OBS product (mods, please remove or move this if it doesn't belong here); download: [release URL] · source: [repo URL] — bug reports with device model, Android version, orientation, buttons tapped, and a whole-screen screenshot help most, thank you!
```

---

## 11. Round 7 — 2026-12-15 — Launch-day execution checklist

Numbered runbook for `v0.4.1` launch: **film shots → verify
gates → pick Block 1 vs 2 → paste GitHub → wait 3 days → forum
post → devlog**. Every step names who does it, the gate condition
that allows the next step, and the exact paste source. Hard rules
throughout (never edited out): Android 10+, arm64; foreground
only; `rtmp://` unencrypted unless Block 2 was unlocked by Gate C;
independent project, not an official OBS product. If a gate
fails, stop at that step, fix, and re-film/re-test — do not paste
around a failed gate.

### Day 0 — film, verify, pick variant, paste GitHub

1. **09:00 — Film the retest shots. Who:** owner. **Gate
   condition:** §8.1 exact screen states, in order — shot 1
   pattern held 2s (still exported), shot 2 permission-off →
   **Allow camera & mic** → Android pop-up → Allow, shot 3 green
   chip with session-live label, shot 4 REC timer filmed to ~5s
   (through 10s) with status line, shot 5 Stop → Gallery playback
   with sound; plus shot 6 screen-share and shot 7 slow 360°
   rotation inserts. Whole-screen stills, orientation noted.
   **Paste source:** — none (§8.1 shoot table is the instruction).
2. **10:00 — Send evidence. Who:** owner → manager/dev. **Gate
   condition:** footage + stills + buttons tapped in order +
   expected-vs-seen, per `docs/ISSUES.md` "How to report". No
   real stream key/server address in any frame. **Paste source:**
   — none.
3. **11:00 — Verify Gate A. Who:** agent/dev checks the film
   against ISSUES #1–#3; owner confirms. **Gate condition:** A
   passes only if the re-ask works after deny, pattern→camera
   happens, REC timer counts with plain status, Stop works, and
   playback has picture+sound. Fail → fix and return to step 1.
   **Paste source:** — none (unlocks §10 Blocks 1–3).
4. **12:00 — Verify Gate B (rotation). Who:** owner filmed it
   (step 1), agent/dev judges. **Gate condition:** B passes only
   if the slow 360° turn stays upright with no black/stuck frame,
   live and while recording. Pass → rotation lines stay in the
   blocks; fail → delete the rotation bullet/clause from the
   chosen block (§10 header) before any paste. **Paste source:**
   — none (decides rotation lines inside §10 Blocks 1, 2, 3).
5. **13:00 — Run Gate C (RTMPS device smoke). Who:** tester/agent
   supplies test server addresses, owner taps Go live and counts.
   **Gate condition:** C passes only in full — good `rtmps://`
   server LIVE 60s with timer counting + server playback
   picture+sound + plain `rtmp://` still works, **and** bad-cert
   server refused loudly, never LIVE unlocked (§9.1 Gate C).
   **Paste source:** — none (chooses Block 1 vs Block 2 next).
6. **14:00 — Pick the variant and record the decision. Who:**
   manager/agent, owner informed. **Gate condition:** C passed
   in full → Block 2; anything less (pending, partial, failed)
   → Block 1 default. Never mix the two. **Paste source:**
   §10 Block 2 if C passed, otherwise §10 Block 1.
7. **14:30 — Fill Gate D. Who:** agent/dev prepares, manager
   checks. **Gate condition:** real `v0.4.1` tag, APK asset
   attached, `[release URL]`/`[repo URL]` filled, title matches
   the chosen block, and (Block 2 only) legal/pin checks in
   §9.1 Gate C done. **Paste source:** §10 Block 1 (title+body)
   or §10 Block 2 body + §9.3 title.
8. **15:00 — Paste the GitHub release. Who:** dev/manager agent
   (owner approves before publish). **Gate condition:** steps
   3–7 green for the chosen variant. **Paste source:** §10
   Block 1 (title+body) or §10 Block 2 (body, §9.3 title).
9. **16:00 — Verify the live page verbatim. Who:** agent.
   **Gate condition:** live title/body match the chosen §10
   block word-for-word (minus filled links), limits visible,
   no rotation claim if Gate B failed, no RTMPS claim on a
   Block 1 release, no real key/server anywhere. Fix by new
   release/edit with a dated note — never silently. **Paste
   source:** §10 Block 1 or Block 2 (re-paste that block only).

### Day 1 — monitor (the 3-day wait starts; no forum post yet)

10. **09:00 — First replies sweep. Who:** agent + owner.
    **Gate condition:** every comment/issue answered same day,
    bugs logged as GitHub issues, and no reply claims anything
    beyond the shipped block's variant. **Paste source:** — none
    (facts only from the §10 block shipped in step 8).
11. **10:00 — Prepare the forum step. Who:** agent drafts, owner
    sends. **Gate condition:** target community's rules read and
    modmail/permission obtained for a self-made-tools post
    (§9.4); without it, step 13 does not happen. **Paste
    source:** — none yet (prepares §10 Block 3; do not paste it).
12. **Day 1 → Day 3 — Wait and watch. Who:** owner + agent,
    daily. **Gate condition:** three full days elapsed since the
    step-8 paste timestamp; collect device reports meanwhile.
    No forum post, no silent variant switch (if Gate C passes
    late, it is announced later — the shipped Block 1 release
    is not rewritten to claim RTMPS). **Paste source:** — none.

### Day 3 — forum post (after the wait)

13. **10:00 — Paste the forum post. Who:** owner (agent supplies
    the exact text). **Gate condition:** steps 3, 4 (rotation
    clause deleted if B failed), 11 and 12 all green. **Paste
    source:** §10 Block 3 (one paragraph, WITHOUT RTMPS — add no
    RTMPS wording even if Gate C later passes).
14. **Rest of Day 3 — Reply same day. Who:** owner + agent.
    **Gate condition:** every comment answered, bugs logged,
    expected-vs-seen recorded; no new claims beyond Block 3.
    **Paste source:** — none.

### Day 7 — devlog and follow-through

15. **10:00 — Publish the weekly devlog. Who:** agent prepares,
    owner pastes/sends (GitHub Discussion, §6.3 cadence).
    **Gate condition:** shipped/fixed/next match what the film
    proved — RTMPS wording must match the variant actually
    shipped in step 8 (Block 1 shipped = RTMPS still unclaimed,
    however Gate C later turns out). **Paste source:** §6.3
    devlog template filled from Day 0–7 evidence (not a §10
    block).
16. **11:00 — Close the loop. Who:** agent + owner. **Gate
    condition:** Day 0 freeze-frames/GIF (§7.2) added to
    README/release area; every still-open item (#4 screen-share
    tag, #5 if Gate B failed, Gate C if pending) has a dated
    next test in `docs/ISSUES.md`. **Paste source:** — none
    (§7.2/§8.1 follow-through).

---

## 12. Round 8 — 2026-12-15 — Launch-week comment replies

Paste-ready replies for the §11 launch week (Day 0–7). Reply the
same day (§5, §11 steps 10/14), keep every limit in the reply that
the question touches, and never promise a fix date or a feature
date. On your own launch thread the "I made this" disclosure is
already in the post; anywhere else, lead with it (§5). **Never
ask for a stream key** — if a screenshot might show one, tell the
person to cover it first.

### Reply 1 — "It works!" / install help

**Use when:** someone confirms it runs, or is stuck installing.
Gate: none — install facts only, from §10 Blocks 1–2.

```text
Thank you for trying it — really glad it works for you! If install
stalls for anyone else: download the APK from the release
[release URL], allow installs when Android asks, open OBS Phone,
grant camera/mic (the red Allow camera & mic button re-asks if you
denied it) — a green Camera chip means the session is live, and
Record saves MP4s to Movies/. Android 10+, arm64, foreground only.
Stuck anyway? Tell me your device model + Android version and I'll
help — a whole-screen screenshot is perfect.
```

### Reply 2 — "iPhone when?"

**Use when:** someone asks for iOS. Gate: none. Honest answer
only — no iOS build exists today, so no date is promised.

```text
Short answer: I can't give you an honest date yet. There's no
iPhone/iOS build today and nothing on the App Store — this is
Android-first (Android 10+, arm64), and the iOS sources in the
repo aren't built into a usable app yet (no Mac/Apple tooling
available), so I'd rather say "not yet" than promise a month and
miss it. If you also have an Android phone/tablet, I'd love a
test report there — and bug reports/followers on GitHub keep the
Android build getting better meanwhile. Thank you for asking!
```

### Reply 3 — "Is streaming secure / RTMPS?"

**Unlocks ONLY when:** §10 Block 2 shipped (Gate C passed in
full, §9.1). If Block 1 shipped, do not use this template — use
the one-line fallback under it instead.

```text
Yes — for rtmps:// addresses, in this release. The connection is
TLS-encrypted and the server certificate is verified (mbedTLS),
and that was proven on a real tablet: 60 seconds LIVE, playback
checked, and a bad-certificate server was refused loudly — it
never went live unlocked. Two limits: plain rtmp:// still works
and is unencrypted, so prefer rtmps:// with a certificate your
device trusts (self-signed certs are refused unless their CA is
trusted); and capture is foreground-only. Please never share
your stream key in screenshots or comments.
```

Fallback line (Block 1 shipped — paste this instead):

```text
Not a claimed feature yet: encrypted rtmps:// code is built in,
but we won't announce it until it passes the on-device smoke
test (60s good-server LIVE + playback, bad certificate refused).
For now plain rtmp:// only — unencrypted, foreground-only, home/
LAN/trusted servers. I'll post plainly here if that changes.
```

### Reply 4 — Bug report: chip detail + logcat ask

**Use when:** someone reports something broken. Format follows
`docs/INSTRUCTIONS.md`: copy-the-line, fill-the-blanks, against a
whole-screen screenshot (top line, ON PREVIEW tag, bottom
Camera/Screen/Pattern labels). Logcat is a bonus, never a barrier.

```text
Thank you — sorry it misbehaved, and sorry for the questions, this
detail is what lets me actually fix it. Please copy/fill this in
(across two short replies is fine):

Device + Android version: …
Whole-screen screenshot attached (not cropped — top line, ON
PREVIEW tag, bottom Camera/Screen/Pattern labels; cover any
stream key first): …
Camera chip: green/grey + text I saw: … · size shown: yes/no (…)
· after Restart camera: back yes/no
Buttons tapped, in order: … · portrait or landscape: …
Status/ERR line text: …
I expected: … — I saw: …

If you're comfortable with it, an adb logcat -d capture attached
helps too (please remove any stream key/server address from it
first) — but the screenshot + chip text above is enough to start.
I'll log this as a GitHub issue and update the thread when there's
a fix to test. Thank you!
```

---

## 13. Round 9 — 2026-12-15 — Release-page screenshot captions + alt texts

Exact paste-under-image text for the GitHub release page, one pair
per §8 shot (1–6 below = §8 shots 1–6). Upload each screenshot to
the release, replace `[image URL]`, and paste the block verbatim
under its image. Keep screenshots whole-screen and uncropped
(top line, ON PREVIEW tag, bottom Camera/Screen/Pattern labels —
§8 intro), so every alt text matches what is actually visible.

**Owner filming needed: YES for all six** — every shot must come
from the owner's real device in the exact §8 screen state; none
may be mocked, staged, or taken from another build. Shot 3
follows the corrected truth in §9 (size shows in the "opening…"
line, then is replaced by "camera live" once green), which
supersedes §8 shot 3's "green + size legible while live" wording.

### Shot 1 — 2s pattern

Owner filming: **yes** — fresh open, hold the test pattern a full
2s, export the 2s still (§8 shot 1).

```text
![OBS Phone showing the full-screen colour-bar test pattern on open, capture chips not yet live]([image URL])
*Open: test pattern first — never black by design.*
```

### Shot 2 — Allow tap

Owner filming: **yes** — permission off first (Settings → Apps →
OBS Phone, §8 shot 2), still of the yellow message + red button
held before the tap.

```text
![Yellow permission message with a red Allow camera & mic button in OBS Phone]([image URL])
*Denied or never asked? Allow camera & mic re-asks — no dead end.*
```

### Shot 3 — Green chip + size

Owner filming: **yes** — two frames to the devs: the "opening…"
line with the size (e.g. `1280x720`) and the green "camera live"
still for release (§8 shot 3, §9 corrected truth). Publish the
green still with this alt text.

```text
![Real camera preview with the Camera chip green and its label reading camera live; the capture size was shown in the opening line just before]([image URL])
*Green = camera session live (size shows in the opening line, then reads “camera live”).*
```

### Shot 4 — REC timer

Owner filming: **yes** — still exported as the REC timer reaches
~5s, status line and Stop visible (§8 shot 4).

```text
![Red REC timer counting on screen with the Recording status line and Stop button visible]([image URL])
*Tap Record — the timer counts while it saves to Movies/recordings.*
```

### Shot 5 — Gallery playback

Owner filming: **yes** — newest MP4 from Stop → Gallery, playing
with picture and sound checked on the device (§8 shot 5). A still
proves the file opens; the sound check is the owner's filmed
word, so no sound claim is made in the alt text.

```text
![The saved MP4 playing back in the phone Gallery]([image URL])
*Stop, then play it back — a real file saved on this device.*
```

### Shot 6 — Screen share (conditional)

Owner filming: **yes, and publish only if it passes on camera**
(§8 shot 6): consent → **Start now** → preview actually follows
the tablet's own screen, tag visible. If the pattern is still
showing under a screen-share tag, do not publish this shot —
send it to the devs privately as bug evidence instead.

```text
![Preview following the tablet's own screen after Share screen consent, with the ON PREVIEW screen-share tag visible]([image URL])
*Share screen: consent first, then your screen on the preview.*
```

---

## 14. Round 10 — 2026-12-15 — Pinned first comment (GitHub release)

**Gate:** post only at release publication — pin this comment
immediately after the chosen §10 Block 1/2 release goes live
(§11 Day 0, steps 8–9). Do not post it early, and do not edit the
streaming line afterwards: if Gate C passed and Block 2 shipped,
swap the "unencrypted RTMP only" limit below for §10 Block 2's
streaming wording *before* pasting, never after.

```text
Hi, I'm the maker — pinned comment with the basics, limits, and how to report bugs so I can actually fix them.

What this is: OBS Studio for Phone — a free, open-source (GPL-2.0) Android app built on the real libobs engine (an independent project, not an official OBS product). Camera, screen and mic capture with an OBS-style live preview; Record saves MP4 files on the device; Go live streams RTMP to a server address/key you enter yourself (the stream key is never saved on the phone).

Install in 3 steps:
1. Download the newest APK from this release and allow installs when Android asks.
2. Open OBS Phone and grant camera/mic (if you denied it, the red Allow camera & mic button re-asks — no dead end).
3. You're in: a green Camera chip means the camera session is live — tap Record for an MP4 in Movies/, or Go live with your own RTMP server.

Current limits — please read before trying:
- Android 10+, arm64 engine builds.
- Streaming is RTMP unencrypted (rtmp:// only) — home/LAN/trusted servers, please.
- Foreground only: leaving the app stops recording/streaming.
- iPhone paused: no iOS build or App Store version yet; not on the Play Store yet either.

How to report a bug (this detail is what lets me fix it):
Device + Android version: …
Whole-screen screenshot attached (not cropped — top line, ON PREVIEW tag, bottom Camera/Screen/Pattern labels; cover any stream key first): …
Camera chip: green/grey + text I saw: … · size shown: yes/no (…) · after Restart camera: back yes/no
Buttons tapped, in order: … · portrait or landscape: …
Status/ERR line text: …
I expected: … — I saw: …

An adb logcat -d capture attached helps too if you're comfortable (remove any stream key/server address first) — but the screenshot + chip detail above is enough to start. I'll log it as an issue and update this thread when there's a fix to test. Thank you for trying it!

Project status dashboard (dashboard.html in the repo — open it locally): https://github.com/TECHNOCRAFT27/obs-studio-for-phone/blob/main/dashboard.html
Owner testing instructions (the exact Tell-me format above): https://github.com/TECHNOCRAFT27/obs-studio-for-phone/blob/main/docs/INSTRUCTIONS.md
```

---

## 15. Round 11 — 2026-12-15 — First-touch replies (ship moment)

For the first hours/days after `v0.4.1` ships (§11 Day 0–3).
Short, honest, no new claims beyond §10/§12. An RTMPS sentence
appears only where §10 Block 2 was the shipped variant (Gate C
passed, §9.1) — otherwise never add one.

### Reply 1 — GitHub release: replying to the first tester

**Gate:** chosen §10 release is live (§11 steps 8–9) and this is
a reply to a real first tester comment — never a drafted
testimonial. Works whether the report is praise or a bug.

```text
Thank you for being first to report back on v0.4.1 — whether it
just worked or hit a snag, your report is genuinely useful. If
you have 30 seconds, this format helps the next person most:
device + Android version: … · Camera chip: green/grey + text I
saw: … · size shown: yes/no (…) · after Restart camera: back
yes/no · buttons tapped in order + portrait/landscape: … ·
status/ERR line: … (whole-screen screenshot attached is perfect
— cover any stream key first). I'll log anything broken as an
issue and update this thread when there's a fix to test — no
ETA promised, just plotted honestly. Thank you!
```

### Reply 2 — Forum: bump / elevator reply

**Gate:** §11 steps 11–13 (rules/mods ok, 3-day wait elapsed,
§10 Block 3 as shipped). Keep the rotation clause only if the
shipped Block 3 includes it (Gate B passed). Add the optional
RTMPS sentence only if Block 2 shipped.

```text
Bumping my own thread with news (I made this): OBS Studio for
Phone v0.4.1 is out — the free, open-source Android app built on
libobs that records MP4 and streams live from a phone/tablet, no
PC needed. This update adds a permission button that actually
re-asks, pattern-first preview with honest green/session-live
chips, counting REC/LIVE timers with a plain started/saved/
failed status line, and a verified full-turn rotation fix.
Honest limits unchanged: Android 10+, arm64; foreground only;
streaming is plain rtmp:// — unencrypted (home/LAN/trusted
servers). No Play Store/iOS yet, independent, not official OBS.
Release (with 3-step install + screenshot walkthrough):
[release URL] — device reports welcome (model + Android version
+ whole-screen screenshot help most). Thank you!
```

Optional sentence — add **only if Block 2 shipped** (insert
before "Release (with…"):

```text
Update since the OP: encrypted rtmps:// is now a claimed,
device-proven feature (60s LIVE + playback checked; bad
certificate refused, never live unlocked) — plain rtmp://
remains unencrypted.
```

### Reply 3 — "When iPhone?"

**Gate:** none beyond the release being live. Same honest answer
as §12 Reply 2, in first-touch length: no build, no date.

```text
Thanks for asking — honest answer: no iPhone version today, and
I can't promise a date. There's no iOS build or App Store release
yet (iOS is paused; the sources in the repo aren't a usable app
and there's no Mac/Apple tooling here), so "Android-first" is the
true status. If you have any Android 10+ arm64 phone/tablet, a
test report on the GitHub release would really help — and I'll
only announce iOS plainly if/when a real build exists to test.
Thank you!
```

---

## 16. Round 12 — 2026-12-15 — First-tester DM welcome sequence

Three short one-to-one DMs the Coordinator/owner can send a new
tester, in order. **Gate for the whole sequence:** send only to
someone who volunteered/agreed to test (never cold-mass-DM,
§5), only once the exact build being tested is actually
available at the link sent, and replace the bracketed voice line
with the real sender role. Retest script throughout:
`docs/INSTRUCTIONS.md` (INSTRUCTIONS tasks 1–8; task 9 RTMPS only
when the Coordinator says that test build is ready).

### DM 1 — Welcome + install (send before testing starts)

```text
Hi [name] — thanks so much for volunteering to test OBS Studio
for Phone! I'm [the maker / the testing coordinator] for the
project. When you're ready (about 15 minutes, stop anytime):
1) download the APK here: [release/test-build URL] and allow
installs when Android asks; 2) open OBS Phone; 3) grant
camera/mic if asked — the red Allow camera & mic button re-asks
if you deny it. The full step-by-step script is here:
https://github.com/TECHNOCRAFT27/obs-studio-for-phone/blob/main/docs/INSTRUCTIONS.md
Honest limits up front: Android 10+, arm64; foreground only;
streaming is plain rtmp:// (unencrypted) to your own server.
No rush — just tell me when you're installed and I'll check in.
```

### DM 2 — During-test check-in (send once, after they start)

**Gate:** tester has confirmed install/open, or a reasonable
interval has passed — one nudge only, no chasing. Include the
task-9 sentence only if the Coordinator has said the RTMPS test
build is ready for this tester.

```text
Quick check-in — how's it going so far? The two most useful
moments in the script are: screenshots at ~2s and ~5s after
opening (pattern first, then your real camera?), and the Camera
chip after Restart camera. Copying the one Tell-me line for
your step helps most, e.g.:
Camera chip: green/grey + text I saw: … · size shown: yes/no (…)
· after Restart camera: back yes/no
Whole-screen screenshots are perfect (top line, ON PREVIEW tag,
bottom labels) — just cover any stream key first, and Go live
tests are private/local server only, please. Stuck anywhere?
Tell me the exact text you see and we'll sort it together.
[Only if RTMPS test build ready for them: Whenever you're
ready, tasks 9a–9b (good/bad RTMPS server) are in the same
INSTRUCTIONS script — good server first, key always hidden.]
```

### DM 3 — Thanks + next steps (send when results arrive, or they stop)

**Gate:** tester has sent results back, or tells you they are
stopping — either way this is the closing message; no guilt, no
promised rewards or dates.

```text
Thank you — really, this is exactly the help the project needs.
I'll log what you found as a GitHub issue with your device/
Android version and update this thread when there's a fix (or a
new build) to try; I won't promise a date I can't keep. If
anything above is missing, screenshots + the chip/status-line
text you saw are the most useful additions — and please never
send a stream key. Stopping here is completely fine too, and
thanks again either way. Full script + status for reference:
https://github.com/TECHNOCRAFT27/obs-studio-for-phone/blob/main/docs/INSTRUCTIONS.md
— talk soon!
```

---

## 17. Round 13 — 2026-12-15 — Day-3 forum bump (gated)

**Gate for Variant A:** the Day-0 forum post is live, the
community's bump rules/mods allow it (§11 step 11), at least one
**real** reply/tester report exists to reference, and the bracketed
fix line can be filled with something true. No invented fix, no
invented replies, downloads or praise. Naming a tester/device
only with their OK — otherwise just "a tester". If there is no
real new information by Day 3, do not bump for noise: use
Variant B once, then stop.

### Variant A — bump with new info (one real fix/improvement)

Fill the bracket with the single truest update since launch —
choose one clause and delete the other: `fixed in [build/commit
– retest welcome]` only if actually shipped, or `logged as issue
[#…] with a fix being worked on` if not. Add an RTMPS sentence
only if §10 Block 2 shipped (Gate C) — otherwise the
unencrypted-`rtmp://` limit below stands.

```text
Bumping with one real update since launch (I made this — thread
here: [thread URL]). Since posting, [tester name/device, with
their OK] reported [the real issue, in one line]; that's now
[fixed in BUILD/COMMIT — retest welcome / logged as issue #…]
— thank you to everyone who replied, the reports with device
model + whole-screen screenshots are what's shaping v0.4.1.
Everything else is unchanged: free/open-source libobs Android
app (Android 10+, arm64, foreground only, rtmp:// unencrypted to
your own server, no Play Store/iOS yet, independent not official
OBS). Release: [release URL]. One specific ask: if you try it
on a phone/tablet model I haven't tested, the Camera-chip line
(green/grey + exact text) helps most. Thank you!
```

### Variant B — no-engagement close-out (no nagging)

**Use when:** Day 3 arrives with no real replies or no true new
info. Post once, politely close, and do not bump again until
there is a real update (shipped fix, next release, or test
build). Silence is not chased.

```text
Closing the loop politely (I made this; thread: [thread URL]) —
no replies needed at all. Since posting there's no new fix to
report yet, so I won't keep bumping this thread. The project
(GitHub release: [release URL]) will get a new post only when
there's a real update — a shipped fix from tester reports, or a
new release. Limits for anyone finding this later: Android 10+,
arm64; foreground only; rtmp:// unencrypted (your own server);
no Play Store/iOS yet; independent, not an official OBS product.
Thanks for reading, and to the mods for the space.
```

---

## 18. Round 14 — 2026-12-15 — Launch-day execution sequence (Day 0)

Hour-by-hour order for `v0.4.1` Day 0: **gates verified →
Coordinator tags/publishes → owner films shots → paste Block 1
or 2 → pin §14 comment → DM welcome → monitor with §12
replies.** This compresses §11 steps 3–10 into clock times;
§11's full runbook still governs if anything here is unclear.
Limits never edited out at any step: Android 10+, arm64;
foreground only; `rtmp://` unencrypted unless Block 2 unlocked
it (Gate C); independent, not an official OBS product.

1. **07:00 — Gates verified. Who:** Coordinator + dev, owner
   confirms evidence on hand. **Gate:** Gate A retest film
   (#1–#3, §11 step 3) and Gate B rotation result (§11 step 4)
   recorded pass/fail *before* anything publishes; Gate C
   RTMPS result (pass in full vs anything less, §11 step 5)
   recorded — it decides Block 1 vs 2 at step 5. A failed A
   stops the day here. **Paste source:** — none (§9.1 gates).
2. **08:00 — Coordinator tags and publishes the release.**
   **Who:** Coordinator (owner approves the publish click).
   **Gate:** step 1 recorded, real `v0.4.1` tag, APK asset
   attached and install-verified, Block-2 legal/pin checks
   done if Gate C passed (§9.1). **Paste source:** — none yet
   (release skeleton; final body is step 5).
3. **09:00 — Owner films shots on the release build (if not
   already filmed). Who:** owner. **Gate:** §8 shots 1–6 exact
   states captured as whole-screen stills (2s pattern, Allow
   tap, green chip, REC timer, Gallery playback, screen-share);
   §13 captions/alt texts match what is visible. Any core shot
   failing stops step 5 — fix first, paste nothing. **Paste
   source:** — none (§8.1 filming, §13 caption blocks prepared).
4. **10:00 — Variant decision locked. Who:** Coordinator,
   owner informed. **Gate:** Gate C passed in full → Block 2;
   anything less → Block 1 (default, §11 step 6). Decision
   written down with which §10 block, rotation lines kept
   (Gate B pass) or deleted (fail). **Paste source:** §10
   Block 1 or §10 Block 2 (selected here, pasted next).
5. **11:00 — Paste the release body. Who:** Coordinator/owner.
   **Gate:** Gate D — links filled, title matches the selected
   block, screenshots from step 3 uploaded with their §13
   blocks if used. **Paste source:** §10 Block 1 (title+body)
   or §10 Block 2 (body + §9.3 title), plus §13 under images.
6. **12:00 — Verify the live page, then pin. Who:** Coordinator
   verifies, owner pins. **Gate:** live page matches the pasted
   block verbatim (links filled), limits visible, no RTMPS
   claim on a Block 1 release, no rotation claim if Gate B
   failed. **Paste source:** §14 pinned-comment block (swap
   its streaming line first if Block 2 shipped, per §14 gate).
7. **13:00 — DM welcome to the volunteered tester. Who:**
   Coordinator/owner. **Gate:** tester volunteered/agreed
   (§16 gate — never a cold/mass DM) and the step-5 release
   link is live. **Paste source:** §16 DM 1 (welcome+install).
8. **Afternoon — Monitor first comments. Who:** owner + agent.
   **Gate:** release live (step 6); reply same day, log bugs,
   no claims beyond the shipped block. **Paste source:** §12
   Reply 1 (works/install), Reply 2 (iPhone), Reply 4 (bug
   report); Reply 3 (RTMPS) **only** if Block 2 shipped,
   otherwise its Block-1 fallback line.
9. **18:00 — Day 0 close-out. Who:** Coordinator + owner.
   **Gate:** pinned comment showing, first tester DM sent,
   first replies answered/logged, §13 screenshots live if
   filmed. Remaining Day 1–7 steps continue in §11 (wait,
   forum, devlog). **Paste source:** — none (§11 steps 10–16
   govern from here).
