# Google Play publish checklist — OBS Phone

Status today (`README.md`, `docs/phase-4.md`): **not store-ready
yet.** The app is Phase 2 code-complete on an `-rc` tag, device gates
are pending, and no store submission has happened. This checklist is
the path from the current debug-signed APK to a publishable release.
Update the status column as items close; Phase 4 owns the remaining
device-bound work (soak test, store assets).

Hot references: `platform/android/app/build.gradle.kts`,
`platform/android/app/src/main/AndroidManifest.xml`,
`docs/CONFIG.md`, `docs/PRIVACY.md`, `PROCESS.md`.

## 1. Signing — currently debug-signed ⏳

- [ ] **Create an upload key** and enroll in **Play App Signing**
      (Google holds the final signing key; you hold the upload key).
      The repo currently has **no `signingConfigs`** in
      `build.gradle.kts` — the only builds are debug-signed, and CI
      uploads a debug APK (`:app:assembleDebug`). A debug-signed
      build **cannot** be uploaded to Play.
- [ ] Add a release `signingConfig` that reads the keystore from
      environment/CI secrets (never from the repo). Keep
      `*.keystore` uncommitted — `.gitignore` already excludes it;
      never attach signing keys to a release (`PROCESS.md` §4).
- [ ] Build a **signed AAB** (`:app:bundleRelease`), not an APK, for
      Play upload. Note `release { isMinifyEnabled = false }` is
      currently set — decide deliberately whether to enable shrinking
      and re-test if so.
- [ ] Bump `versionCode` (currently `9`) on **every** upload and keep
      `versionName` in step with `CMakeLists.txt` / `MOBILE_VERSION`
      (`docs/CONFIG.md` §2). Drop the `-rc.N` suffix only when the
      Phase 2 device gate passes.

## 2. SDK levels and 16 KB page size

- [x] `compileSdk = 35`, **`targetSdk = 35`**, `minSdk = 29`
      (Android 10+; needed for AAudio/`timespec_get` in libobs)
      — `build.gradle.kts:9,18-19`. Re-check at submission time that
      targetSdk 35 is still inside Play's current target-API window;
      raise it if Play has moved on.
- [x] 64-bit ABIs shipped: `arm64-v8a` + `armeabi-v7a`
      (`abiFilters`). Play's 64-bit requirement is met.
- [ ] **16 KB page size: status UNKNOWN — verify before upload.**
      Nothing in the repo currently enforces or checks 16 KB ELF
      alignment (no mention in `build.gradle.kts`, CMake, or docs).
      Before submitting, run Google's alignment checker
      (`check_elf_alignment.sh` from the Android SDK) on **every**
      native library in the AAB — `libobs.so`, `libobs-gles.so`,
      `libobsphone.so`, and the bundled FFmpeg/jansson deps — and fix
      any `LOAD` segment alignment < 16 KB (typically via the NDK /
      linker `-Wl,-z,max-page-size=16384`). Also boot-test on a
      16 KB-page-size emulator/device image. Record the result here
      when done.
- [ ] Cold-start check on a current Pixel/Android release image
      (the device gate so far is a Redmi Pad SE, Android 10+).

## 3. Foreground-service and sensitive-permission declarations

Current manifest state (`AndroidManifest.xml:8-26`): `CAMERA`,
`RECORD_AUDIO`, `INTERNET`, `ACCESS_NETWORK_STATE`,
`FOREGROUND_SERVICE`, `FOREGROUND_SERVICE_MEDIA_PROJECTION`, and one
service `.ScreenShareService` with
`foregroundServiceType="mediaProjection"`, `exported=false`.

Play policy requires declarations that match reality — declare only
what the shipped build actually uses:

- [ ] **MediaProjection / screen capture (today):** complete Play
      Console's prominent-disclosure + declaration for screen
      capture and the `mediaProjection` foreground-service type.
      The app's MediaProjection consent flow + persistent
      notification is the user-visible disclosure; describe it
      accurately in the declaration and in review notes.
- [ ] **Camera / microphone:** complete the sensitive-permissions
      declaration for camera and microphone foreground use. Note:
      the current build is **foreground-only** (backgrounding stops
      capture — `docs/phase-4.md`). Do **not** declare the `camera`
      or `microphone` foreground-service types until Phase 4 ships
      background streaming; when it does, they each need their own
      declaration + disclosure (and a `PRIVACY.md` update).
