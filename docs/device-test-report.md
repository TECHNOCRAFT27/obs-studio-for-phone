# Device test reports

Every claim in this repo is meant to be traceable to a machine it ran on. This file
records what ran on real hardware, who reported it, and what is still unproven.

## Engine milestones 1–4 are host-verified; milestone 4 awaits a device report

Phase 2 milestones 1–3 (`libobs` loads `libobs-gles`, effects compile to GLSL ES, an NV12
frame is drawn through `format_conversion.effect`) are verified on the development host's
Mesa EGL/GLES. Milestone 4 puts that engine in the app: `obs_display` now owns the preview
surface, `libobs` runs its own video thread on the phone, and `libobs-gles` presents to the
app's `ANativeWindow`.

Milestone 4 is **host-verified only**. The `gles_engine` test starts the real engine,
opens a display, renders the async test source through the video thread and counts five
frames; no phone was attached to `adb` while it was built, so the first engine claim on
hardware will be Report 6.

### What will become Report 6

| Field | Value |
|---|---|
| Build | `0.3.6` (debug-signed engine APK) |
| Device | Xiaomi Redmi Pad SE (expected, `arm64-v8a`) |
| Action | install `0.3.6`, open **OBS Phone**, wait for the status line, rotate, background and return |
| Expected | the colour-bar test pattern is drawn by `libobs` (not the Phase 1 renderer), the status line says "libobs engine", and the picture survives rotation without recompiling shaders |

Nothing below this point should be read as proof that the engine runs on a phone.


## Report 5 — Redmi Pad SE, build 0.3.5: rotation black screen fixed

| Field | Value |
|---|---|
| Reported | 2026-12-11 |
| Build | `0.3.5` (`obs-phone-0.3.5.apk`, debug-signed) |
| Device | Xiaomi Redmi Pad SE (tablet, `arm64-v8a`) |
| Action | install 0.3.5 over 0.3.4 → open **OBS Phone** → tap **Test pattern** → rotate the tablet |
| Result | **pass** — the picture returns after rotation, without tapping the button |

### What this settles

- The two rotation defects described in Report 4 are fixed on the device that reported
  the black screen: the delayed redraw lands on a surface the window has accepted, and a
  stale `surfaceDestroyed` no longer detaches the live window.
- This closes the last Phase 1 device issue. Phase 2 may now assume a stable preview
  surface through rotation.

### What it does not prove yet

- No screenshot or GPU string was attached, so the colour/motion checks still rest on the
  earlier human report, not a pixel comparison.
- Backgrounding/returning and repeated rapid rotations were not exercised in this run.

## Report 4 — Redmi Pad SE, build 0.3.4: renderer works, rotation needed a tap

| Field | Value |
|---|---|
| Reported | 2026-12-11 |
| Build | `0.3.4` (`obs-phone-0.3.4.apk`, debug-signed) |
| Device | Xiaomi Redmi Pad SE (tablet, `arm64-v8a`) |
| Action | install over the old build → open **OBS Phone** → tap **Test pattern** |
| Result | **pass** — colour bars render, the black box moves on every tap, the GPU status line is visible |
| GPU line | a GPU name is shown (exact string not captured) |
| Rotation | **fail** — the screen goes black after rotating; tapping **Test pattern** brings the picture back |

### What this settles

- Report 3's Redmi failure is closed: the EGL display-handle fix in 0.3.4 works on the
  device that reported `0x3008`. This is the first time the app has drawn the *correct*
  picture on this hardware, not just something.
- Colour order is right to the eye (white, yellow, cyan, green, magenta, red, blue, black),
  and the box moves between frames, so NV12 upload, the BT.709 matrix and the per-frame
  offset are all behaving. This is a human check, not a pixel comparison against the
  reference; the host `renderer_golden` test is still the only numeric check.
- `nativeGlInfo()` returns real driver strings on this device, so the status line is live.

### What the rotation bug was (fixed in 0.3.5)

Android reports the new surface size while the window is still committing its new
buffers. The app drew exactly one frame at that moment, the compositor discarded it, and
because the preview is a still image nothing drew again — so the screen stayed black
until a tap produced a later frame.

Two defects, one visible symptom:

