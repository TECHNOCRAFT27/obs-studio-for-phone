# Contributing to OBS Studio for Phone

Contributions are welcome — code, tests, documentation, device-test
reports, and bug reports. This project is **GPL-2.0-or-later** (see
[`LICENSE`](LICENSE)); by submitting a change you agree to license it
under the same terms.

> Bugs are easiest to fix with a screenshot, your phone model, the
> Android version, the app version shown in the title bar, and a
> `logcat` capture. See "Reporting a device bug" below.

## 1. Fork, branch, build

1. Fork the repository on GitHub and clone your fork **with
   submodules** (libobs 33.0.3 is pinned as
   `third_party/obs-studio`):

   ```sh
   git clone --recurse-submodules https://github.com/<you>/obs-studio-for-phone.git
   cd obs-studio-for-phone
   ```

2. Branch per [`PROCESS.md`](PROCESS.md) §2. Work on a phase branch,
   never directly on `main`:

   ```sh
   git checkout -b phase/<n>-<slug>   # e.g. phase/2-rtmp-reconnect
   ```

   Large phases may use short-lived topic branches such as
   `phase/1-camera`; topic branches are squash-merged into the phase
   branch, and the phase branch is merge-committed into `main` at the
   phase gate. `main` must always stay buildable with CI green.

3. Build and test. Full detail (versions, troubleshooting) lives in
   [`docs/CONFIG.md`](docs/CONFIG.md); the short version:

   ```sh
   # Host build + tests (no phone required; CMake 3.25+, EGL/GLES3, OBS headers)
   cmake -S . -B build -G Ninja -DOBS_MOBILE_TESTS=ON
   cmake --build build
   ctest --test-dir build --output-on-failure
   ./build/mobile-egl-preview --frames 3 --out build/frame.ppm

   # libobs-host tests (real libobs 33.0.3 against the libobs-gles backend)
   cmake -S tools/libobs-host -B build-libobs \
       -DSIMDe_INCLUDE_DIR="$PWD/third_party/simde" \
       -DUthash_INCLUDE_DIR="$PWD/third_party/uthash/src"
   cmake --build build-libobs
   ctest --test-dir build-libobs --output-on-failure

   # Android APK (needs JDK 21 + Android SDK 35 + NDK 27.2.12479018;
   # there is no checked-in Gradle wrapper — see docs/CONFIG.md §3.1)
   cd platform/android
   export JAVA_HOME="$HOME/.local/opt/jdk-21"
   echo "sdk.dir=$HOME/Android/Sdk" > local.properties
   "$HOME/.local/opt/gradle-8.11.1/bin/gradle" :app:assembleDebug
   ```

   Note: without the Android FFmpeg/jansson deps prefix
   (`third_party/android-deps/<abi>/include/jansson.h`), the Android
   build is a **preview-only** APK (test pattern, no Record/Go-live).
   That is expected, not a bug — but say which kind of build you tested
   in your PR.

## 2. Commit style

Use [Conventional Commits](https://www.conventionalcommits.org/),
scoped by area ([`PROCESS.md`](PROCESS.md) §5):

```
build: pin libobs 33.0.3 submodule
core: add mobile context and static module registry
graphics: add offscreen EGL/GLES3 preview harness
platform: add NV12 fake camera source
docs: record phase 0 gate results
ci: build host preview and run golden hashes
```

Keep commits focused; a PR that mixes a refactor with a feature is
hard to review. If your change bumps a version, update all three
places listed in [`docs/CONFIG.md`](docs/CONFIG.md) §2 (CMake
`VERSION`, `MOBILE_VERSION`, Gradle `versionName`/`versionCode`), plus
`CHANGELOG.md` and the `README.md` status lines.

## 3. Pull request expectations

There is no PR template file yet, so include these in your PR
description:

- **What changed and why** — link the issue or phase doc it belongs to.
- **Tests run** — paste the commands and results (host `ctest`,
  libobs-host `ctest`, Android build). State explicitly if a check was
  skipped (e.g. no EGL host, no device) rather than omitting it.
- **Device evidence for UI or capture changes** — a screenshot (or
  short screen recording), phone model + Android version, and app
  version. A screenshot is the most useful feedback for this project.
- **Docs updated** — if behaviour or setup changed, update the
  relevant doc (`README.md`, `PROCESS.md`, `docs/CONFIG.md`, or the
  phase note) in the same PR.
- **No new warnings** in the project's own sources, and CI green.

Reviewers check against the phase-gate list in `PROCESS.md` §3/§7:
build succeeds, tests pass (including golden hashes), docs current,
license headers and third-party notices up to date.

## 4. Code rules

- **No secrets, ever.** No stream keys, tokens, signing material
  (keystores, passwords), or private server URLs in commits, tests,
  screenshots, or logs. The app itself never persists the stream key —
  keep it that way (see `docs/CONFIG.md` §4). `.gitignore` already
  excludes `*.keystore`, `local.properties`, and build output; do not
  force-add them.
- **No generated binaries.** Don't commit `.so`/`.a` libraries, APKs,
  AABs, objects, or golden-frame captures. Binaries are built in CI or
  attached to GitHub releases, never checked in.
- **License headers.** New source files carry the project's
  GPL-2.0-or-later header (copy the header style from a neighbouring
  file in `core/`, `gfx/`, or `platform/`). Keep third-party notices
  current when you add a dependency.
- **GPL compatibility.** Because this app links libobs
  (GPL-2.0-or-later), everything shipped in it must be
  GPL-2.0-or-later compatible. Don't add code under a licence that
  can't be combined/distributed that way, and don't add "additional
  restrictions" to GPL-covered code.
- **FFmpeg rule (non-negotiable).** FFmpeg must be built
  **LGPL-2.1-or-later only**: no `--enable-gpl`, no
  `--enable-nonfree`, no x264/x265 (`README.md` "Licensing",
  `docs/phone-plan.md` §3). Platform codecs (MediaCodec/VideoToolbox)
  are the encoder path; if a change touches FFmpeg build flags,
  re-check this rule and say so in the PR.
- **Android and iOS build trees stay separate.** Configuring with
  `OBS_MOBILE_ANDROID=ON` needs the NDK toolchain and
  `OBS_MOBILE_IOS=ON` needs the iOS toolchain; both are hard errors by
  design (`cmake/options.cmake`). Don't "fix" those checks.
- Formatting: C sources are checked with `clang-format` in CI
  (advisory); don't fight the formatter.

## 5. Reporting a device bug

Open an issue with: device model, Android version, app version,
steps to reproduce, a screenshot, and `adb logcat` output (tag
`obsphone`) if you have it. Redact stream keys and server URLs first.
Known quirks and their explanations are listed in
[`docs/CONFIG.md`](docs/CONFIG.md) §6 (troubleshooting) — check there
before filing.

## 6. Trademark note

"OBS" and the OBS logo are trademarks of the OBS Project. This is an
independent project, not an official OBS product — please don't
present contributions or forks as official OBS releases.