- [ ] No `POST_NOTIFICATIONS` posting currently beyond the FGS
      notification; if the FGS notification needs the runtime
      permission on Android 13+, request it deliberately and note it
      in the declaration rather than silently.
- [ ] Review notes for the Play reviewer: how to reach each feature
      (grant camera/mic → preview swaps from test pattern; **Share
      screen** → MediaProjection prompt; **Record** → MP4 in
      `Movies/recordings/`; **Go live** → RTMP to a user-entered URL;
      local test server instructions). Mention the app is
      foreground-only and the stream key is never persisted.

## 4. Privacy policy and Data safety answers

- [ ] Host [`docs/PRIVACY.md`](PRIVACY.md) at a public URL, fill in
      the TODOs (effective date, monitored contact e-mail), and link
      it in the Play Console listing. The draft already states the
      facts below; re-verify against the shipped build before
      submitting (policies must match behaviour).
- [ ] **Data safety form — draft answers** (verify against the exact
      uploaded build):

  | Play question | Draft answer | Why |
  |---|---|---|
  | Does the app collect or share user data? | **No collection by the developer.** The only data leaving the device is the user-initiated RTMP stream to a server the user chooses | No analytics/ads/accounts/backends in the app |
  | Personal info | None collected | No account, no identifiers sent anywhere |
  | Photos/videos, audio | **Processed on-device;** recordings stay in `Movies/recordings/`. When the user taps Go live, video/audio are transmitted to the user's chosen RTMP server (unencrypted) | This is the app's core, user-directed function — disclose it in the form as user-initiated transfer to a destination the user configures, not developer collection |
  | Data encrypted in transit? | **Encrypted if the user enters an `rtmps://` URL** (mbedTLS-verified); plain `rtmp://` remains unencrypted (`docs/CONFIG.md` §4) | Answer honestly; recommend trusted/private servers |
  | User can request data deletion | Nothing is held server-side; on-device prefs/recordings are deletable/uninstallable. No account exists, so in-app account deletion is N/A | State this in the form |
  | Is data shared with third parties? | No third-party SDKs; the stream goes only to the server URL entered by the user | |

- [ ] If opt-in crash reporting is ever added (Phase 4 "Remaining":
      "privacy-reviewed, opt-in"), update both the form and
      `PRIVACY.md` **before** shipping that build.

## 5. Content rating and listing basics

- [ ] Complete the IARC content-rating questionnaire truthfully for a
      live-streaming tool: no violence/sexual content/gambling in the
      app itself; the app can transmit user-generated live content to
      third-party servers, which the questionnaire's user-generated
      content / communication questions must reflect. Expected rating
      is low, but do not pre-fill answers without going through the
      questionnaire.
- [ ] Store assets: app icon (1024×1024), feature graphic,
      phone/tablet screenshots (preview, recording, streaming UI),
      short + full description. Description must say plainly:
      foreground-only capture, RTMP is unencrypted, screen share via
      MediaProjection consent, local recordings only.
- [ ] Trademark: the listing and app name must not imply an official
      OBS product ("OBS" is a trademark of the OBS Project —
      `README.md` "Licensing"). Keep the independent-project framing.

## 6. GPL source offer (required for distribution)

The app links libobs and is **GPL-2.0-or-later**; distribution
requires the complete corresponding source (`README.md` "Licensing",
`docs/phone-plan.md` §3, `docs/phase-4.md`).

- [ ] Public source repo URL linked in the store listing **and** an
      in-app "Source code" link (planned "from day one" —
      `phone-plan.md` §3; verify it exists in the shipped build).
- [ ] The tagged source for the exact uploaded version must be
      public and buildable (corresponding source, including the
      pinned libobs 33.0.3 submodule and build scripts); match tags
      to `versionName` per `PROCESS.md` §1/§4.
- [ ] Include `LICENSE` (GPL-2.0) and third-party notices in the app
      (FFmpeg **LGPL-2.1+ only** — no `--enable-gpl`, no
      `--enable-nonfree`, no x264/x265; plus FreeType/libpng/jansson
      etc. per `phone-plan.md` §3). Keep notices current
      (`PROCESS.md` §3 gate item 8).
