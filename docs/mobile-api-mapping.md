# Mobile API mapping and code sketches

This document turns the plan into concrete interfaces. It is a design sketch, not
compiled code. Names and signatures follow the installed OBS 33.0.3 headers.

## 1. Desktop → phone mapping

| Desktop OBS | Phone replacement | Notes |
|---|---|---|
| Qt 6 Widgets frontend | Jetpack Compose / SwiftUI | Full rewrite; no Qt on mobile |
| `libobs-frontend-api` | `core/obs-mobile` | The frontend API returns `QWidget*`; unusable |
| `libobs-opengl` (GLX/X11/EGL) | `libobs-gles` (EGL/GLES3), `libobs-metal` | Reuse the EGL code path, drop GLX |
| X11/Wayland monitor capture | Android `MediaProjection`, iOS `ReplayKit` | Consent + foreground service |
| V4L2 / AVFoundation camera | Camera2 / `AVCaptureSession` | Async sources |
| PulseAudio / ALSA / WASAPI | AAudio / `AudioRecord` / `AVAudioEngine` | Internal audio is Android-only |
| `x264`, NVENC, QSV, AMF | MediaCodec, VideoToolbox | Hardware-only v1 |
| `librtmp` + FLV muxer | Reuse `obs-outputs` | Same RTMP stack |
| FFmpeg muxer/recorder | Reuse `obs-ffmpeg` | Fragmented MP4 recommended |
| Browser source (CEF) | None in v1 | iOS has no CEF; Android WebView integration is large |
| VST / scripting / Decklink / NDI | None in v1 | Out of scope |
| Hotkeys / projectors / virtual cam | Touch + gestures / Cast later | Redesign around touch |
| `obs-websocket` | Later | Remote control v1.1 |

## 2. Static module registry

Desktop discovers modules by scanning directories. Mobile compiles a fixed set and
registers it directly. Two viable patterns:

**A. Direct registration (preferred).** Compile each kept module's source into the app and
call its registration function. Upstream modules define `obs_module_load()` in each
translation unit, so either:
- rename it per module (`-Dobs_module_load=obs_module_load_image_source`), or
- add a tiny wrapper in each vendored module exposing `void register_image_source(void)`.

**B. Bundled shared libraries (Android only).** Keep `.so` files and call `obs_open_module`.
Works on Android but not iOS, and adds packaging/policy friction. Use only if a module must
stay independently updatable.

```c
/* core/module-registry.c */
struct mobile_module {
    const char *name;
    void (*register_types)(void);
};

extern void register_image_source(void);
extern void register_text_source(void);
extern void register_filters(void);
extern void register_transitions(void);
extern void register_rtmp_output(void);
extern void register_ffmpeg_muxer(void);
extern void register_android_camera(void);
extern void register_android_screen(void);
extern void register_android_mic(void);
extern void register_mediacodec_encoders(void);

static const struct mobile_module modules[] = {
    {"image-source", register_image_source},
    {"text-freetype2", register_text_source},
    {"obs-filters", register_filters},
    {"obs-transitions", register_transitions},
    {"obs-outputs", register_rtmp_output},
    {"obs-ffmpeg", register_ffmpeg_muxer},
    {"android-camera", register_android_camera},
    {"android-screen", register_android_screen},
    {"android-audio", register_android_mic},
    {"mediacodec", register_mediacodec_encoders},
};

void obs_mobile_register_modules(void)
{
    for (size_t i = 0; i < sizeof(modules) / sizeof(modules[0]); i++)
        modules[i].register_types();
}
```

On iOS, the same table is used; replace the `android_*` entries with `ios_*`.

## 3. Core C API

