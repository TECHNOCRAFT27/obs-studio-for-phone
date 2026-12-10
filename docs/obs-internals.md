# OBS Studio internals — what the local 33.0.3 install actually contains

This is the study that the phone plan is built on. Everything below was read from the
installed OBS 33.0.3 artifacts and the installed public headers, not from memory.

## 1. Evidence and method

### Local artifacts

| Artifact | Details |
|---|---|
| `/usr/bin/obs` | 5.4 MB, ELF x86-64, SHA-256 `d0509781edabbf6b22a7f6aa88ac5106fda9a48257caacba09f606fa53296d0e` |
| `/usr/lib/libobs.so.30` | 1.1 MB core engine, **1057 exported `obs_*` symbols** |
| `/usr/lib/libobs-frontend-api.so.30` | Qt-coupled frontend helper API |
| `/usr/lib/libobs-opengl.so.30` | OpenGL/EGL graphics backend (imports `egl*` and GLX) |
| `/usr/lib/obs-modules/core/` | 25 plugin modules (capture, encoders, outputs, filters, transitions, services, browser, websocket) |
| `/usr/include/obs/` | Public C API headers, 14,702 lines total |
| `/usr/share/obs/libobs/*.effect` | Built-in effect/shader sources (solid, color, opaque, scale, deinterlace, …) |

### REA results

- `open_binary("/usr/bin/obs")` → ELF, x86_64, SHA-256 above.
- `inspect_binary_hardening` → PIE, NX, full RELRO, stack protector, FORTIFY, CET IBT/SHSTK enabled; stripped (no `SHT_SYMTAB`). The shipped frontend is built with normal distro hardening.
- Deep decompilation was **not** available in this session: Ghidra is not configured
  (`GHIDRA_INSTALL_DIR` unset, no Java), Hopper/IDA/Kuna are not configured, and
  `inspect_binary_layout` needs `REA_PWNTOOLS_PYTHON` with pwntools/pyelftools/Unicorn.
  The architecture below therefore comes from the **public ABI**, the **dynamic symbol
  table**, the **module inventory**, and the installed headers. If Ghidra 12.x is pointed at
  the environment later, the high-value functions to decompile are listed in §10.

### What the symbol table says about the core

Exported `obs_*` symbols by prefix (top groups):

```
160 source        81 property       61 encoder       26 service
156 data          75 output         36 hotkey        26 canvas
 67 sceneitem     25 transition     24 scene         13 fader
 10 display        8 volmeter
```

That is the real shape of libobs: **source-centric**, with data/properties, scenes,
encoders/outputs, and a comparatively small display/canvas surface.

## 2. Process and module topology

OBS is two layers:

```
obs (Qt 6 Widgets application)          obs-frontend-api (Qt helpers)
        │                                      │
        └──────────────┬───────────────────────┘
                       ▼
                 libobs.so.30  (engine; no UI dependency)
                       │ loads at runtime
        ┌──────────────┼───────────────────────────┐
        ▼              ▼                           ▼
 libobs-opengl    obs-modules/core/*.so     libobs-scripting
 (GLX/EGL)        (25 modules)              (Lua/Python)
```

- The frontend links `Qt6Widgets`, `Qt6Gui`, `Qt6Svg`, `Qt6Xml`, `Qt6Network`, `Qt6DBus`,
  FFmpeg, curl, mbedTLS, and Python. **None of that UI stack is reusable on a phone.**
- `libobs` itself links FFmpeg (`avcodec`, `avformat`, `swscale`, `swresample`), jansson,
  zlib, X11/xcb, PulseAudio, GIO, Wayland and xkbcommon on this Linux build. The mobile
  build must cut X11/Wayland/Pulse/GIO and replace them with platform backends.
- Modules are ordinary shared objects with `obs_module_load`, `obs_module_set_pointer`,
  `obs_module_ver`, and optionally `obs_module_unload` / `obs_module_post_load`. They
  register objects via `obs_register_source_s`, `obs_register_output_s`,
  `obs_register_encoder_s`, `obs_register_service_s`.
- On mobile, dynamic plugin loading is a liability (iOS forbids unsigned dynamic code;
  Android store policy and ABI packaging add friction). **Compile a fixed registration
  table into the app** instead of copying the desktop `.so` model.

## 3. Object model

### Context / lifecycle

```c
bool obs_startup(const char *locale, const char *module_config_path,
                 profiler_name_store_t *store);
bool obs_reset_video(struct obs_video_info *ovi);
bool obs_reset_audio2(const struct obs_audio_info2 *oai2);
void obs_shutdown(void);
```

`obs_video_info` is the single most important mobile configuration point:

```c
struct obs_video_info {
    const char *graphics_module;   // "libobs-opengl" on desktop
    uint32_t fps_num, fps_den;
    uint32_t base_width, base_height;     // scene compositing size
    uint32_t output_width, output_height; // encoder/record size
    enum video_format output_format;      // NV12/I420/RGBA...
    uint32_t adapter;
    bool gpu_conversion;
    enum video_colorspace colorspace;     // BT.709 etc.
    enum video_range_type range;          // partial/full
    enum obs_scale_type scale_type;       // bicubic/lanczos...
};
```

The graphics backend is selected by name at runtime (`gs_create` → `os_dlopen` of
`libobs-opengl`). That is the seam a phone port must use.

### Sources, scenes, transitions

- `obs_source_info` is the plugin contract. Required: `id`, `type`, `output_flags`,
  `get_name`, `create`, `destroy`, and `get_width`/`get_height` for synchronous video.
  Optional callbacks include `get_defaults2`, `get_properties2`, `update`, `activate`,
  `deactivate`, `show`, `hide`, `video_tick`, `video_render`, `filter_video`,
  `filter_audio`, `enum_active_sources`, `save`, `load`, and input callbacks
  (`mouse_click`, `mouse_move`, `mouse_wheel`, `focus`, `key_click`).
- Output flags select the data path: `OBS_SOURCE_VIDEO`, `OBS_SOURCE_AUDIO`,
  `OBS_SOURCE_ASYNC`, `OBS_SOURCE_ASYNC_VIDEO`, `OBS_SOURCE_CUSTOM_DRAW`,
  `OBS_SOURCE_INTERACTION`, `OBS_SOURCE_COMPOSITE`, `OBS_SOURCE_SUBMIX`, etc.
- Asynchronous capture sources push frames with `obs_source_output_video2(source, &frame)`
  using `struct obs_source_frame2` (planes, linesize, timestamp, `video_format`,
  `video_range_type`, color matrix, HDR `trc`, flip). Audio uses
  `obs_source_output_audio` with `struct obs_source_audio` (planes, frames, speaker layout,
  audio format, sample rate, timestamp).
- Scenes are sources of type `OBS_SOURCE_TYPE_SCENE`. Items are `obs_sceneitem_t` with
  position, rotation, scale, alignment, bounds/crop, ordering, locking, visibility,
  blending mode, and per-item show/hide transitions. Useful calls include
  `obs_scene_create`, `obs_scene_add`, `obs_sceneitem_set_info2`,
  `obs_sceneitem_set_order`, `obs_sceneitem_set_bounds`, `obs_sceneitem_get_crop`.
- Transitions are sources too. `obs_transition_start(transition, mode, duration_ms, dest)`
  drives cut/fade/stinger/swipe/etc.
- OBS 33 has **canvases** (`obs_canvas_*`): an abstraction above scenes that allows
  multiple independent video canvases. The phone app can start with one canvas.

### Encoders

`obs_encoder_info` requires:

```c
const char *id;
enum obs_encoder_type type;   // video or audio
const char *codec;            // "h264", "aac", ...
const char *(*get_name)(void *type_data);
void *(*create)(obs_data_t *settings, obs_encoder_t *encoder);
void (*destroy)(void *data);
bool (*encode)(void *data, struct encoder_frame *frame,
               struct encoder_packet *packet, bool *received_packet);
```

Optional: `get_frame_size` (audio), `get_defaults2`, `get_properties2`, `update`,
`get_extra_data` (SPS/PPS), `get_sei_data`, `get_audio_info`, `get_video_info`,
`encode_texture` / `encode_texture2` (Windows shared-texture path), and `caps`
(`OBS_ENCODER_CAP_DYN_BITRATE`, `OBS_ENCODER_CAP_PASS_TEXTURE`, `OBS_ENCODER_CAP_SCALING`, …).

Timebase fact verified from upstream `libobs/obs-encoder.c`: for video the encoder timebase
is **`fps_den / fps_num`** (audio: `1 / sample_rate`), and libobs stamps the packet timebase
itself (`pkt.timebase_num = encoder->timebase_num * frame_rate_divisor`). An encoder plugin
should put `frame->pts` into `packet->pts` in those frame units, not invent its own timebase.

### Outputs and services

`obs_output_info` has two data paths:

- **raw**: `raw_video` / `raw_audio` / `raw_audio2` callbacks, or
- **encoded**: `encoded_packet` callback.

Flags: `OBS_OUTPUT_VIDEO`, `OBS_OUTPUT_AUDIO`, `OBS_OUTPUT_ENCODED`, `OBS_OUTPUT_SERVICE`,
`OBS_OUTPUT_MULTI_TRACK`, `OBS_OUTPUT_CAN_PAUSE`. Limits are 6 audio and 10 video encoders.
A service (`obs_service_info`, `obs_service_t`) supplies the protocol/URL/auth settings.
This is exactly the abstraction a phone app needs for "stream" vs "record".

