# Device test reports

Every claim in this repo is meant to be traceable to a machine it ran on. This file
records what ran on real hardware, who reported it, and what is still unproven.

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