```c
/* core/obs-mobile.h */
#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <obs.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct mobile_ctx mobile_ctx_t;
typedef struct mobile_output mobile_output_t;

enum mobile_output_kind {
    MOBILE_OUTPUT_STREAM = 1,
    MOBILE_OUTPUT_RECORD = 2,
};

enum mobile_output_state {
    MOBILE_OUTPUT_IDLE = 0,
    MOBILE_OUTPUT_STARTING,
    MOBILE_OUTPUT_ACTIVE,
    MOBILE_OUTPUT_RECONNECTING,
    MOBILE_OUTPUT_STOPPING,
    MOBILE_OUTPUT_ERROR,
};

struct mobile_stats {
    uint32_t fps;
    uint32_t dropped_frames;
    uint64_t total_bytes;
    float congestion;
    int connect_time_ms;
    uint32_t kbits_per_sec;
};

typedef struct mobile_callbacks {
    void (*on_output_state)(void *ud, mobile_output_t *out,
                            enum mobile_output_state state,
                            const char *message);
    void (*on_stats)(void *ud, mobile_output_t *out,
                     const struct mobile_stats *stats);
    void (*on_error)(void *ud, const char *message);
    void *user_data;
} mobile_callbacks_t;

/* lifecycle */
bool mobile_startup(const char *locale,
                    const char *data_path,
                    const char *config_path,
                    const mobile_callbacks_t *callbacks,
                    mobile_ctx_t **out);
void mobile_shutdown(mobile_ctx_t *ctx);
const char *mobile_version(void);

/* video/audio configuration */
bool mobile_video_configure(mobile_ctx_t *ctx,
                            uint32_t base_width, uint32_t base_height,
                            uint32_t output_width, uint32_t output_height,
                            uint32_t fps_num, uint32_t fps_den,
                            enum video_format format);
bool mobile_audio_configure(mobile_ctx_t *ctx,
                            uint32_t sample_rate,
                            enum speaker_layout speakers);

/* preview surface (ANativeWindow*, UIView*, CAMetalLayer*) */
bool mobile_display_attach(mobile_ctx_t *ctx, void *native_window,
                           uint32_t width, uint32_t height);
void mobile_display_resize(mobile_ctx_t *ctx, uint32_t width, uint32_t height);
void mobile_display_detach(mobile_ctx_t *ctx);

/* scenes */
obs_source_t *mobile_scene_create(mobile_ctx_t *ctx, const char *name);
bool mobile_scene_set_current(mobile_ctx_t *ctx, obs_source_t *scene);
obs_source_t *mobile_scene_get_current(mobile_ctx_t *ctx);
obs_sceneitem_t *mobile_scene_add_source(obs_source_t *scene,
                                         obs_source_t *source);
void mobile_scene_remove_item(obs_scene_t *scene, obs_sceneitem_t *item);
bool mobile_scene_apply_transform(obs_sceneitem_t *item,
                                  const struct obs_transform_info *info,
                                  const struct obs_sceneitem_crop *crop);

/* sources */
obs_source_t *mobile_source_create(mobile_ctx_t *ctx, const char *type_id,
                                   const char *name, obs_data_t *settings);
bool mobile_source_update(obs_source_t *source, obs_data_t *settings);
void mobile_source_release(obs_source_t *source);

/* filters */
bool mobile_filter_add(obs_source_t *source, const char *filter_id,
                       const char *name, obs_data_t *settings);
bool mobile_filter_remove(obs_source_t *source, const char *filter_name);

/* transition */
bool mobile_transition_set(mobile_ctx_t *ctx, const char *transition_id,
                           uint32_t duration_ms);
bool mobile_transition_to(mobile_ctx_t *ctx, obs_source_t *scene);

/* output */
mobile_output_t *mobile_output_create(mobile_ctx_t *ctx,
                                      enum mobile_output_kind kind,
                                      const char *encoder_id,
                                      obs_data_t *encoder_settings);
bool mobile_output_start(mobile_output_t *out);
void mobile_output_stop(mobile_output_t *out);
void mobile_output_destroy(mobile_output_t *out);
bool mobile_output_active(const mobile_output_t *out);
struct mobile_stats mobile_output_stats(const mobile_output_t *out);

/* persistence */
bool mobile_scene_collection_save(mobile_ctx_t *ctx, const char *path);
bool mobile_scene_collection_load(mobile_ctx_t *ctx, const char *path);
bool mobile_scene_collection_import_obs(mobile_ctx_t *ctx, const char *path);
bool mobile_scene_collection_export_obs(mobile_ctx_t *ctx, const char *path);

#ifdef __cplusplus
}
#endif
```

Implementation rules:

- `mobile_startup` runs on the engine thread: `obs_startup` → `obs_reset_video` →
  `obs_reset_audio2` → `obs_mobile_register_modules` → `obs_post_load_modules`.
- Every other call is marshalled to the same engine thread. UI callbacks are posted back
  to the platform main thread.
