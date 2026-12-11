# Device test reports

Every claim in this repo is meant to be traceable to a machine it ran on. This file
records what ran on real hardware, who reported it, and what is still unproven.

## Report 3 — install failures and an EGL init failure (build 0.3.3)

Two devices, two unrelated causes, both addressed in 0.3.4.

### Samsung Galaxy J7 Prime — "problem while parsing the package"

The APK never installed, so nothing in it ran. Causes:

- build 0.3.3 required `minSdk 29` (Android 10); the J7 Prime tops out at Android 8.x,
  so the package manager refuses it;
- build 0.3.3 shipped `arm64-v8a` only. The J7 Prime is a 2016 device that runs a
  **32-bit** userspace on a 64-bit chip, so there was no matching ABI either.

Fix in 0.3.4: `minSdk 23` (Android 6.0) and both `arm64-v8a` and `armeabi-v7a` in the
APK. The preview path only needs EGL + GLES3, so it runs on that hardware; the Phase 2
engine will raise the minimum to 26 for AAudio.

### Redmi Pad SE — `eglInitialize failed (0x3008)`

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

Open question: 0.3.1 rendered on this tablet, so if 0.3.4 still fails at
`eglInitialize`, capture `adb logcat -s obsphone` — that distinguishes "the loader is
refusing both entry points" from "the app is holding a dead display from a previous
instance".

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
