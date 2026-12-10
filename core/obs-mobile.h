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

#ifdef __cplusplus
}
#endif