- `mobile_display_attach` acquires the native window and keeps it alive until detach.

## 4. Android camera source (sketch)

```c
/* platform/android/capture-camera.c */
#include <camera/NdkCameraManager.h>
#include <media/NdkImageReader.h>
#include <obs-module.h>

struct android_camera {
    obs_source_t *source;
    ACameraManager *manager;
    ACameraDevice *device;
    ACameraCaptureSession *session;
    AImageReader *reader;
    uint32_t width, height;
    uint32_t fps;
    bool front;
    bool torch;
    int64_t last_ts_ns;
};

static const char *camera_name(void *unused)
{
    UNUSED_PARAMETER(unused);
    return obs_module_text("AndroidCamera");
}

static void *camera_create(obs_data_t *settings, obs_source_t *source)
{
    struct android_camera *c = bzalloc(sizeof(*c));
    c->source = source;
    c->front = obs_data_get_bool(settings, "front");
    c->width = (uint32_t)obs_data_get_int(settings, "width");
    c->height = (uint32_t)obs_data_get_int(settings, "height");
    c->fps = (uint32_t)obs_data_get_int(settings, "fps");

    c->manager = ACameraManager_create();
    /* open camera, create AImageReader(YUV_420_888), create capture session */
    return c;
}

static void camera_video_tick(void *data, float seconds)
{
    struct android_camera *c = data;
    AImage *image = NULL;

    if (AImageReader_acquireLatestImage(c->reader, &image) != AMEDIA_OK)
        return;

    int64_t ts = 0;
    AImage_getTimestamp(image, &ts); /* ns, sensor timebase */

    /* YUV_420_888 -> I420 or NV12, honoring row/pixel strides */
    struct obs_source_frame2 frame = {0};
    frame.format = VIDEO_FORMAT_NV12;
    frame.width = c->width;
    frame.height = c->height;
    frame.timestamp = (uint64_t)ts;
    frame.range = VIDEO_RANGE_PARTIAL;
    frame.color_matrix[0] = 0; /* leave zeroed: use the colorspace default */
    /* frame.data[0] = Y; frame.data[1] = interleaved UV;
       frame.linesize[0] = y_stride; frame.linesize[1] = uv_stride; */

    obs_source_output_video2(c->source, &frame);
    AImage_delete(image);
}

static uint32_t camera_width(void *data)  { return ((struct android_camera *)data)->width; }
static uint32_t camera_height(void *data) { return ((struct android_camera *)data)->height; }

struct obs_source_info android_camera_info = {
    .id = "android_camera",
    .type = OBS_SOURCE_TYPE_INPUT,
    .output_flags = OBS_SOURCE_VIDEO | OBS_SOURCE_ASYNC_VIDEO |
                    OBS_SOURCE_DO_NOT_SELF_MONITOR,
    .get_name = camera_name,
    .create = camera_create,
    .destroy = camera_destroy,
    .get_width = camera_width,
    .get_height = camera_height,
    .get_defaults = camera_defaults,
    .get_properties = camera_properties,
    .update = camera_update,
    .video_tick = camera_video_tick,
};
```

Notes:

- **Strides matter.** `AImage_getPlaneRowStride` and `AImage_getPlanePixelStride` differ by
  vendor. Handle both planar (pixel stride 1) and semi-planar (pixel stride 2) chroma.
- **Timestamps.** Use one clock for video and audio (`os_gettime_ns()` is
  `CLOCK_MONOTONIC` on Android). Verify `AImage_getTimestamp` is in the same domain on the
  target devices; otherwise timestamp at dequeue time.
- **Orientation.** Sensor orientation is not display orientation. Apply rotation in the
  scene item transform, not by re-encoding frames, so rotation does not disrupt the stream.
- **OES path (optimization).** For zero-copy, use `SurfaceTexture` + `GL_TEXTURE_EXTERNAL_OES`;
  this needs a new gs texture flag and a custom-draw source. Start with the CPU NV12 path.

## 5. iOS camera (outline)

