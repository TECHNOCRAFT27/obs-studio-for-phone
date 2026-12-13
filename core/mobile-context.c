#include "obs-mobile.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include <obs-module.h>
#include <util/dstr.h>
#include <util/platform.h>

#define MOBILE_VERSION "0.3.6"

struct mobile_ctx {
	char *graphics_module;
	char *data_path;
	bool video_configured;
	bool audio_configured;
	uint32_t fps_num;
	uint32_t fps_den;
	obs_display_t *display;
	obs_source_t *display_source;
	char gpu_info[256];
};

const char *mobile_version(void)
{
	return MOBILE_VERSION;
}

static bool configure_video(mobile_ctx_t *ctx, uint32_t base_width,
			    uint32_t base_height, uint32_t output_width,
			    uint32_t output_height, uint32_t fps_num,
			    uint32_t fps_den, enum video_format format)
{
	struct obs_video_info ovi;

	if (!ctx || !ctx->graphics_module || fps_num == 0 || fps_den == 0)
		return false;

	memset(&ovi, 0, sizeof(ovi));
	ovi.graphics_module = ctx->graphics_module;
	ovi.fps_num = fps_num;
	ovi.fps_den = fps_den;
	ovi.base_width = base_width;
	ovi.base_height = base_height;
	ovi.output_width = output_width;
	ovi.output_height = output_height;
	ovi.output_format = format;
	ovi.adapter = 0;
	ovi.gpu_conversion = true;
	ovi.colorspace = VIDEO_CS_709;
	ovi.range = VIDEO_RANGE_PARTIAL;
	ovi.scale_type = OBS_SCALE_BICUBIC;

	if (!obs_reset_video(&ovi))
		return false;

	ctx->video_configured = true;
	return true;
}

static bool configure_audio(mobile_ctx_t *ctx, uint32_t sample_rate,
			    enum speaker_layout speakers)
{
	struct obs_audio_info2 oai;

	if (!ctx || sample_rate == 0)
		return false;

	memset(&oai, 0, sizeof(oai));
	oai.samples_per_sec = sample_rate;
	oai.speakers = speakers;
	oai.max_buffering_ms = 0;
	oai.fixed_buffering = false;

	if (!obs_reset_audio2(&oai))
		return false;

	ctx->audio_configured = true;
	return true;
}

bool mobile_video_configure(mobile_ctx_t *ctx, uint32_t base_width,
			    uint32_t base_height, uint32_t output_width,
			    uint32_t output_height, uint32_t fps_num,
			    uint32_t fps_den, enum video_format format)
{
	return configure_video(ctx, base_width, base_height, output_width,
			       output_height, fps_num, fps_den, format);
}

bool mobile_audio_configure(mobile_ctx_t *ctx, uint32_t sample_rate,
			    enum speaker_layout speakers)
{
	return configure_audio(ctx, sample_rate, speakers);
}

bool mobile_startup(const struct mobile_config *config, mobile_ctx_t **out)
{
	mobile_ctx_t *ctx;

	if (!config || !out || !config->graphics_module)
		return false;

	ctx = calloc(1, sizeof(*ctx));
	if (!ctx)
		return false;

	ctx->graphics_module = strdup(config->graphics_module);
	if (config->data_path)
		ctx->data_path = strdup(config->data_path);
	ctx->fps_num = config->fps_num;
	ctx->fps_den = config->fps_den;

	if (!ctx->graphics_module) {
		free(ctx);
		return false;
	}

	if (!obs_startup(config->locale, config->config_path, NULL)) {
		free(ctx->graphics_module);
		free(ctx->data_path);
		free(ctx);
		return false;
	}

	/* The effects (default.effect, format_conversion.effect, ...) are loaded
	 * during obs_reset_video, so the data directory must be known by then.
	 * On Android the JNI side extracts libobs/data from the APK assets.
	 *
	 * obs_find_data_file() concatenates the registered path with the bare
	 * file name, so the path must end in a separator.
	 *
	 * obs_add_data_path() is marked deprecated in this libobs version but has
	 * no public replacement yet, and it is the only way to register a core
	 * data directory. */
	if (ctx->data_path) {
		struct dstr data_path = {0};

		dstr_copy(&data_path, ctx->data_path);
		if (data_path.len && data_path.array[data_path.len - 1] != '/')
			dstr_cat_ch(&data_path, '/');

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
		obs_add_data_path(data_path.array);
#pragma GCC diagnostic pop

		dstr_free(&data_path);
	}

	obs_mobile_register_modules();

	if (!configure_video(ctx, config->base_width, config->base_height,
			     config->output_width, config->output_height,
			     config->fps_num, config->fps_den,
			     VIDEO_FORMAT_NV12) ||
	    !configure_audio(ctx, config->audio_sample_rate,
			     config->audio_speakers)) {
		obs_shutdown();
		free(ctx->graphics_module);
		free(ctx->data_path);
		free(ctx);
		return false;
	}

	/* Cache the driver string while the graphics context is current; the UI
	 * asks for it later from the same engine thread. */
	obs_enter_graphics();
	snprintf(ctx->gpu_info, sizeof(ctx->gpu_info), "%s | %s",
		 gs_get_renderer(), gs_get_driver_version());
	obs_leave_graphics();

	*out = ctx;
	return true;
}