- [ ] Written offer: the public repo link in the listing + in-app
      link serves as the source offer; state the offer period
      (GPLv2 requires ≥3 years for written offers) in the listing /
      source page.

## 7. iOS App Store — GPL legal blocker ⛔

- [ ] **Do not submit to the Apple App Store until legal review
      clears the GPLv2 conflict.** Apple's terms impose restrictions
      widely considered incompatible with GPLv2's "no additional
      restrictions" clause; the repo treats this as a hard blocker
      (`README.md` "Licensing", `docs/phase-3.md` macOS checklist
      item 5, `docs/phone-plan.md` §3/§13). TestFlight does not avoid
      it. Phase 3 iOS sources also remain unbuilt on Apple tooling.
      This checklist covers Google Play only.

## 8. Pre-submission smoke test

- [ ] Signed AAB installs from Play internal testing on a clean
      device; permission denials degrade to the test pattern (no
      crash); record → MP4 plays back; **Go live** → stream received
      by a local RTMP server; backgrounding stops capture cleanly;
      screen share completes the MediaProjection flow.
- [ ] Phase 4 remainder (`docs/phase-4.md`): 2-hour soak + thermal /
      memory profiling on the Redmi Pad SE, reconnect chaos test
      against a real RTMP server, accessibility pass. The exit gate
      there is not yet met.

## 9. Release legal conditions — RTMPS (v0.4.1, Legal round 5, 2026-12-15)

In simple words: before any upload of a locked-streaming (`rtmps://`) build,
three things must be true — every bundled part is an exact, pinned build;
the licence texts are visible inside the app; and the Data safety answers
match what the locked build really does. Legal basis: `NOTICE.md` §7
(RTMPS gate, ✅ OPEN 2026-12-15: mbedTLS 3.6.x taken under its
GPL-2.0-or-later option) and `NOTICE.md` §5 (FFmpeg/librtmp). This section
adds no new law — it turns those gates into release checks.

### 9.1 Exact version + hash pin checklist