```objc
// platform/ios/capture-camera.mm
AVCaptureSession *session = [[AVCaptureSession alloc] init];
AVCaptureDevice *dev = [AVCaptureDevice defaultDeviceWithMediaType:AVMediaTypeVideo];
AVCaptureDeviceInput *input = [AVCaptureDeviceInput deviceInputWithDevice:dev error:&err];
[session addInput:input];

AVCaptureVideoDataOutput *out = [[AVCaptureVideoDataOutput alloc] init];
out.videoSettings = @{
    (id)kCVPixelBufferPixelFormatTypeKey: @(kCVPixelFormatType_420YpCbCr8BiPlanarVideoRange)
};
[out setSampleBufferDelegate:delegate queue:captureQueue];
[session addOutput:out];
[session startRunning];
```

In the delegate, lock the CVPixelBuffer, map the Y and UV planes, fill
`obs_source_frame2` (`VIDEO_FORMAT_NV12`, `VIDEO_RANGE_VIDEO`/partial), and call
`obs_source_output_video2`. Timestamp with `CMSampleBufferGetPresentationTimeStamp` converted
to nanoseconds, or `os_gettime_ns()` at dequeue.

## 6. Screen capture flow

### Android

```
Kotlin:
  MediaProjectionManager.createScreenCaptureIntent()
  → ActivityResult → resultCode + Intent
  → startForegroundService(type=mediaProjection) with the result
  → service calls MediaProjectionManager.getMediaProjection(resultCode, data)
  → ImageReader.newInstance(w, h, PixelFormat.RGBA_8888, 2)
  → DisplayManager.createVirtualDisplay(..., imageReader.surface)
  → native screen source reads AImageReader and outputs BGRA frames
```

- Android 14+ requires a fresh user consent per capture session and restricts starting
  projection from the background.
- `FLAG_SECURE` windows appear black; this is a platform guarantee, not a bug.
- Handle display rotation by resizing/recreating the virtual display; do not restart the
  encoder.
- Internal audio: `AudioPlaybackCaptureConfiguration.Builder(mediaProjection)` +
  `AudioRecord`; the target app must allow capture.

### iOS

- v1: `RPScreenRecorder.startCapture(handler:)` while the app is foreground. Frames arrive
  as `CMSampleBuffer`; feed them as BGRA/NV12 frames.
- System-wide background capture requires a **Broadcast Upload Extension**
  (`RPBroadcastSampleHandler`). The extension is memory-constrained and cannot share the
  app's libobs instance; budget a separate lightweight pipeline or defer.
- Microphone capture during ReplayKit may conflict with the app's AVAudioSession; design
  the audio route explicitly.

## 7. Audio source

```c
/* Android AAudio callback (or AudioRecord thread) */
static aaudio_data_callback_result_t mic_cb(AAudioStream *stream, void *ud,
                                            void *audio_data, int32_t num_frames)
{
    struct android_mic *m = ud;
    struct obs_source_audio out = {0};
    out.data[0] = audio_data;
    out.frames = (uint32_t)num_frames;
    out.speakers = SPEAKERS_STEREO;
    out.format = AUDIO_FORMAT_FLOAT;
    out.samples_per_sec = 48000;
    out.timestamp = os_gettime_ns();
    obs_source_output_audio(m->source, &out);
    return AAUDIO_CALLBACK_RESULT_CONTINUE;
}
```

- Configure the stream at 48 kHz stereo; libobs resamples if the device disagrees.
- On route change or focus loss, stop/restart the stream and resync timestamps.
- For internal audio, use a second source with the same contract; mix both through libobs.

## 8. MediaCodec encoder (sketch)