### Data, properties, persistence

- `obs_data_t` is a JSON-backed variant (jansson) with defaults, arrays, and object refs.
- `obs_properties_t` is a UI-agnostic form model: bool/int/float/text/list/color/font/path/
  editable-list/button/group. A mobile UI can render this generically, which is a large
  amount of UI for free.
- Scene collections are JSON; profiles/config are INI-like (`config-file` in `util/`).
  The engine already has `obs_save_sources` / `obs_load_sources`; the frontend adds
  collection/profile management on top.

### Displays and views

`obs_display_create(const struct gs_init_data *graphics_data, uint32_t background_color)`
plus `obs_display_add_draw_callback`, `obs_display_resize`, `obs_display_set_enabled`.
`gs_init_data` carries a `gs_window`, which is a platform union: `HWND` on Windows,
`id`/`display` on Linux, an Objective-C `view` on Apple. **Android/iOS need a native-window
variant** (see `docs/mobile-api-mapping.md`).

### Threading

- Graphics work must be wrapped in `obs_enter_graphics()` / `obs_leave_graphics()`.
- `obs_queue_task(OBS_TASK_GRAPHICS | OBS_TASK_UI | OBS_TASK_AUDIO | OBS_TASK_DESTROY, …)`
  marshals work onto engine threads; `obs_in_task_thread` tests the current thread.
- `obs_add_tick_callback` and `obs_add_main_render_callback` are frontend-friendly hooks.
- `obs_add_raw_video_callback` / `obs_add_raw_audio_callback` expose the final mixed
  streams — useful for a mobile preview or a custom encoder path.

## 4. Plugin inventory and mobile relevance

Installed modules (`/usr/lib/obs-modules/core/`):

| Module | Desktop role | Phone decision |
|---|---|---|
| `obs-outputs` | RTMP/RTMPS, SRT output, replay buffer, virtual cam | **Keep RTMP/SRT**; drop virtual cam/replay in v1 |
| `obs-ffmpeg` | FFmpeg encoders, muxer/recording, media source | **Keep muxer + media file decoding**; platform encoders replace FFmpeg video encode |
| `obs-x264` | Software H.264 | Drop for v1 (battery/licensing); optional arm64 fallback later |
| `obs-nvenc`, `obs-qsv11` | NVIDIA/Intel hardware encode | Drop (desktop-only) |
| `obs-webrtc` | WHIP output via libdatachannel | Defer to v1.1 |
| `obs-websocket` | Remote control API | Defer to v1.1 (or a smaller local API) |
| `obs-browser` | CEF browser source | **Drop** (CEF unavailable on iOS; heavy on Android) |
| `obs-vst` | VST audio plugins | Drop |
| `obs-filters` | Noise suppression, chroma key, color correction, crop, gain, etc. | **Keep a subset** |
| `obs-transitions` | Fade, cut, swipe, slide, stinger, luma wipe | Keep fade/cut/stinger subset |
| `image-source` | PNG/JPG source | Keep |
| `text-freetype2` | FreeType text source | Keep (bundle a font + freetype/harfbuzz) |
| `rtmp-services` | Twitch/YouTube/etc. service presets (JSON) | Keep the JSON, simplify the UI |
| `linux-*`, `decklink*` | Linux capture/audio/Decklink | Drop |
| `obs-libfdk` | FDK AAC | Optional; platform AAC preferred |
| `frontend-tools` | Desktop UI tools | Drop |

## 5. Desktop assumptions that break on a phone

1. **Window system**: X11/Wayland/GLX window creation and `gs_window` handles. Replace
   with `ANativeWindow`/EGL on Android and `CAMetalLayer`/`UIView` on iOS.
2. **Graphics**: desktop OpenGL 3.3+/GLSL 330 and Windows D3D11. Phones need **GLES 3.x**
   (Android) and **Metal** (iOS, or GLES as a short-term bridge).
3. **Effect language**: `.effect` files are HLSL-like and compiled to desktop GLSL. GLES
   needs `#version 300 es`, precision qualifiers, `in/out`, `texture()` instead of
   `texture2D()`, and no `gl_FragColor`/`gl_FragData`. This is one of the largest port tasks.
4. **Dynamic modules**: desktop `.so` plugin discovery. Mobile apps must statically
   register a fixed module set.
5. **Qt frontend**: all UI, theme, docks, projectors, hotkeys, drag/drop, and the
   `obs-frontend-api` (`obs_frontend_get_main_window` returns a `QWidget` pointer as
   `void *`) are unusable. Write a native UI.