- [ ] **mbedTLS 3.6.8 — use the script, don't hand-build.** Run
      `tools/android-deps/build-mbedtls.sh` from a clean clone. It refuses
      to build unless the checkout matches its pins exactly:
      `"VERSION=\"3.6.8\""` · `PINNED_SHA="82e69999f91126589a28b70dd75b69fbcabe2711"`
      · `FRAMEWORK_SHA="ced31491c5ec907a6be533512f19dc1779230ac1"`.
      Save the script's verified line in the release notes, e.g.
      `verified mbedTLS @ 82e69999f911 framework @ ced31491c5ec`.
      ⚠️ `docs/ROADMAP.md` still says "3.6.4" in places — resolve that
      mismatch (script's 3.6.8 pin is the shipped truth, or re-pin);
      never ship a build the script would refuse.
- [ ] **obs-studio submodule pin.** `git submodule status` must show
      `f2aa9ce69caa7239ef26660b5889de4f53d9880e third_party/obs-studio`
      (branch `33.0.3` in `.gitmodules`). Record this SHA in the release
      notes; §6 tagging must point at it.
- [ ] **FFmpeg LGPL placeholder finished (`NOTICE.md` §5).** All steps
      closed before upload: exact FFmpeg version + library list written
      in; build confirmed **without** `--enable-gpl` and **without**
      `--enable-nonfree` (quote in release notes:
      `"FFmpeg built LGPL-2.1-or-later only: no --enable-gpl, no --enable-nonfree, no x264/x265"`);
      LGPL-2.1 text + FFmpeg's own license files shipped; corresponding
      FFmpeg source published and relinkable object files provided.
      Remove the `⚠️ PLACEHOLDER` marker in `NOTICE.md` §5 only when done.
- [ ] **librtmp + mbedTLS switch-over.** RTMPS build has `CRYPTO` +
      `USE_MBEDTLS` on and `NO_CRYPTO` off; mbedTLS sources carry their
      `Copyright The Mbed TLS Contributors` / SPDX notices untouched; the
      §7 attribution block is in `NOTICE.md` and in-app (§9.2). Check
      mbedTLS `3rdparty/` sub-component licences for the exact shipped
      config (`NOTICE.md` §7 release conditions).

### 9.2 In-app licence block — exact placement (text recommendation)

Recommendation for the dev agent (no code in this legal pass):

- **Menu entry:** Settings / About → `"Open-source licenses"`, one tap
  from the About screen, always reachable offline.
- **Screen:** one scrollable plain-text screen titled
  `"Open-source licenses"` — no webview, no external link required to read it.
- **Bundled text:** build-time generated asset `assets/licenses/NOTICE.txt`
  containing, in order: repo `NOTICE.md` verbatim, full `LICENSE`
  (GPL-2.0-or-later), the full Apache-2.0 text (RootEncoder/FuzzyMatching
  duties, `NOTICE.md` §3), the LGPL-2.1 text (FFmpeg/librtmp, §5) and
  FFmpeg's license files, and the mbedTLS block (`NOTICE.md` §7).
  Generate it from the repo files at build time so it can never go stale;
  delete template blocks for components never copied (§6 there).
- **About-screen one-liner** under the version:
  `"Includes OBS Studio (libobs), FFmpeg, librtmp and mbedTLS under free licences. See Open-source licenses."`

### 9.3 Play Data safety — paste-ready answers for the locked build

Use these exact texts in Play Console for any build with RTMPS enabled
(they supersede §4's wording for that build; §4 stays for non-RTMPS):

- **Does the app collect or share user data?**
  `"No. The developer collects no user data and shares no user data with anyone. The app has no accounts, analytics, advertising or developer backend."`
- **Data transmitted (video/audio):**
  `"Only when the user taps Go live, the app sends the live video and audio — and the stream key from the server URL the user entered — to that user-configured server. Recordings stay on the device unless the user shares them. The developer receives none of this data."`
- **Encryption in transit:**
  `"Yes, when the user enters an rtmps:// URL: the connection is TLS-encrypted and the server certificate is verified. Plain rtmp:// streams are not encrypted."`
  (Select "Yes" only in builds where RTMPS + certificate verification are
  actually shipped and tested — §4's existing row.)
- **Data deletion:**
  `"Users can delete recordings and clear settings on the device at any time. The developer holds no copies, so there is no server-side deletion and no account to delete."`

## 10. Final Data Safety answers (Legal round 27, 2026-12-15)

Paste-ready Console entries, based on current `docs/PRIVACY.md`
(post-rounds 25–26). These supersede §4/§9.3 wording for the submission.
One line per Console question, with the exact selection:

- **Does your app collect or share any of the required user data types?**
  → **No.** (Developer collects/shares nothing: no accounts, analytics,
  ads, trackers, third-party SDKs, or backend.)
- **Personal info / financial info / messages / app activity / device IDs?**
  → **None collected, none shared** (no account, identifiers, purchases).
- **Photos and videos?** → **Collected by developer: No. Shared by
  developer: No.** On-device recording only; video leaves the phone
  solely as the user-initiated live stream (next line).
- **Audio files / voice recordings?** → **Collected by developer: No.
  Shared by developer: No.** Same user-initiated live-stream transfer only.
- **Data transmitted off-device (free-text / review note):**
  `"Only when the user taps Go live, live video/audio and the stream key from the entered server URL are sent to that user-configured server. The developer receives none of it."`
- **Stored on device (not collected):** recordings (MP4 files) and
  preferences (server URL, bitrate, codec) stay on-device; **stream key
  is never persisted** (memory only, re-entered each session).
  → Console types above stay **No**; on-device storage is not collection.
- **Is all user data encrypted in transit?** → **No** (for the current
  build: plain `rtmp://` is unencrypted; `rtmps://` code is built in but
  **not yet device-proven** per PRIVACY.md — flip to Yes with the §9.3
  text only after on-device proof).
- **Can users request data deletion?** → **Yes, on-device:** delete
  recording files, clear app storage, or uninstall; developer holds no
  copies and there is no account/server-side deletion.
- **Independent security review / data-deletion URL:** n/a claims —
  select **No** / link the hosted privacy policy (PRIVACY.md publishing
  TODOs, round 26) where a URL is required.

⚠️ **PRIVACY.md inconsistency spotted (fix before submission, separate
round):** PRIVACY.md still says recordings live in `Movies/recordings/`
(×3), but 0.4.1 CHANGELOG/release notes save via MediaStore to
`Movies/OBS Phone`. Data Safety answers are unaffected (on-device
either way), but the hosted policy must match the shipped build.
Also note PRIVACY.md footer's contact TODO duplicates the round-26
header placeholders — fill both once, at hosting time.