```c
/* platform/android/encoder-mediacodec.c */
#include <media/NdkMediaCodec.h>
#include <media/NdkMediaFormat.h>
#include <obs-module.h>

struct mc_encoder {
    obs_encoder_t *encoder;
    AMediaCodec *codec;
    AMediaFormat *format;
    int64_t timebase_num, timebase_den; /* video: fps_den / fps_num */
    uint8_t *extradata;
    size_t extradata_size;
    bool header_sent;
    uint32_t bitrate;
    uint32_t keyint;
};

static void *mc_create(obs_data_t *settings, obs_encoder_t *encoder)
{
    struct mc_encoder *e = bzalloc(sizeof(*e));
    e->encoder = encoder;
    e->bitrate = (uint32_t)obs_data_get_int(settings, "bitrate");
    e->keyint = (uint32_t)obs_data_get_int(settings, "keyint_sec");

    e->format = AMediaFormat_new();
    AMediaFormat_setString(e->format, AMEDIAFORMAT_KEY_MIME, "video/avc");
    AMediaFormat_setInt32(e->format, AMEDIAFORMAT_KEY_WIDTH, 1920);
    AMediaFormat_setInt32(e->format, AMEDIAFORMAT_KEY_HEIGHT, 1080);
    AMediaFormat_setInt32(e->format, AMEDIAFORMAT_KEY_BIT_RATE, (int32_t)e->bitrate);
    AMediaFormat_setInt32(e->format, AMEDIAFORMAT_KEY_FRAME_RATE, 30);
    AMediaFormat_setInt32(e->format, AMEDIAFORMAT_KEY_I_FRAME_INTERVAL, (int32_t)e->keyint);
    AMediaFormat_setInt32(e->format, AMEDIAFORMAT_KEY_COLOR_FORMAT,
                          COLOR_FormatYUV420SemiPlanar);

    e->codec = AMediaCodec_createEncoderByType("video/avc");
    AMediaCodec_configure(e->codec, e->format, NULL, NULL,
                          AMEDIACODEC_CONFIGURE_FLAG_ENCODE);
    AMediaCodec_start(e->codec);

    struct video_output_info *voi = video_output_get_info(obs_encoder_video(encoder));
    e->timebase_num = voi->fps_den;
    e->timebase_den = voi->fps_num;
    return e;
}

static bool mc_encode(void *data, struct encoder_frame *frame,
                      struct encoder_packet *packet, bool *received)
{
    struct mc_encoder *e = data;
    *received = false;

    int in_idx = AMediaCodec_dequeueInputBuffer(e->codec, 0);
    if (in_idx >= 0) {
        size_t cap = 0;
        uint8_t *buf = AMediaCodec_getInputBuffer(e->codec, in_idx, &cap);
        size_t size = nv12_size(frame); /* Y + interleaved UV, honoring linesize */
        copy_nv12(buf, cap, frame);     /* bounds-check against cap */
        int64_t pts_us = frame->pts * 1000000LL * e->timebase_num / e->timebase_den;
        AMediaCodec_queueInputBuffer(e->codec, in_idx, 0, size, (uint64_t)pts_us, 0);
    }

    AMediaCodecBufferInfo info = {0};
    int out_idx = AMediaCodec_dequeueOutputBuffer(e->codec, &info, 0);
    if (out_idx >= 0) {
        size_t out_size = 0;
        uint8_t *out = AMediaCodec_getOutputBuffer(e->codec, out_idx, &out_size);
        if (info.flags & AMEDIACODEC_BUFFER_FLAG_CODEC_CONFIG) {
            /* copy SPS/PPS into e->extradata for get_extra_data */
        } else if (info.size > 0) {
            packet->data = out;
            packet->size = (size_t)info.size;
            packet->pts = info.presentationTimeUs * e->timebase_den /
                          (1000000LL * e->timebase_num);
            packet->dts = packet->pts;
            packet->keyframe = (info.flags & AMEDIACODEC_BUFFER_FLAG_KEY_FRAME) != 0;
            packet->type = OBS_ENCODER_VIDEO;
            /* do NOT set packet->timebase_*: libobs stamps it */
            *received = true;
        }
        AMediaCodec_releaseOutputBuffer(e->codec, out_idx, false);
    }
    return true;
}

static void mc_get_video_info(void *data, struct video_scale_info *info)
{
    info->format = VIDEO_FORMAT_NV12;
    info->range = VIDEO_RANGE_PARTIAL;
    info->colorspace = VIDEO_CS_709;
}

struct obs_encoder_info mediacodec_h264_info = {
    .id = "mediacodec_h264",
    .type = OBS_ENCODER_VIDEO,
    .codec = "h264",
    .get_name = mc_get_name,
    .create = mc_create,
    .destroy = mc_destroy,
    .encode = mc_encode,
    .get_defaults = mc_defaults,
    .get_properties = mc_properties,
    .get_extra_data = mc_get_extra_data,
    .get_video_info = mc_get_video_info,
    .caps = OBS_ENCODER_CAP_DYN_BITRATE,
};
```

Important encoder rules:

