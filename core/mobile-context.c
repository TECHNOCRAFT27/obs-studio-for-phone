#include "obs-mobile.h"

#include <stdlib.h>
#include <string.h>

#include <obs-module.h>
#include <util/platform.h>

#define MOBILE_VERSION "0.3.1"

struct mobile_ctx {
	char *graphics_module;
	char *data_path;
	bool video_configured;
	bool audio_configured;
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

	*out = ctx;
	return true;
}

void mobile_shutdown(mobile_ctx_t *ctx)
{
	if (!ctx)
		return;

	obs_shutdown();
	free(ctx->graphics_module);
	free(ctx->data_path);
	free(ctx);
}
