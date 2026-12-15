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
**LGPL-2.1-or-later** (some components GPL — verify the build flags).

TODO before any release (legal to finish, do not ship with this TODO):
fill in exact FFmpeg version and library list; confirm the build was made
without `--enable-gpl` / `--enable-nonfree`; ship the LGPL-2.1 text and
FFmpeg's license files; provide the corresponding FFmpeg source and the
object files (or a relinkable build) so users can replace the statically
linked LGPL libraries and relink.

### librtmp — LGPL-2.1

Vendored from OBS (`third_party/obs-studio/plugins/obs-outputs/librtmp/`);
its `COPYING` file is the **GNU Lesser General Public License v2.1**.
Ship the LGPL-2.1 text with the app and keep the libraries it covers
relinkable/replaceable (object files or dynamic link) for LGPL compliance.
Current Android build compiles librtmp with `NO_CRYPTO=1` (plain RTMP, no
TLS). If RTMPS is later enabled, note mbedTLS 3.x is Apache-2.0 (ship its
license + NOTICE) — legal review required before flipping `NO_CRYPTO`.

## 6. Fill-in rule

When borrowing: delete blocks for components never copied; add each repo's
exact `LICENSE`/`NOTICE` text at the pinned commit; keep per-file headers
and change markers. When in doubt about a file's header, treat it as
clean-room only.