- **Timebase.** libobs sets `encoder->timebase_num = voi->fps_den` and
  `timebase_den = voi->fps_num` for video (verified in upstream `obs-encoder.c`). The
  plugin converts `frame->pts` to the codec's microseconds and back; it must not invent
  its own packet timebase.
- **PTS order.** MediaCodec may emit out of order if B-frames are enabled. Disable B-frames
  for low latency or map `presentationTimeUs` back to the submitted frame index.
- **Codec config.** SPS/PPS may arrive as `CODEC_CONFIG` or as a prefixed keyframe. Store
  it once and expose it via `get_extra_data`; the muxer/RTMP layer needs it.
- **Vendor formats.** Some devices reject `COLOR_FormatYUV420SemiPlanar`; probe and fall
  back to `COLOR_FormatYUV420Flexible`, or convert on the CPU.
- **Bitrate changes.** Implement `update` for live bitrate and request a keyframe.
- **Audio.** AAC encoder: `get_frame_size` = 1024, input `AUDIO_FORMAT_16BIT` at 48 kHz,
  `get_extra_data` = AudioSpecificConfig from `csd-0`.

### iOS VideoToolbox outline

```objc
VTCompressionSessionCreate(NULL, width, height,
    kCMVideoCodecType_H264, NULL, NULL, NULL,
    &output_callback, (__bridge void *)self, &session);

VTSessionSetProperty(session, kVTCompressionPropertyKey_RealTime, kCFBooleanTrue);
VTSessionSetProperty(session, kVTCompressionPropertyKey_AverageBitRate,
                     (__bridge CFTypeRef)@(bitrate));
VTSessionSetProperty(session, kVTCompressionPropertyKey_MaxKeyFrameInterval,
                     (__bridge CFTypeRef)@(fps * keyint_sec));
```

In the callback, copy the `CMSampleBuffer` data into an `encoder_packet`, detect keyframes
from attachments, and extract parameter sets with
`CMVideoFormatDescriptionGetH264ParameterSetAtIndex`. Feed `frame->pts` in the same
timebase convention as Android.

## 9. Output wiring

```c
/* Stream: RTMP output + service + video/audio encoders */
obs_data_t *svc_settings = obs_data_create();
obs_data_set_string(svc_settings, "server", server);
obs_data_set_string(svc_settings, "key", key);
obs_service_t *service =
    obs_service_create("rtmp_custom", "rtmp_service", svc_settings, NULL);

obs_encoder_t *venc = obs_video_encoder_create(
    "mediacodec_h264", "video", venc_settings, NULL);
obs_encoder_set_video(venc, obs_get_video());

obs_encoder_t *aenc = obs_audio_encoder_create(
    "mediacodec_aac", "audio", aenc_settings, 0, NULL);
obs_encoder_set_audio(aenc, obs_get_audio());

obs_output_t *out = obs_output_create("rtmp_output", "stream", out_settings, NULL);
obs_output_set_service(out, service);
obs_output_set_video_encoder(out, venc);
obs_output_set_audio_encoder(out, aenc, 0);
obs_output_set_reconnect_settings(out, 8, 4);
obs_output_start(out);
```

```c
/* Recording: ffmpeg_muxer with fragmented MP4 */
obs_data_t *s = obs_data_create();
obs_data_set_string(s, "path", record_path);
obs_data_set_string(s, "format", "mp4");
obs_data_set_string(s, "muxer_settings",
                    "movflags=frag_keyframe+empty_moov");
obs_output_t *rec = obs_output_create("ffmpeg_muxer", "recording", s, NULL);
obs_output_set_video_encoder(rec, venc2);
obs_output_set_audio_encoder(rec, aenc2, 0);
obs_output_start(rec);
```

- Build defaults with `obs_output_defaults("ffmpeg_muxer")` / `obs_encoder_defaults(...)`
  rather than hard-coding every key.
- Create separate encoder instances for simultaneous stream + record (an encoder belongs to
  one output at a time).
- Poll `obs_output_get_total_bytes`, `obs_output_get_frames_dropped`,
  `obs_output_get_congestion`, `obs_output_get_connect_time_ms` at ~1 Hz for stats.
- Surface `obs_output_get_last_error` and the `stop` signal code to the UI.

## 10. GLES renderer checklist

Implement the `graphics_t` vtable by adapting `libobs-opengl`:

- [ ] EGL display/config selection with ES3; fallback ES2 only if necessary.
- [ ] Window surface from `ANativeWindow` / `CAEAGLLayer`; resize; swap; surface loss.
- [ ] Context current/leave on the graphics thread; no EGL calls from UI.
- [ ] Textures: RGBA8, BGRA, R8/RG8, sRGB, 2D and external OES.
- [ ] Texture upload, mipmaps, samplers, wrap modes, anisotropy (query support).
- [ ] Shaders: vertex/pixel compile, uniforms, samplers, `gs_effect` passes.
- [ ] Render targets (`gs_texrender`), MRT where supported.
- [ ] Stage surfaces (`gs_stagesurface_map`) via PBO/`glReadPixels` for CPU encoders.
- [ ] Blend/stencil/cull state mapping; viewport; matrix stack.
- [ ] `gs_get_device_name`/`gs_get_renderer` reporting for diagnostics.
- [ ] Surfaceless EGL mode for tests.

Add `GS_DEVICE_OPENGL` (or a new `GS_DEVICE_GLES`) so code paths can branch on capabilities.

## 11. Effect-file porting

OBS `.effect` files are HLSL-like and compiled by libobs into desktop GLSL. GLES needs a
new target. Required transformations:

| Desktop GLSL | GLSL ES 3.0 |
|---|---|
| `#version 330` | `#version 300 es` |
| `attribute` | `in` |
| `varying` (vertex out) | `out` |
| `varying` (fragment in) | `in` |
| `texture2D(...)` | `texture(...)` |
| `gl_FragColor` | `layout(location = 0) out vec4 frag_color;` |
| `gl_FragData[n]` | `layout(location = n) out vec4 ...;` |
| missing precision | `precision highp float;` (and `precision mediump sampler2D;`) |
| `textureLod` | supported in ES 3 |
| derivative functions | built into ES 3 |
| external video texture | `#extension GL_OES_EGL_image_external_essl3 : require`, `samplerExternalOES` |

Also:

- Strip unsupported desktop extensions and `#pragma` directives.
- Validate every bundled effect at startup (or in CI) and fail the build on compile errors.
- Keep a small, tested effect set for v1; add more as they are verified.
- Text rendering uses FreeType rasterization, not shaders; the text source is independent.

## 12. Persistence

- Use `obs_data_t` JSON for scene collections and profiles.
- Save atomically: write to a temp file, fsync, rename. Mobile apps are killed often.
- Store under the app sandbox:
  - Android: `filesDir` / `noBackupFilesDir`; recordings in app-specific external storage
    or MediaStore.
  - iOS: `Application Support` + `Documents` (for user-visible files).
- **OBS import/export:** map desktop source IDs to mobile equivalents; drop unsupported
  sources/filters with a report rather than failing the whole import.
- Migrate schema by version; never silently discard unknown fields.

## 13. Threading and lifecycle rules

1. One **engine thread** owns all `obs_*` calls. UI commands are posted to it.
2. Graphics work runs on the **graphics thread** via `obs_queue_task(OBS_TASK_GRAPHICS, …)`
   or inside a display draw callback.
3. Native surface attach/resize/detach is serialized on the engine thread; hold an
   `ANativeWindow_acquire` reference across asynchronous use.
4. Audio callbacks are real-time; never allocate, lock, or call the UI from them. Copy into
   a ring buffer if needed.
5. Android: capture/stream run in a foreground service. Handle `onTaskRemoved` by
   persisting state and stopping cleanly.
6. iOS: react to `AVAudioSession` interruptions and route changes; use `beginBackgroundTask`
   for short transitions, not for indefinite streaming.
7. Thermal: poll platform thermal state at ~5 s; reduce fps/bitrate at `serious`, stop at
   `critical`, and tell the user.
8. Never log stream keys, tokens, or raw frame data.

## 14. Test seams

- Compile with `OBS_MOBILE_FAKE_SOURCES=ON` to register deterministic camera/screen/audio
  sources (`mobile_testsrc_camera`, `mobile_testsrc_screen`, `mobile_testsrc_audio`).
- Expose `mobile_debug_render_frame()` to render a single frame offscreen and hash it.
- Use a fake clock for timestamp/timebase tests.
- Keep a local RTMP/SRT test server in Docker for integration tests.
