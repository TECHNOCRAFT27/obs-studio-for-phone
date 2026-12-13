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

#ifdef __cplusplus
}
#endif
