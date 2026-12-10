# REA / Ghidra findings — libobs 33.0.3

Deep-analysis notes from the installed OBS binaries, produced with REA 6.10.1 + Ghidra 12.2
on the host. Setup is in [`rea-setup.md`](rea-setup.md).

Targets analysed:

| File | SHA-256 |
|---|---|
| `/usr/lib/libobs.so.30` | `a73e54250d944096414727d4f8f39f8499e603c8eb7037a66b794c272ca53c59` |
| `/usr/lib/libobs-opengl.so.30` | `57527f7f50b72f7815283e42ab8af182c9d6fc29b43462b8c423d971a25d905d` |

Pseudocode below is Ghidra output, not original source. Addresses are from `nm -D`.

## 1. `obs_source_output_video2` — 0x7ee50

It is a thin guard, not the queue itself:

- returns immediately unless the source is async-active (`*(long *)(source + 0x800) == 0`);
- validates the frame format: for format `0` it checks `video_format` against a bitmask
  (`0x1fff43e >> fmt`), for format `2` it requires an HDR/format-2 path;
- copies the whole `obs_source_frame2` into a stack local and forwards it to the shared
  internal output routine at `0x17e1c0`.

Mobile implication: the mobile source should set `OBS_SOURCE_ASYNC_VIDEO` and call
`obs_source_output_video2` with a fully populated `obs_source_frame2` (timestamps in ns,
`range`/`color_space`/`format` set). Format validation happens before our code is reached,
so an unsupported platform format fails silently at the API boundary.

## 2. `obs_source_output_audio` — 0x7f690

- creates a resampler when the incoming audio info differs from the source's configured
  format (`blog(100, "creation of resampler failed")` on failure);
- takes the source audio mutexes and stamps frames from `os_gettime_ns()`.

Mobile implication: AAudio can deliver 48 kHz stereo, but capture devices may hand back
44.1 kHz; let libobs resample rather than resampling in JNI. Timestamps come from the
engine clock, not from `AAudioStream_getTimestamp`.

## 3. `obs_output_initialize_encoders` — 0x5a310

- locks the output, verifies it is in the initialised state;
- iterates the video/audio encoder slots and calls the internal
  `obs_encoder_initialize_internal` for each;
- logs `encoder '%s' has no media set` when a slot is not configured.

Note: **`obs_encoder_initialize` / `obs_encoder_start` are not exported in 33.0.3.**
`nm -D` shows 61 `obs_encoder_*` symbols but no start/initialize; encoder startup is
reached through `obs_output_start` → `obs_output_initialize_encoders` →
`obs_output_begin_data_capture`. The §9 target list should use the output entry points.

## 4. `obs_output_begin_data_capture` — 0x57ee0

- checks the output's capture state and the paired encoders;
- takes encoder locks (`obs_encoder_get_weak_encoder`) and applies the configured
  delay / "preserve on disconnect" policy, logging the delay in seconds;
- wires the video conversion and packet paths before signalling the output.

Mobile implication: preserve this ordering. Do not start MediaCodec before
`obs_output_start` has initialised encoders, or the first packets have no timebase.

## 5. `obs_output_end_data_capture` — 0x59de0

A one-line wrapper: `FUN_00159730(output, 1)`. Teardown lives in the shared internal, so
mobile code only needs `obs_output_stop` / `obs_output_end_data_capture` and must drain
the encoder queue before releasing the surface.

## 6. `obs_display_create` — 0x34450

- allocates a 0xa0-byte `obs_display_t`;
- enters the global graphics context (`gs_enter_context(obs->graphics)`);
- creates a swap chain from the caller's `gs_init_data` via `gs_swapchain_create`;
- inserts the display into the global list under the graphics mutex;
- destroys the display if the swap chain fails.

`obs_display_resize` (0x31b80) only stores the new width/height under the display mutex;
the swap chain is resized later on the render thread. Mobile implication: pass an
`ANativeWindow`/`EGLSurface` through `gs_init_data` and call `obs_display_resize` on
surface changes, never recreate the display from the UI thread.

## 7. `obs_init_module` — 0x4c5d0 and `obs_open_module` — 0x4d610

`obs_open_module` is the dynamic loader: `os_dlopen(path)`, then `os_dlsym` for
`obs_module_load`, `obs_module_set_pointer`, `obs_module_ver`, `obs_module_unload`,
`obs_module_post_load`, `obs_module_set_locale`, `obs_module_get_string`, and the
name/description/author getters. `obs_init_module` only invokes the stored
`module->load` function pointer under a profiler scope.

Mobile implication: this is exactly the layer to bypass. The static registry in
`core/module-registry.c` replaces `os_dlopen`/`os_dlsym` with direct calls to the same
`obs_module_load` entry points, which keeps module code unchanged.

## 8. `obs_transition_start` — 0x72d90

- locks the transition mutex, resolves the target source and takes a reference;
- calls `obs_source_add_active_child(transition, source)` so the destination ticks during
  the transition;
- stamps the start with `os_gettime_ns()` and signals `transition_start`.

No desktop-only assumption; the same path works on mobile.

## 9. `libobs-opengl` already has an EGL path

`device_create` in `/usr/lib/libobs-opengl.so.30` logs `Using EGL/Wayland` next to the
GLX path, and the module imports `eglGetPlatformDisplay`, `eglCreateWindowSurface`,
`eglCreatePbufferSurface`, `eglCreateImage`, `eglCreateSync` and `eglSwapBuffers`.
`device_swapchain_create` wraps `gl_platform_init_swapchain` and logs
`device_swapchain_create (GL) failed`.

Shader strings, however, show the compiler emits desktop **`#version 330`** and there is
no `300 es` branch. So the Android work is not "write a renderer from scratch":

1. add an Android/EGL platform branch that builds an `EGLDisplay` from the
   `ANativeWindow` and creates the window surface;
2. teach the effect compiler to emit `#version 300 es` with precision qualifiers for
   GLES 3;
3. keep the existing device/swapchain/effect abstractions.

This confirms the Phase 1 plan and narrows `libobs-gles` to a platform + shader-language
layer rather than a full `graphics_t` rewrite.

## Reproduce

```sh
export GHIDRA_INSTALL_DIR=~/.local/opt/ghidra-12.2
export JAVA_HOME=~/.local/opt/jdk-25

rea decompile /usr/lib/libobs.so.30 --procedure obs_source_output_video2 --provider ghidra
rea decompile /usr/lib/libobs.so.30 --procedure obs_output_initialize_encoders --provider ghidra
rea decompile /usr/lib/libobs-opengl.so.30 --procedure device_create --provider ghidra
```

For repeated queries, `open_binary` in REA MCP keeps the analysed program in the session,
so later `procedure_pseudo_code` calls return in seconds instead of re-importing.