6. **Keyboard/mouse**: `obs_source_info` input callbacks and `obs-hotkey_*` are
   keyboard/mouse-shaped; map to touch, gestures, and hardware media keys where sensible.
7. **Desktop capture**: X11/Windows/macOS window and monitor capture, V4L2/DirectShow/
   AVFoundation inputs. Replace with Camera2/AVFoundation and MediaProjection/ReplayKit.
8. **Audio**: PulseAudio/ALSA/WASAPI/CoreAudio. Replace with AAudio/AudioRecord and
   AVAudioEngine; internal-audio capture is a platform permission feature.
9. **Filesystem**: unrestricted paths and config dirs. Replace with app sandbox dirs,
   scoped storage/MediaStore, and iOS Files/Photos.
10. **Process lifetime**: desktop app runs until closed. Mobile needs foreground services,
    audio sessions, thermal policy, and interruption handling.

## 6. What is genuinely reusable

- Scene graph, groups, scene items, transforms, bounds/crop, ordering, visibility.
- Filters (video/audio) and transitions, including the async filter contract.
- `obs_data` JSON model, properties model, scene collection save/load.
- Encoder/output/service contracts and the encoded-packet pipeline.
- RTMP output, FLV muxing, FFmpeg muxing/recording, SRT output.
- The video/audio mixing, resampling, format conversion, volmeters/faders.
- Effect files and the material/shader abstraction (after GLES translation).
- The `obs_source_info` model for capture sources: it maps cleanly to a mobile camera or
  screen grabber.

## 7. Consequences for a phone port

- **Keep libobs as the engine.** Rewriting the scene/filter/output model would cost more
  than porting it and would lose OBS scene-collection compatibility.
- **The port is mostly platform backends + renderer + UI**, not a new engine.
- **Renderer first** is the critical path: without a working GLES (or Metal) backend
  nothing previews or encodes.
- **Static module registration** keeps iOS legal and Android packaging simple.
- **Hardware encoders are the only sensible v1 path**; software x264 would drain battery
  and complicate licensing.
- **Android-first** de-risks screen capture, internal audio, background execution, and
  distribution; iOS has harder platform limits and a GPL/App Store conflict to resolve.

## 8. Scaling expectations from the study

- 1057 exported core functions is a large ABI, but the phone app only needs a small
  orchestration subset (~120 calls). The rest is used internally or by plugins.
- The 25 desktop modules collapse to roughly 8 mobile modules plus 4 mobile-only backends.
- Most mobile-specific code sits behind the existing `obs_source_info`, `obs_encoder_info`,
  and `obs_output_info` contracts; that is the main reason this plan is tractable.

## 9. REA follow-ups (decompiled)

Ghidra 12.2 + REA 6.10.1 were configured on the development host; the results are in
[`rea-findings.md`](rea-findings.md). Setup and reproduction steps are in
[`rea-setup.md`](rea-setup.md).

Decompiled and verified against `libobs.so.30` / `libobs-opengl.so.30`:

- `obs_source_output_video2` (0x7ee50) / `obs_source_output_audio` (0x7f690) — format
  guard, stack copy, resampler creation, `os_gettime_ns()` timestamps.
- `obs_output_initialize_encoders` (0x5a310) / `obs_output_begin_data_capture`
  (0x57ee0) / `obs_output_end_data_capture` (0x59de0) — startup order and teardown.
  **`obs_encoder_initialize` / `obs_encoder_start` are not exported in 33.0.3**; use the
  output entry points instead.
- `obs_display_create` (0x34450) / `obs_display_resize` (0x31b80) — `gs_swapchain_create`
  from `gs_init_data`; resize only records the size.
- `obs_transition_start` (0x72d90) — active-child activation.
- `obs_init_module` (0x4c5d0) / `obs_open_module` (0x4d610) — `os_dlopen`/`os_dlsym`
  discovery, already replaced by the static registry.
- `device_create` / `device_swapchain_create` in `libobs-opengl` — the module already
  contains an EGL/Wayland path (`eglGetPlatformDisplay`, `eglCreateWindowSurface`), but
  effects are compiled as desktop GLSL **`#version 330`** with no `300 es` branch.

Still open: `rtmp_output` reconnect/backoff in `obs-outputs`, and the GLSL parser itself
(the `device_*shader_create` path funnels into one internal compile function).


## 10. Bottom line

OBS 33.0.3 is a mature, source-centric engine with clean plugin contracts and a
well-isolated graphics seam. The desktop frontend is disposable for a phone product, the
platform capture layers must be replaced, and the renderer must be ported to GLES/Metal.
The scene/filter/output/data core is worth keeping and is the foundation of this plan.