1. **One-shot redraw.** `surfaceChanged` drew once. It now draws at 0 ms, 120 ms and
   400 ms after a surface change, so a dropped frame is followed by one the window has
   accepted. No tap, no timer loop, no battery cost.
2. **Stale destroy could kill a live surface.** Rotation can deliver
   `surfaceDestroyed(old)` *after* `surfaceCreated(new)`. The old code detached
   unconditionally, so a late callback could tear down the display the new surface had
   just attached. `nativeDetachSurface(surface)` now compares the window and ignores
   stale surfaces.

The resize/attach decision also became explicit: the same `Surface` means resize,
a different one means attach. Previously every change preferred resize, which cannot
recover a replaced window.

Rotation on 0.3.5 is **confirmed fixed on the device** — see Report 5.

### Samsung Galaxy J7 Prime — deferred

**Deferred by decision on 2026-12-11.** The install fix (`minSdk 23`, `armeabi-v7a`) was
built for this phone, but no run has been reported on 0.3.4 or 0.3.5, and it is not a
Phase 2 blocker. It stays in the support matrix as the low-end / 32-bit reference device;
record a report here before claiming support for it.

| Field | Value |
|---|---|
| Model | Samsung Galaxy J7 Prime (2016, `SM-G610F/DS` class) |
| SoC | Exynos 7870 Octa, 64-bit CPU |
| Userspace | **32-bit** — installs the `armeabi-v7a` slice |
| GPU | Mali-T830 MP1; expected to expose GLES 3.x (to be confirmed on device) |
| OS | shipped Android 6.0.1, upgradable to 8.1 Oreo |
| Why it matters | the cheapest/oldest target: Android 8, 32-bit, small RAM |
| APK gate | `minSdk 23`, `armeabi-v7a` present, `glEsVersion 0x00030000` required |

What must be captured when it is tested: exact Android version, GPU string from the app,
whether the APK installs, and whether the test pattern renders. Until then this phone is
**unverified**, not supported.

## Report 3 — install failures and an EGL init failure (build 0.3.3)

Two devices, two unrelated causes, both addressed in 0.3.4.

### Samsung Galaxy J7 Prime — "problem while parsing the package"

The APK never installed, so nothing in it ran. Causes:

- build 0.3.3 required `minSdk 29` (Android 10); the J7 Prime tops out at Android 8.x,
  so the package manager refuses it;
- build 0.3.3 shipped `arm64-v8a` only. The J7 Prime is a 2016 device that runs a
  **32-bit** userspace on a 64-bit chip, so there was no matching ABI either.

Fix in 0.3.4: `minSdk 23` (Android 6.0) and both `arm64-v8a` and `armeabi-v7a` in the
APK, so the package manager accepts it. Whether it then renders depends on that device's
GLES 3.0 driver; the APK declares `glEsVersion 0x00030000` as a required feature, so an
unsupported device is rejected up front rather than drawing garbage. Install and render
on the J7 Prime are **still unreported**.

### Redmi Pad SE — `eglInitialize failed (0x3008)`

**Closed in 0.3.4** — see Report 4: the tablet renders the test pattern on that build.

`0x3008` is `EGL_NOT_INITIALIZED`: `eglInitialize()` refused the display handle that
`eglGetPlatformDisplayEXT(EGL_PLATFORM_ANDROID_KHR, ...)` returned. The same device
rendered on 0.3.1, so this is a bad display handle, not a broken GPU.

The old code only fell back to `eglGetDisplay(EGL_DEFAULT_DISPLAY)` when the handle was
`EGL_NO_DISPLAY`; a handle that is non-null but fails to initialise skipped the fallback
entirely.

Fix in 0.3.4:

- initialise the platform display, and **on failure** retry through
  `eglGetDisplay(EGL_DEFAULT_DISPLAY)` — same display, different entry point;
- one retry of the whole display creation in the bridge, because `EGL_NOT_INITIALIZED`
  is often transient just after a resume;
- the status line now names the path and the code, e.g.
  `eglInitialize failed (0x3008) via eglGetPlatformDisplayEXT(EGL_PLATFORM_ANDROID_KHR)`,
  so the next report says which door failed.

