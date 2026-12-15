#pragma once

/*
 * obs-mobile — the only C API the mobile UI layer is allowed to call.
 *
 * Rules:
 *  - Every function runs on the engine thread. The JNI/ObjC bridge marshals
 *    calls from the UI thread; libobs is not safe for arbitrary cross-thread use.
 *  - Native window handles are opaque (ANativeWindow*, UIView*, CAMetalLayer*).
 *  - No Qt, no libobs-frontend-api, no desktop plugin discovery.
 */

#include <stdbool.h>
#include <stdint.h>

#include <obs.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct mobile_ctx mobile_ctx_t;

struct mobile_config {
	const char *locale;
	/* Where libobs looks for module data files (effects, locale, ...). */
	const char *data_path;
	/* Writable directory for module config, profiles and scene collections. */
	const char *config_path;
	/* "libobs-opengl" on host, "libobs-gles" on Android. */
	const char *graphics_module;

	uint32_t base_width;
	uint32_t base_height;
	uint32_t output_width;
	uint32_t output_height;
	uint32_t fps_num;
	uint32_t fps_den;

	uint32_t audio_sample_rate;
	enum speaker_layout audio_speakers;

	/* Encoder bitrates in bits/sec; 0 selects the encoder defaults. */
	uint32_t video_bitrate;
	uint32_t audio_bitrate;
	/* Preferred video codec: "h264" (default) or "hevc". */
	const char *video_codec;
};

/* Lifecycle — engine thread only. */
bool mobile_startup(const struct mobile_config *config, mobile_ctx_t **out);
void mobile_shutdown(mobile_ctx_t *ctx);
const char *mobile_version(void);

/* Video/audio reconfiguration (resolution or fps change while idle). */
bool mobile_video_configure(mobile_ctx_t *ctx, uint32_t base_width,
			    uint32_t base_height, uint32_t output_width,
			    uint32_t output_height, uint32_t fps_num,
			    uint32_t fps_den, enum video_format format);
bool mobile_audio_configure(mobile_ctx_t *ctx, uint32_t sample_rate,
			    enum speaker_layout speakers);

/* Registers the fixed mobile module set (no dynamic .so discovery). */
void obs_mobile_register_modules(void);

/*
 * Engine preview surface (Phase 2).
 *
 * mobile_startup() runs the OBS engine headless; it renders into an offscreen
 * surface and compiles its effects. Once Android hands over an ANativeWindow,
 * attach it here: the engine's graphics thread then renders the registered
 * sources into that window at its configured fps. Re-attach on every surface
 * change (rotation, pause/resume); detach keeps libobs and its GPU objects
 * alive while the platform window is gone.
 *
 * Engine thread only, after mobile_startup().
 */
bool mobile_engine_attach_display(mobile_ctx_t *ctx, void *native_window,
				  uint32_t width, uint32_t height);
/* Same window, new size (rotation, surfaceChanged without a new Surface). */
bool mobile_engine_resize_display(mobile_ctx_t *ctx, uint32_t width,
				  uint32_t height);
void mobile_engine_detach_display(mobile_ctx_t *ctx);
bool mobile_engine_has_display(const mobile_ctx_t *ctx);

/* GPU renderer/EGL report, for the on-device status line. */
const char *mobile_engine_gpu_info(mobile_ctx_t *ctx);

/*
 * Capture sources (Phase 2 milestone 5).
 *
 * The display shows the deterministic test pattern until a camera starts;
 * starting the camera swaps it in without touching the display, and stopping
 * capture falls back to the pattern. On Android these create the real
 * `android_camera` / `android_mic` sources; on the host there is no camera,
 * so start_camera creates the fake pattern source instead and start_mic
 * reports failure. Rotation is the clockwise turn (0/90/180/270) that makes
 * sensor frames upright for the current display orientation.
 *
 * Engine thread only, after mobile_startup().
 */
bool mobile_engine_start_camera(mobile_ctx_t *ctx, uint32_t width,
				uint32_t height, uint32_t fps,
				uint32_t rotation_cw);
bool mobile_engine_start_mic(mobile_ctx_t *ctx, uint32_t sample_rate,
			     uint32_t channels);
