# OBS Studio for Phone — the simple guide

> This page explains the project in plain words. No word is used without
> explaining it first. For the technical settings, see
> [`CONFIG.md`](CONFIG.md).

## What is this app?

This app does what OBS Studio does on a computer — it lets you show your
camera and screen together and send that picture live to the internet or
save it as a video file — but it runs on a phone instead of a computer.
It is free and open-source software, which means anyone can look at how it
was made and copy it, and it is not made by the official OBS team.
Right now it works on Android phones and tablets; an iPhone version is
being prepared but cannot be used yet.

**Who is it for?** Anyone who films with a phone and wants to go live or
record a video — for example students, teachers, gamers, and people who
stream church services, classes or gameplay from their pocket.

## How it works — a simple picture

```
   WHAT YOU SEE                    THE HELPER                    WHERE IT GOES
   ----------------                ----------------              ----------------

   Phone camera  ──┐
                   │
   Phone screen    ├──▶  OBS engine  ───┬──▶  A video file on
   (when you share)│   (the brain that  │     the phone (Record)
                   │    mixes camera +  │
   Microphone      │    screen + sound  └──▶  The internet, live,
   (your voice)  ──┘    and squishes                         to a server you
                        the video small)                     choose (Go live)
```

In plain words:

1. The camera, screen and microphone are the **inputs** — the things the
   app sees and hears.
2. The **OBS engine** is the brain. It takes one input (or several at the
   same time), mixes them into one picture, and makes the video file small
   enough to send over the internet. The brain is borrowed from the real
   OBS Studio program for computers — we did not rewrite it, we made it
   fit a phone.
3. The result goes to one of two places: a **file on the phone** (press
   Record), or **live over the internet** to a streaming server (press
   Go live).

You also see the same mixed picture on your own screen while it happens.
That preview is how you know what your viewers will see.

## The journey so far

Each phase is one step of the journey. A phase only counts as finished
when it has been tried on a real phone or tablet, not just on a computer.

| Phase | What it means in plain words | Status |
|---|---|---|
| **Phase 0 — First try** | Proved on a computer that the borrowed OBS brain can draw a simple test picture. Nothing on a phone yet. | Done (`v0.2.0`) |
| **Phase 1 — Drawing on a real phone** | Taught the phone to draw moving pictures itself (colour bars and a moving box), and proved it on a real tablet (Redmi Pad SE). | Done (`v0.3.x`) |
| **Phase 2 — The real OBS brain on a phone** | Put the real OBS brain inside the phone app, so the preview is drawn by OBS itself, with the real camera, microphone, screen sharing, recording and going live. | Code finished, **waiting for the real-phone test report** (`v0.4.0-rc.2`). The computer tests all pass (13 out of 13) and the app file builds, but nobody has run this version on a real tablet yet, so it still carries the `-rc` label (see the glossary). |
| **Phase 3 — iPhone version** | The iPhone parts (camera, microphone, video squisher, screens) have been **written**, but they have never been built or run, because that needs an Apple computer (a Mac), which we do not have here. | Written, **not built** |
| **Phase 4 — Making it sturdy and ready for app stores** | Part is done: the app now stops cleanly when you leave it, shows live timers and numbers while recording, and remembers your server and quality choices. Still missing: long tests on a real phone and the paperwork the app stores require. | **Partly done** |
| **Phase 5 — Extra features for later** | Newer video format (HEVC) is done on Android. Everything else is stuck for one clear reason each (see below). | **HEVC done, the rest blocked** |

Why each Phase 5 extra is stuck:

- **Newer ways to stream (SRT, WHIP):** the extra building blocks they
  need have not been added to the app yet.
- **AV1 video:** the squisher for it has not been written yet.
- **Replay buffer** (keep the last few minutes so you can save a clip
  *after* something happens): designed, not built.
- **Control the app from another device:** not built yet.
- **Videos already on your phone as a source:** blocked, because the
  video-reading parts were left out of the phone version to keep it small.
