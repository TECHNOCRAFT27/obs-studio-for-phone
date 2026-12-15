# NOTICE — OBS Studio for Phone

This file collects the license attributions for this project and for the
third-party code it bundles now, and for the code it may borrow later.
**Before any release: delete every "borrow template" block below for a
component we never actually copied, pin the exact upstream commit borrowed,
and ship a copy of this file inside the app** (assets / About screen,
"Open-source licenses"). Modified files must carry a change notice in-file.

## 1. This app and libobs upstream

This project is licensed under the **GNU General Public License v2 or later
(GPL-2.0-or-later)** — see `LICENSE`.

It is built on **OBS Studio / libobs** (https://github.com/obsproject/obs-studio),
© the OBS Project contributors, also GPL-2.0-or-later. The upstream tree is
vendored under `third_party/obs-studio/`; its license text ships in `LICENSE`
and upstream headers in copied files stay untouched.

## 2. Borrow templates — MIT components

If/when code from these repositories is copied or ported (porting
Swift→Kotlin/C++ still counts as copying), keep the block below, keep the
original copyright header at the top of every borrowed file, and pin the
upstream commit in the commit message.

### 2a. Moblin — https://github.com/eerimoq/moblin

```text
MIT License

Copyright (c) 2023 Erik Moqvist

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

### 2b. Vivid — https://github.com/thoser666/Vivid

Vivid is a declared port of Moblin: keep the Moblin MIT block (2a) alongside
this one for any Moblin-derived logic.

```text
MIT License

Copyright (c) 2025-2026 thoser666

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

**Vivid USB-camera dependency (only if that part is borrowed):** Vivid bundles
`com.herohan:UVCAndroid:1.0.13` (https://github.com/shiyinghan/UVCAndroid)
as an unmodified Maven Central AAR. Its notices live upstream at
`feature-streaming/src/main/assets/licenses/uvc-android/NOTICE.txt` —
reproduce that file verbatim here before shipping any UVC code.

### 2c. NexusIRL — https://github.com/mesmerize08/NexusIRL

```text
MIT License

Copyright (c) 2026 NexusIRL contributors

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

Per NexusIRL's own `NOTICE` (reproduce it verbatim if any NexusIRL file is
copied): portions are ported from Moblin (MIT block 2a above), and the chat
bot's typo-tolerant matcher (`FuzzyMatching.kt`) is ported from
FuzzyMatchingSwift 0.11.1:

```text
Copyright 2016 Sean O'Shea

Licensed under the Apache License, Version 2.0 (the "License");
you may not use this file except in compliance with the License.
You may obtain a copy of the License at

    http://www.apache.org/licenses/LICENSE-2.0

Unless required by applicable law or agreed to in writing, software
distributed under the License is distributed on an "AS IS" BASIS,
WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
See the License for the specific language governing permissions and
limitations under the License.
```

## 3. Borrow template — Apache-2.0 component

### RootEncoder — https://github.com/pedroSG94/RootEncoder

```text
Portions of this project are based on / adapted from RootEncoder.
Copyright (C) 2024 pedroSG94 (see per-file headers; years vary by file).
Licensed under the Apache License, Version 2.0 (the "License");
you may not use this file except in compliance with the License.
You may obtain a copy of the License at
    http://www.apache.org/licenses/LICENSE-2.0
Unless required by applicable law or agreed to in writing, software
distributed under the License is distributed on an "AS IS" BASIS,
WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
See the License for the specific language governing permissions and
limitations under the License.
```

Duties when borrowing (Apache-2.0 §4): ship the **full Apache-2.0 license
text** with this file; **retain every original per-file copyright/license
header** (e.g. `Copyright (C) 2024 pedroSG94`); put a prominent
"we changed this file" notice in every modified file. Upstream RootEncoder
has no NOTICE file of its own (§4d does not apply). Bundled deps inside
RootEncoder modules carry their own licenses — check per module.

## 4. Borrow templates — GPL-2.0-or-later files (split by file)

Some candidate repos have mixed headers. **Rule: copy only files whose own
header explicitly says GPL-2.0-or-later (or SPDX `GPL-2.0-or-later`), and
keep that header. Files with no license header are ideas-only — reimplement
clean-room, never copy.**

- **panggung-studio** (https://github.com/a-clowndev/panggung-studio):
  `native/android-plugins/android-mediacodec.c` is
  `Copyright (C) 2026 Panggung / OBS-Mobile Contributors`, `GPL-2.0-or-later`
  → copyable with its header retained (same license as this project; also
  `android-sources.c`, `gl-android-egl.c`). Headerless files —
  `ScreenCapture.kt`, `tests/srt_reconnect_e2e_test.py` — are clean-room only.
- **kuromi04/obsAndroidbykuromi04**
  (https://github.com/kuromi04/obsAndroidbykuromi04): files with
  `SPDX-License-Identifier: GPL-2.0-or-later` headers (incl.
  `CameraPairRegression.java`) → copyable with header retained. Headerless
  files — notably `CameraController.java` — are clean-room only.

## 5. Bundled libraries shipped today

### FFmpeg — LGPL-2.1-or-later, statically linked ⚠️ PLACEHOLDER

FFmpeg libraries are linked statically from
`third_party/android-deps/<ABI>/`. FFmpeg's libraries are under the
**LGPL-2.1-or-later** (verified in-repo: `libavcodec/version.h:6-8` header).

**Verified from the shipped headers/archives (2026-12-15):**

- Version: FFmpeg **8.x** — `libavutil 60.8.100`, `libavcodec 62.11.100`,
  `libavformat 62.3.100`, `libswresample 6.1.100`, `libswscale 9.1.100`
  (`include/<lib>/version.h` + `version_major.h`, both ABI prefixes;
  `CMakeLists.txt` also calls the prefix "FFmpeg 8.x + jansson").
- Libraries shipped (evidence in TODO 2): `libavcodec`, `libavformat`,
  `libavutil`, `libswresample`, `libswscale` only. The arm64-v8a prefix
  also contains a `libavfilter.a` that is **not linked or shipped**
  (absent from the x86_64 prefix too).
- Build flags ✅ verified already: the configure string embedded in
  `libavutil.a` (`strings …/libavutil.a`) contains `--disable-gpl
  --disable-nonfree --disable-everything --enable-avformat
  --enable-avcodec --enable-avutil --enable-swscale --enable-swresample
  --enable-pic` (static, cross-compiled; no avdevice/network/programs).

**Remaining TODOs before release (do not ship with this marker):**

1. [x] **DONE (2026-12-15, Legal round 9)** [Coordinator] Exact versions
   recorded from `third_party/android-deps/arm64-v8a/include/`
   (`libavutil/version.h`, `libavcodec/version.h`, `libavformat/version.h`
   + `version_major.h` files): **libavutil 60.8.100, libavcodec 62.11.100,
   libavformat 62.3.100, libswresample 6.1.100, libswscale 9.1.100** —
   FFmpeg **8.0** (build log: `found suitable version "8.0"`). If the deps
   prefix is ever rebuilt, re-record these numbers before shipping.
2. [x] **DONE (2026-12-15, Legal round 9)** [Coordinator] Linked-library
   check: shipped set is only the five libraries above. Evidence:
   `third_party/obs-studio/libobs/CMakeLists.txt:15`
   `find_package(FFmpeg 8.0 REQUIRED avformat avutil swscale swresample
   OPTIONAL_COMPONENTS avcodec)`; same file `:253-257` links
   `FFmpeg::avcodec/avformat/avutil/swscale/swresample` (no avfilter;
   `tools/libobs-android/CMakeLists.txt:11` lists the same five); build
   log `configure_stdout.txt` found components `avformat avutil swscale
   swresample avcodec`; and `strings` on the arm64 `libobs.so` from
   `dist/obs-phone-v0.4.1-test.apk` gives **0 avfilter matches**
   (independently re-verified). So `libavfilter.a` in the prefix is an
   unlinked leftover — not shipped, no FFmpeg-avfilter duties.
3. [ ] [Tester] Re-run the flags check on the exact archives shipped:
   `strings third_party/android-deps/<ABI>/lib/libavutil.a | grep -E "^--"`
   must show `--disable-gpl` + `--disable-nonfree` and no `--enable-gpl` /
   `--enable-nonfree` anywhere (current grep count for those strings: 0).
4. [x] **DONE (2026-12-15, Legal round 10)** [Coordinator] Texts ship
   in-app: `docs/licenses/LGPL-2.1.txt` (full LGPL-2.1 text) and
   `docs/licenses/FFMPEG-NOTICE.txt` (FFmpeg 8.0 + versions + flags +
   source pointer) are in the repo and verified inside the current debug
   APK at `assets/licenses/LGPL-2.1.txt` + `assets/licenses/FFMPEG-NOTICE.txt`
   (`unzip -l`, independently re-checked). Older `dist/*.apk` builds
   predate these assets — the release AAB re-check is TODO 6.
5. [ ] [Coordinator] Static-link duties (LGPL §6) — ready-to-ship offer
   text (publish verbatim with the release; brackets = fill at release):
   > "FFmpeg 8.0 libraries in this app are LGPL-2.1-or-later and statically
   > linked. Corresponding source: our repository
   > https://github.com/TECHNOCRAFT27/obs-studio-for-phone at release tag
   > [vX.Y.Z — must match the uploaded versionName], which pins every
   > bundled component; FFmpeg itself from https://github.com/FFmpeg/FFmpeg
   > tag n8.0, built with the configure flags recorded above. Relinkable
   > object/library files (.o/.a) and build scripts are kept with that
   > release so you can replace the FFmpeg libraries and relink.
   > **This offer is valid for at least three years from the date of this
   > release.** Application licences: About → Open-source licenses, or
   > assets/licenses/FFMPEG-NOTICE.txt + assets/licenses/LGPL-2.1.txt."
   Status (2026-12-15, Legal rounds 12–13): ⚠️ `tools/android-deps/build-ffmpeg.sh`
   exists and now **builds**: clean-prefix run completed to
   `/tmp/opencode/ffmpeg-clean/arm64-v8a` (FFmpeg 8.0 pinned
   `140fd653…`; clang names fixed; libavutil major 60 verified) —
   ✅ **script-execution proof DONE** (first as a minimal clean build).
   **Parity rebuild DONE (2026-12-15, Legal round 15)**: the shipped
   configure line was extracted verbatim from `libavutil.a` into
   `docs/licenses/FFMPEG-CONFIGURE.txt`; `build-ffmpeg.sh` was rewritten
   token-for-token (NDK clang/llvm-* tools, `--target-os=android`,
   `--disable-everything`, the five `--enable-*` libraries,
   `--enable-pic`); a clean-prefix rebuild at
   `/tmp/opencode/ffmpeg-parity/arm64-v8a` matches the shipped archive
   sizes to within a few hundred bytes (≤0.03%): libavutil 4,459,262 vs
   4,460,214 shipped; libavcodec 3,481,598 vs 3,482,166; libavformat
   2,421,162 vs 2,421,410; libswresample 569,154 vs 569,306; libswscale
   6,662,624 vs 6,662,888. ⚠️ PLACEHOLDER marker stays — remaining
   condition: [Tester] TODO 6 AAB re-check only (relink zip published
   ✅ round 18, digest-verified; checklist below). Exact
   in-app line pointing to the
   assets (use verbatim):
   `"FFmpeg notice + LGPL-2.1 text: assets/licenses/FFMPEG-NOTICE.txt and assets/licenses/LGPL-2.1.txt (source offer: NOTICE.md §5)."`
   **Relink-archive publication checklist** [Coordinator, with each
   release — parity rebuild DONE (round 15), so build the zip from
   script output matching the shipped `.so` exactly]:
   - One zip per release, e.g. `relink-vX.Y.Z-arm64-v8a.zip` (add ABIs
     when shipped), containing: (1) FFmpeg 8.0 archives:
     `libavcodec.a libavformat.a libavutil.a libswresample.a
     libswscale.a` (the `.a` files hold the `.o` members; plus our own
     release-build object files if the Coordinator's link check shows
     they are needed to relink); (2) mbedTLS 3.6.8 archives:
     `libmbedcrypto.a libmbedtls.a libmbedx509.a` (GPL-elected, §7 —
     published for reproducibility); (3) linking instructions: one
     README with the exact link line/order from the release build log,
     NDK version and configure flags (scripts below); (4) build scripts
     at that tag: `tools/android-deps/build-ffmpeg.sh` +
     `build-mbedtls.sh` (zip copies included for convenience);
     (5) licence texts: `LGPL-2.1.txt` + `FFMPEG-NOTICE.txt` +
     mbedTLS dual `LICENSE`, identical to `assets/licenses/`.
   - Where: **GitHub Release assets on this repo, attached to the same
     release tag as the app** (not a separate repo — the offer must be
     findable from the listing/tag); keep assets for published tags for
     at least the 3-year offer period above.
   - In-app pointer: keep the verbatim line above unchanged (`assets/licenses/FFMPEG-NOTICE.txt`
     already ships — TODO 4); the GitHub release notes link the zip.
   Status: ✅ **DONE** — zip published on GitHub Release v0.4.0 and
   digest-verified by Legal round 18 (sha256 `c89a5de2…`); ⚠️ PLACEHOLDER
   marker stays until TODO 6 passes.
   **Versioning rule (Legal round 23):** one zip per tagged release —
   `relink-<tag>-arm64-v8a.zip`, published as a GitHub Release asset on
   that tag at release time. Contents frozen at tag time: the 5 FFmpeg
   `.a` + 3 mbedTLS `.a` matching that tag's shipped `.so`, both build
   scripts (`build-ffmpeg.sh` + `build-mbedtls.sh` at that tag),
   `licenses/`, and a README whose 3-year validity runs from **that
   tag's** GitHub publication date. Superseded bundles stay untouched on
   old releases — never overwrite a published tag's bundle (a wrong
   pre-announcement upload may be replaced only with a Legal digest
   re-verify, as in round 18).
6. [ ] [Tester] Final check on the release AAB: licences screen shows the
   FFmpeg/LGPL texts, version number here matches the built archives.
   Preconditions: TODO 5 parity rebuild ✅ done (round 15) and relink
   zip published ✅ (round 18). Only then delete this ⚠️ PLACEHOLDER marker.

**Marker removal checklist** (Legal round 19 — remove the ⚠️ only when
every box is ticked; marker stays in place until then):

- [x] Parity rebuild DONE — script output = shipped archives (round 15;
  Coordinator executed, Legal verified sizes).
- [x] Relink zip published + verified — GitHub asset digest matches
  local zip `c89a5de2…` (round 18; Coordinator published, Legal
  re-downloaded and verified).
- [ ] **Tester TODO 6 PASS (only open item)** [Tester]: release AAB
  licences screen shows LGPL-2.1 + FFmpeg texts; version numbers here
  match the built archives; evidence filed with the release record.

Exact removal edit when all boxes pass: replace the heading line above
in this section,

> `### FFmpeg — LGPL-2.1-or-later, statically linked ⚠️ PLACEHOLDER`

with

> `### FFmpeg — LGPL-2.1-or-later, statically linked`

then delete this checklist and TODO 6's final sentence ("Only then
delete this ⚠️ PLACEHOLDER marker"). Nothing else in §5 changes.

### librtmp — LGPL-2.1

Vendored from OBS (`third_party/obs-studio/plugins/obs-outputs/librtmp/`);
its `COPYING` file is the **GNU Lesser General Public License v2.1**.
Ship the LGPL-2.1 text with the app and keep the libraries it covers
relinkable/replaceable (object files or dynamic link) for LGPL compliance.
Current Android build compiles librtmp with `CRYPTO=1` + `USE_MBEDTLS=1` (RTMPS capable, mbedTLS 3.6.8 pinned — see §7; plain RTMP unchanged, no
TLS). RTMPS/mbedTLS is cleared by the legal gate in §7 below (2026-12-15):
mbedTLS 3.6.x is dual-licensed and we take it under GPL-2.0-or-later.

## 6. Fill-in rule

When borrowing: delete blocks for components never copied; add each repo's
exact `LICENSE`/`NOTICE` text at the pinned commit; keep per-file headers
and change markers. When in doubt about a file's header, treat it as
clean-room only.

## 7. RTMPS legal gate — 2026-12-15 (v0.4.1, step 0)

**✅ GATE OPEN** — mbedTLS 3.6.x is dual-licensed, and we take it under its
**GPL-2.0-or-later** option, so it combines cleanly with our GPL-2.0-or-later
app (statically linked, no relicensing). The Coordinator may start the
RTMPS spike. (Private/internal spike use triggers no distribution duties in
any case; the conditions below bite at release.)

### What we verified (simple words)

1. mbedTLS 3.6.x is **not Apache-only**. Its `LICENSE` (branch
   `mbedtls-3.6`, latest 3.6.8) opens: *"Mbed TLS files are provided under a
   dual Apache-2.0 OR GPL-2.0-or-later license. This means that users may
   choose which of these licenses they take the code under."* Per-file
   headers say the same, e.g. `SPDX-License-Identifier: Apache-2.0 OR
   GPL-2.0-or-later`, `Copyright The Mbed TLS Contributors`.
2. **Our recorded choice: GPL-2.0-or-later.** We take our copy under the GPL
   option only. The Apache terms then do not apply to our copy, and there is
   no license clash to solve: GPL-2.0-or-later + GPL-2.0-or-later is one
   license, whole app stays GPL-2.0-or-later, static linking is just a
   normal GPL work-based-on-the-Program distribution (GPL §§2b/3: ship full
   corresponding source, which our GPL model already requires).

### Why the Apache-only worry was real, and why we don't need it

- If mbedTLS *were* Apache-2.0-only, statically linking it into a
  GPLv2-distributed binary would be a problem: Apache-2.0 §3 (patent licence
  terminates if you sue over patents) is treated by the FSF as a further
  restriction that GPLv2 §6 forbids — Apache-2.0 is GPLv3-compatible but
  **not GPLv2-compatible** for literal combining. The safe routes then would
  have been: (i) distribute the combined work under GPLv3-or-later terms
  (allowed only because our code and libobs are GPL-2.0-*or-later*, and only
  after auditing that no bundled component is GPL-2.0-only), or (ii) keep
  mbedTLS a separate, unmodified library — which reduces Apache duties but
  does **not** by itself cure GPLv2 combining incompatibility.
- None of that is needed here because the GPL option exists. Do **not** flip
  the build to an Apache-only mbedTLS configuration, and do not downgrade;
  keep `MbedTLS 3...<4` as OBS requires (`obs-outputs/CMakeLists.txt`).

### Obligations and release conditions (not spike blockers)

- ✅ Ship: GPL-2.0 text (already our `LICENSE`); keep every mbedTLS
  copyright/SPDX notice in its sources; keep the attribution block below in
  this file and in the in-app licenses copy.
- ✅ Ship unmodified, pinned mbedTLS 3.6.x (record exact version + tarball
  hash/commit in the build). If we ever patch mbedTLS files, mark each
  changed file with a prominent change notice + date (GPL §2a).
- ⚠️ Before release only: check mbedTLS's bundled `3rdparty/` components
  (they carry their own licenses) against the exact config we ship, and
  update §5/librtmp + Play Data-safety ("encryption in transit") when
  `CRYPTO` is flipped on. If GPL-2.0-or-later components are ever found to
  be GPL-2.0-*only* in the combined binary, stop and re-gate.

### Ready-to-paste mbedTLS attribution block

```text
--- Mbed TLS (https://github.com/Mbed-TLS/mbedtls) ---
Copyright The Mbed TLS Contributors
SPDX-License-Identifier: Apache-2.0 OR GPL-2.0-or-later

Mbed TLS files are provided under a dual Apache-2.0 OR GPL-2.0-or-later
license. This project has taken its copy of Mbed TLS 3.6.x under the
GPL-2.0-or-later option only, as recorded in NOTICE.md §7 (legal gate,
2026-12-15). The full GPL-2.0 text ships with this app (see LICENSE);
the full dual-license text ships with the Mbed TLS sources.
```

## 8. Borrowing from Keee7/OBS-for-Android — per-file checklist

Keee7/OBS-for-Android (https://github.com/Keee7/OBS-for-Android): its
repo-root `LICENSE` is bare GPLv2 text, so the "or later" grant comes only
from per-file SPDX headers (verified examples: `ObsForegroundService.java:1`,
`ObsCameraHost.java:1` carry `SPDX-License-Identifier: GPL-2.0-or-later`).
**Before copying any file from there, all five steps, in order:**

1. **Verify the header in that exact file** at the pinned commit:
   `SPDX-License-Identifier: GPL-2.0-or-later` present in the file itself.
   No header → do not copy (step 5).
2. **Keep the header** (SPDX line + copyright notice) at the top of our
   copy, and add a change note: `Modified from Keee7/OBS-for-Android
   @ <commit>; see NOTICE.md §8.`
3. **Pin the commit**: record the full upstream commit hash in our tree
   (commit message and/or the file's change note) — no floating branch copies.
4. **NOTICE credit**: add one line here per borrowed file, e.g.
   `` `ObsForegroundService.java` — portions from Keee7/OBS-for-Android
   @ <commit>, GPL-2.0-or-later (SPDX header retained in-file). ``
5. **Headerless = ideas-only, never copy** — this includes all of
   `deps-android/*.sh` (flags/versions there are build facts; reimplement
   any script ourselves). Same for Keee7's librtmp Android branch/comments:
   we ship our own clean-room patch (legal round 6, 2026-12-15), do not
   copy theirs verbatim.
