# Privacy Policy — OBS Phone (draft)

> **Status: DRAFT.** This is the working privacy-policy text for the
> app, written to match what the code actually does today
> (`platform/android/app/src/main/AndroidManifest.xml`,
> `MainActivity.kt`, `docs/CONFIG.md` §4, `docs/phase-4.md`). Before a
> store release it must be reviewed, given an effective date and a
> real contact address, and hosted at a public URL that can be linked
> from the store listing. Do not publish the app until this URL is
> live. The developer of this app is the maintainer of the
> `obs-studio-for-phone` GitHub repository (see `README.md`).

> **Publishing TODOs (owner to fill):** Effective date:
> _\<YYYY-MM-DD\>_ · Contact: _\<email or GitHub contact\>_ · Host this
> policy at a stable public URL **before Play submission** (GitHub Pages
> or a raw-file link), then link that URL in Play Console. Do not link
> this draft as the live policy until hosted.

In plain English: **OBS Phone collects nothing. Capture happens only
while you are using the app, stays on your device, and leaves the
device only when — and exactly where — you press "Go live".**

## What the app does with your camera, microphone, and screen

- The camera and microphone are used **only while the app is in the
  foreground** and you have granted permission. If you deny either
  permission, the preview shows a test pattern instead — nothing is
  captured. When you leave the app, capture, recording, and streaming
  stop cleanly (`onPause`); there is no silent background capture.
- Screen sharing uses Android's MediaProjection, which asks you to
  confirm each session, and runs with a visible notification via a
  foreground service. Screen content is captured only during a
  session you started.
- **Recording writes MP4 files only to your device**
  (`Movies/OBS Phone/`, visible in Gallery/Photos via MediaStore).
  Recordings never leave the device unless
  you share or upload them yourself with other apps.

## What leaves your device

One thing only, and only when you tap **Go live**:

- Your live audio/video stream is sent by **RTMP to the server URL
  you entered in the app**. That server is chosen by you (for
  example a local nginx-rtmp/SRS server, or a streaming platform you
  have an account with). Whatever that server does with the stream is
  governed by that server/operator, not by this app.
- **Plain `rtmp://` is unencrypted.** The app also contains secure
  `rtmps://` support (TLS via mbedTLS), but it is **not yet proven on a
  real device** — until that proof is done, do not rely on it. Anyone
  who can observe the network path between your phone and your server
  may be able to see a plain-`rtmp://` stream and the stream key. Use
  a trusted network and a private/trusted server; prefer `rtmps://`
  only once device proof is announced.
- The stream key is sent only as part of connecting to **your**
  chosen server. It is never sent to the developer or anywhere else.

Otherwise, the app makes no network requests of its own.

## What is stored on your device

Stored locally in Android `SharedPreferences` ("obsphone", private to
the app; app backup is disabled in the manifest):

| Setting | Stored? | Notes |
|---|---|---|
| RTMP server URL | Yes, on-device | Saved as you type it (default `rtmp://192.168.1.10/live`) |
| Video bitrate preset (1.5 / 2.5 / 5 Mbps) | Yes, on-device | |
| Codec choice (H.264 / HEVC) | Yes, on-device | |
| **Stream key** | **Never stored** | Held in memory only, in a masked field, for the current session. You must re-enter it each time — this is deliberate. |
| Recordings | Yes, your files | MP4s in `Movies/OBS Phone/` (Gallery-visible via MediaStore); deleting the app does not by itself guarantee erasure — check your files |

## What the developer collects

**Nothing.** There are:

- no accounts and no sign-in (the app is local-only; there is no
  account to delete),
- no analytics, advertising, trackers, or third-party SDKs,
- no crash-reporting/upload pipeline in the current build,
- no sale or sharing of personal data — there is no data to share.

If a future version adds opt-in crash reporting, this policy will be
updated **before** that version ships, and reporting will be
off unless you turn it on (see `docs/phase-4.md` "Remaining").

## Permissions — and why each is needed

Declared in `platform/android/app/src/main/AndroidManifest.xml`:

| Permission | Why the app asks for it | When it is used |
|---|---|---|
| `CAMERA` | Camera capture for preview, recording, and streaming | Only in the foreground, only after you grant it; deny it and you get the test pattern |
| `RECORD_AUDIO` | Microphone audio for recording/streaming | Only in the foreground, only after you grant it |
| `INTERNET` | RTMP streaming to the server **you** choose | Only while you are streaming |
| `ACCESS_NETWORK_STATE` | Checking network state for the streaming connection | While streaming |
| `FOREGROUND_SERVICE` | Required host for the screen-share foreground service on Android 14+ | Only during a screen-share session you started |
| `FOREGROUND_SERVICE_MEDIA_PROJECTION` | Marks the screen-share service type (`mediaProjection`) | Only during a screen-share session you started |

Screen capture additionally requires Android's own per-session
MediaProjection consent prompt. Camera/microphone access for
background streaming is **not** present in the current build
(foreground-only by design); if it is added later, it will come with
its own foreground-service declarations and an update to this policy.

## Your controls

- Grant or revoke camera/mic permission at any time in
  **Settings → Apps → OBS Phone → Permissions**.
- Stop any stream/recording from the app; leaving the app also stops
  capture.
- Clear the server URL/bitrate/codec preferences by clearing the
  app's storage (Settings → Apps → OBS Phone → Storage), or by
  uninstalling the app.
- Delete recordings from your `Movies/OBS Phone/` folder (Gallery).

## Children, changes, and contact

This is a technical tool aimed at streamers; it does not knowingly
collect data from anyone, children included.

Changes to this policy will be published here (and the hosted copy
updated) before they take effect for a store release.

Contact: via the GitHub repository issues page linked from the store
listing / `README.md` — **TODO before publishing: replace this line
with a monitored contact e-mail address and set the effective date
above.**