- **Captions:** no caption feature exists in the app yet.
- **Videos that fit tall phone screens neatly:** partly works already
  (the picture follows the phone's direction), only the named
  ready-made layouts are missing.

## What you can do with the app today

This uses the newest test release, `v0.4.0-rc.2`. It needs Android 10 or
newer (that is what "Android 10+" means — phones from about 2019 onwards).

1. **Install it.** Open the latest release page on the phone, download
   the `obs-phone-*.apk` file (an APK is the Android app file), tap it,
   and allow the install when Android asks.
2. **Open OBS Phone and allow the camera.** Android will ask for camera
   and microphone permission. Say yes, and the colourful test pattern is
   replaced by your real camera picture, standing the right way up. Say
   no, and you keep seeing the test pattern.
3. **Check what is live.** The chips at the bottom (Camera / Screen /
   Pattern) light up green when that source is on. The top bar names
   the live source and shows the phone's graphics chip name.
4. **Share your screen (optional).** Tap **Share screen**, allow the
   screen-sharing prompt Android shows, and your screen appears above
   the camera in the preview.
5. **Record.** Tap **Record**. A red timer starts at the top. The video
   is saved as an MP4 file (the usual phone video format) in the
   phone's Movies folder. Tap **Stop** and the file is finished and
   saved.
6. **Go live.** Type the streaming server address and your stream key
   (a secret code word from the streaming site — it is shown hidden and
   is never saved on the phone), then tap **Go live**. A LIVE timer
   starts. Tap **Stop** to end the stream.

**What you cannot do yet:**

- **Stream or record with the app closed / in the background.** If you
  leave the app, recording and streaming stop cleanly on purpose —
  Android blocks the camera in the background. Keeping it running in
  the background is planned for the hardening phase.
- **Use it on an iPhone.** The iPhone version is only written, not built.
- **Use the secure `rtmps://` address** (the locked-padlock version of a
  streaming address). Only the plain `rtmp://` version works today.
- **Count on it as a finished app-store app.** There is no store-ready
  app yet; `v0.4.0-rc.2` is a test release waiting for its real-phone
  report.

## How the app has grown

| Release | What it means, in one line |
|---|---|
| `v0.1.0` | The plan: studies and drawings for how a phone version could work. No app yet. |
| `v0.2.0` | A computer-only first try: a fake camera pattern drawn by code. |
| `v0.2.1` | A closer look under the bonnet of OBS, to double-check how the engine works. |
| `v0.3.0` | The phone-drawing parts are built (they now live inside the app). |
| `v0.3.1` | First installable test app for a real phone — still only the test pattern. |
| `v0.3.2` | Proved on a real tablet: the test pattern draws correctly on real hardware. |
| `v0.3.3` | Fixed a "cannot attach the screen" failure found by a real phone. |
| `v0.3.4` | Fixed a graphics start-up failure, and made the test app install on older 32-bit phones too. |
| `v0.3.5` | Fixed the black screen after turning the phone sideways. |
| `v0.4.0-rc.1` | The real OBS engine, real camera, screen sharing, recording and going live — code complete, waiting for the real-phone test. |
| `v0.4.0-rc.2` | Prettier OBS-style look with live timers and lights, plus a fix for a start-up crash from the previous test release. |

## What happens next

1. **Real-phone test report.** Someone installs `v0.4.0-rc.2` on the
   Redmi Pad SE tablet and reports: does the camera show upright, does
   a 30-second recording play back with sound, does a live stream reach
   a server without dropping frames, and does turning the phone or
   leaving and returning crash anything?
2. **`v0.4.0` final release.** If the report is good, the `-rc.2`
   test label comes off and Phase 2 is officially finished. If not,
   the bugs found are fixed first.
3. **Build the iPhone version on a Mac.** The written iPhone parts get
   their first real build, and the team decides which graphics system
   the iPhone version will use.
4. **App-store readiness.** Longer real-phone tests, the store
   listings and privacy paperwork, and the background-streaming work,
   so both versions could one day be sold or given away in the stores.

## Word helper (glossary)

Ten words you will meet around this project, in plain English:

1. **libobs** — the OBS "engine": the reusable program core, shared with
   OBS Studio on computers, that draws scenes and mixes camera, screen
   and sound. This app borrows it instead of rewriting it.
2. **Encoder** — the part that squishes a big raw video picture into a
   small file or stream that can be saved or sent. On phones this job is
   done by a built-in helper chip feature, which keeps it fast and saves
   battery.
3. **RTMP** — the language for sending live video to a streaming server
   (YouTube, Twitch and friends speak it). `rtmp://` is the plain
   version; `rtmps://` is the locked version, not supported yet.
4. **Bitrate** — how much data a second of video uses, measured in
   "megabits per second" (Mbps). Higher bitrate looks sharper but needs
   faster internet and makes bigger files. This app defaults to
   2.5 Mbps for video and 128 kbps for sound.
5. **SONAME** — a name tag inside a program library file saying "call me
   by this exact name". If the tag is missing or wrong, Android cannot
   find the library inside the app file and the app crashes the moment
   it opens. (This actually happened in `v0.4.0-rc.1` and was fixed in
   `rc.2`.)
6. **Codec** — short for "coder-decoder": the recipe used to squish and
   un-squish video. This app can use H.264 (the everyday one every
   phone knows) or HEVC (newer, smaller files, needs a newer phone).
7. **APK** — the Android app file you download and tap to install. One
   APK here works on phones with different chips.
8. **Stream key** — the secret code word a streaming site gives you so
   it knows the live video is really yours. This app never saves it on
   the phone; you type it again each time.
9. **Scene / Source** — a **source** is one ingredient (camera, screen,
   microphone, test pattern). A **scene** is the final mixed picture the
   viewer sees, which can contain several sources at once.
10. **GPU** — the phone's graphics chip, the part that draws everything
    you see. The status line in the app names it so a problem can be
    reported exactly.
11. **`-rc` (release candidate)** — a nearly finished test release: the
    code is done, but it is waiting for its final real-world test before
    the proper release label is given.