Result: `0x3008` came from a non-null display handle that EGL refused to initialise, and
the old fallback only ran for `EGL_NO_DISPLAY`. 0.3.4 retries the default display instead;
the tablet then rendered (Report 4), which confirms the diagnosis.

## Report 2 — phone, build 0.3.2: surface attach failed

| Field | Value |
|---|---|
| Reported | 2026-12-11 |
| Build | `0.3.2` |
| Device | a phone (model not captured — please add it) |
| Symptom | status line said `surface attach failed` (or `no display attached`) and tapping **Test pattern** had no effect |
| Result | **fail** — fixed in 0.3.3 |

### Cause

Two defects in the JNI bridge, neither of them in the renderer:

1. `surfaceCreated` can hand over a surface whose size is still `0×0`. That size went
   straight into `mobile_display_create()`, which rejected it, so no display was ever
   created.
2. After a failed attach, `surfaceChanged` only called `nativeResizeSurface()`. That
   function needs an existing display, so it kept failing — the app could never recover,
   which is why the button looked dead.

The tablet run in Report 1 took the other path: it happened to report a laid-out surface,
so it worked.

### Fix (0.3.3)

- The bridge falls back to `ANativeWindow_getWidth/Height` when the reported size is 0.
- `surfaceChanged` retries a full attach when no display exists.
- The EGL layer records the failing call (`mobile_egl_last_error()`), and the status line
  and logcat (`obsphone`) show it, so the next failure names the exact EGL error.
- Config negotiation retries without an alpha channel for drivers that refuse it.

Report 2 is closed when a phone shows the bars on build 0.3.3.

## Report 1 — Redmi Pad SE, build 0.3.1

| Field | Value |
|---|---|
| Reported | 2026-12-11 |
| Build | `0.3.1` (`obs-phone-0.3.1.apk`, debug-signed) |
| Device | Xiaomi Redmi Pad SE (tablet, `arm64-v8a`) |
| OS | Android 10+ (exact version not captured — please add it) |
| Action | installed the APK, opened **OBS Phone**, tapped **Test pattern** |
| Result | **Test pattern renders — yes** |
| GPU line (`nativeGlInfo`) | not captured — please add it |
| Colour order / motion | not captured — please add a photo |

### What this proves

The whole Phase 1 preview path runs on a phone GPU:

1. Kotlin loads `libobsphone.so` and `nativeAttachSurface` takes the `SurfaceView`.
2. EGL creates a window surface from the `ANativeWindow` on the engine thread.
3. The GLSL ES 3.0 shaders in `gfx/gles-renderer.c` compile and link on a mobile
   driver (not just Mesa on the dev host).
4. The NV12 textures upload with padded strides and the quad draws into the default
   framebuffer, so `eglSwapBuffers` presents a real frame.
5. The status line reports a GPU, which means `mobile_display_egl_version()` and
   `..._renderer()` returned real driver strings.

Exit-gate item 4 of `phase-1.md` ("Android debug APK builds with the NDK and shows the
test pattern on screen") is **passed**.

### What it does not prove yet

- Colour correctness on that GPU. The host test allows ±20 per channel; the device
  frame has not been compared against the bars, so a channel swap or a range bug would
  still be invisible.
- Frame-to-frame motion (the marching box) and rotation behaviour.
- Latency, memory, thermal behaviour (the numbers promised in `phase-1.md`).
- Anything Camera2/AAudio: those are compiled out of the preview build and need
  libobs for Android (Phase 2).

### How to fill the gaps

On the tablet, with the app open:

1. Take a screenshot (Power + Volume Down) and attach it to an issue, or paste it in
   chat. A screenshot is better than a photo here — it has no glare or keystone.
2. Read the small grey line under "Test pattern" and copy it verbatim, e.g.
   `OpenGL ES 3.2 | Adreno 610`.
3. Tap the button 5 times and say whether the black box moves each time.
4. Rotate the tablet once and say whether the pattern comes back (it should redraw on
   the new surface).

## How to add another report

Copy the table above, change the fields, and add a `Report N` heading. Keep the
"what this proves / what it does not" split honest: a green test does not cover the
tests that were not run.