/* Re-aims a running camera at a new display orientation (device rotation). */
void mobile_engine_set_camera_rotation(mobile_ctx_t *ctx,
				       uint32_t rotation_cw);
/* Releases camera and mic; the display falls back to the test pattern. */
void mobile_engine_stop_capture(mobile_ctx_t *ctx);
bool mobile_engine_camera_active(const mobile_ctx_t *ctx);
/* Screen share (MediaProjection) swaps onto the display above the camera. */
bool mobile_engine_start_screen(mobile_ctx_t *ctx, uint32_t width,
				uint32_t height, uint32_t fps);
void mobile_engine_stop_screen(mobile_ctx_t *ctx);
bool mobile_engine_screen_active(const mobile_ctx_t *ctx);
/* Still-image source (Track 1), below camera in priority. `mode` is the
 * file layout: "nv12" (default when NULL/empty) or "argb" (packed
 * ARGB8888, converted to NV12 by the source). */
bool mobile_engine_start_image(mobile_ctx_t *ctx, const char *path,
			       uint32_t width, uint32_t height, uint32_t fps,
			       const char *mode);
void mobile_engine_stop_image(mobile_ctx_t *ctx);
bool mobile_engine_image_active(const mobile_ctx_t *ctx);
/* Video-file source (Track 1), below image in priority. `path` is a real
 * filesystem path (picker copies content:// picks first); `loop` restarts
 * playback at EOF. Size/fps come from the file itself. */
bool mobile_engine_start_video(mobile_ctx_t *ctx, const char *path, bool loop);
void mobile_engine_stop_video(mobile_ctx_t *ctx);
bool mobile_engine_video_active(const mobile_ctx_t *ctx);
/* ANativeWindow* of the screen reader on Android, NULL elsewhere. */
void *mobile_engine_screen_window(mobile_ctx_t *ctx);
/* ANativeWindow* of the camera reader on Android, NULL elsewhere or when no
 * camera is running. The Kotlin side wraps it in a Surface for Camera2. */
void *mobile_engine_camera_window(mobile_ctx_t *ctx);
/* One-line "what is on screen" report, e.g. "camera 720x1280@30 + mic". */
const char *mobile_engine_source_label(mobile_ctx_t *ctx);

/*
 * Recording and streaming (Phase 2 milestones 6-7).
 *
 * The current display source (camera, or the test pattern before it starts)
 * is placed in a scene on the main canvas, so outputs encode the same
 * picture the user sees. Encoders are the platform MediaCodec pair on
 * Android; where they are unavailable these calls simply fail. Recording
 * and streaming may run at the same time off the same encoders.
 *
 * Engine thread only.
 */
bool mobile_engine_start_recording(mobile_ctx_t *ctx, const char *path);
void mobile_engine_stop_recording(mobile_ctx_t *ctx);
bool mobile_engine_is_recording(const mobile_ctx_t *ctx);
bool mobile_engine_start_streaming(mobile_ctx_t *ctx, const char *server_url,
				   const char *stream_key);
void mobile_engine_stop_streaming(mobile_ctx_t *ctx);
bool mobile_engine_is_streaming(const mobile_ctx_t *ctx);
/* Codec/bitrate changes for the next encoder creation (video bitrate also
 * applies live to a running encoder where supported). Codec: "h264"/"hevc". */
void mobile_engine_set_video_codec(mobile_ctx_t *ctx, const char *codec);
void mobile_engine_set_bitrates(mobile_ctx_t *ctx, uint32_t video_bps,
				uint32_t audio_bps);
/* "" when idle, else e.g. "rec 12:03 45.2MB · live 03:12 drop 3". */
const char *mobile_engine_stats_label(mobile_ctx_t *ctx);
/* Human-readable engine snapshot for the in-app diagnostics dump
 * (repo.txt): engine/uptime, canvas sizes, every source's active state
 * and frame count, recording/streaming state with elapsed times, and the
 * caller-supplied last error. Writes a NUL-terminated, truncated-if-
 * needed summary into buf and returns its length (excluding the NUL),
 * or -1 on a null ctx/buf. last_error may be NULL ("(none)" printed).
 * Engine thread only. */
int mobile_engine_diag(mobile_ctx_t *ctx, char *buf, size_t buf_size,
		       const char *last_error);

#ifdef __cplusplus
}
#endif
