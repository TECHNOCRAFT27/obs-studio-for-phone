// iOS bridge: SwiftUI -> mobile core. See OBSPhoneBridge.h.
//
// Threading: the SwiftUI shell calls these on the main thread; AVFoundation
// session management happens on libobs' own threads inside the sources.

#import <Foundation/Foundation.h>

#include "OBSPhoneBridge.h"
#include "obs-mobile.h"

#include <string.h>

static mobile_ctx_t *g_ctx;
static char g_status[256];

static void set_status(const char *msg)
{
	snprintf(g_status, sizeof(g_status), "%s", msg);
}

bool mobile_ios_startup(const char *data_path, const char *config_path,
			uint32_t width, uint32_t height, uint32_t fps)
{
	struct mobile_config config;

	if (g_ctx)
		return true;

	memset(&config, 0, sizeof(config));
	config.locale = "en-US";
	config.data_path = data_path;
	config.config_path = config_path;
	// TODO(phase3 spike): "libobs-gles" needs the EAGL shim (or a Metal
	// backend) to back gs_init_data on iOS; startup fails until then.
	config.graphics_module = "libobs-gles";
	config.base_width = width;
	config.base_height = height;
	config.output_width = width;
	config.output_height = height;
	config.fps_num = fps ? fps : 30;
	config.fps_den = 1;
	config.audio_sample_rate = 48000;
	config.audio_speakers = SPEAKERS_STEREO;
	config.video_bitrate = 2500000;
	config.audio_bitrate = 128000;
	config.video_codec = "h264";

	bool ok = mobile_startup(&config, &g_ctx);
	set_status(ok ? "engine started" : "engine start failed (see log)");
	return ok;
}

void mobile_ios_shutdown(void)
{
	if (g_ctx) {
		mobile_shutdown(g_ctx);
		g_ctx = NULL;
	}
}

bool mobile_ios_attach_display(void *view, uint32_t width, uint32_t height)
{
	if (!g_ctx || !view)
		return false;
	bool ok = mobile_engine_attach_display(g_ctx, view, width, height);
	if (!ok)
		set_status("display attach failed");
	return ok;
}

bool mobile_ios_start_camera(uint32_t width, uint32_t height, uint32_t fps)
{
	if (!g_ctx)
		return false;
	// Rotation is handled by the capture connection (see capture-ios.mm).
	bool ok = mobile_engine_start_camera(g_ctx, width, height, fps, 0);
	set_status(ok ? "camera on" : "camera start failed");
	return ok;
}

bool mobile_ios_start_mic(void)
{
	if (!g_ctx)
		return false;
	return mobile_engine_start_mic(g_ctx, 48000, 2);
}

void mobile_ios_stop_capture(void)
{
	if (g_ctx)
		mobile_engine_stop_capture(g_ctx);
}

bool mobile_ios_start_recording(const char *path)
{
	if (!g_ctx || !path)
		return false;
	bool ok = mobile_engine_start_recording(g_ctx, path);
	set_status(ok ? "recording" : "recording start failed");
	return ok;
}

void mobile_ios_stop_recording(void)
{
	if (g_ctx)
		mobile_engine_stop_recording(g_ctx);
}

bool mobile_ios_start_streaming(const char *server_url, const char *stream_key)
{
	if (!g_ctx || !server_url || !stream_key)
		return false;
	bool ok = mobile_engine_start_streaming(g_ctx, server_url, stream_key);
	set_status(ok ? "streaming" : "streaming start failed");
	return ok;
}

void mobile_ios_stop_streaming(void)
{
	if (g_ctx)
		mobile_engine_stop_streaming(g_ctx);
}

const char *mobile_ios_status_line(void)
{
	if (!g_ctx)
		return g_status[0] ? g_status : "not started";
	const char *stats = mobile_engine_stats_label(g_ctx);
	snprintf(g_status, sizeof(g_status), "%s | %s%s%s",
		 mobile_engine_gpu_info(g_ctx),
		 mobile_engine_source_label(g_ctx),
		 stats[0] ? " | " : "", stats);
	return g_status;
}