static void render_engine_display(void *param, uint32_t cx, uint32_t cy)
{
	obs_source_t *source = param;
	uint32_t sw = 0;
	uint32_t sh = 0;

	(void)cx;
	(void)cy;

	if (!source)
		return;

	/* The source was created at the size of the surface it was first
	 * attached to. After a rotation the display is a different shape, so
	 * stretch the source's own ortho box over the whole display, the same way
	 * the Phase 1 renderer stretched NV12 across the viewport. Without this
	 * the frame would be cropped to the old aspect. */
	sw = obs_source_get_width(source);
	sh = obs_source_get_height(source);
	if (sw && sh) {
		gs_ortho(0.0f, (float)sw, 0.0f, (float)sh, -100.0f, 100.0f);
		gs_set_viewport(0, 0, cx, cy);
	}

	obs_source_video_render(source);
}

bool mobile_engine_attach_display(mobile_ctx_t *ctx, void *native_window,
				  uint32_t width, uint32_t height)
{
	struct gs_init_data info;
	obs_data_t *settings;

	if (!ctx || !native_window || width == 0 || height == 0)
		return false;

	if (ctx->display)
		mobile_engine_detach_display(ctx);

	settings = obs_data_create();
	obs_data_set_int(settings, "width", width);
	obs_data_set_int(settings, "height", height);
	obs_data_set_int(settings, "fps",
			 ctx->fps_den ? (int)(ctx->fps_num / ctx->fps_den)
				      : 30);

	ctx->display_source = obs_source_create("mobile_fake_camera",
						"engine-test-pattern",
						settings, NULL);
	obs_data_release(settings);
	if (!ctx->display_source) {
		blog(LOG_ERROR, "mobile: failed to create the display source");
		return false;
	}

	memset(&info, 0, sizeof(info));
#if defined(__ANDROID__)
	/* libobs' gs_window has no Android port, and Android also defines
	 * __linux__, so it picks the X11 layout (id + display pointer). Only our
	 * backend reads this field, and it treats `display` as the ANativeWindow
	 * on Android. Reusing it keeps the pinned libobs checkout unpatched. */
	info.window.display = native_window;
#else
	/* Host builds have no platform window; the backend then renders the
	 * display into a pbuffer, which is what the offscreen tests use. */
	(void)native_window;
#endif
	info.cx = width;
	info.cy = height;
	info.num_backbuffers = 2;
	info.format = GS_RGBA;
	info.zsformat = GS_ZS_NONE;
	info.adapter = 0;

	ctx->display = obs_display_create(&info, 0xFF000000);
	if (!ctx->display) {
		obs_source_release(ctx->display_source);
		ctx->display_source = NULL;
		return false;
	}

	obs_display_add_draw_callback(ctx->display, render_engine_display,
				      ctx->display_source);
	return true;
}

bool mobile_engine_resize_display(mobile_ctx_t *ctx, uint32_t width,
				  uint32_t height)
{
	if (!ctx || !ctx->display || width == 0 || height == 0)
		return false;

	/* The EGL window surface follows the ANativeWindow's buffer size, so
	 * only the render area changes. obs_display_resize() is applied by the
	 * video thread at the start of the next frame. */
	obs_display_resize(ctx->display, width, height);
	return true;
}

void mobile_engine_detach_display(mobile_ctx_t *ctx)
{
	if (!ctx)
		return;

	if (ctx->display) {
		obs_display_remove_draw_callback(ctx->display,
						 render_engine_display,
						 ctx->display_source);
		obs_display_destroy(ctx->display);
		ctx->display = NULL;
	}

	if (ctx->display_source) {
		obs_source_release(ctx->display_source);
		ctx->display_source = NULL;
	}
}

bool mobile_engine_has_display(const mobile_ctx_t *ctx)
{
	return ctx && ctx->display;
}

const char *mobile_engine_gpu_info(mobile_ctx_t *ctx)
{
	return ctx && ctx->gpu_info[0] ? ctx->gpu_info : "unknown";
}

void mobile_shutdown(mobile_ctx_t *ctx)
{
	if (!ctx)
		return;

	mobile_engine_detach_display(ctx);
	obs_shutdown();
	free(ctx->graphics_module);
	free(ctx->data_path);
	free(ctx);
}
