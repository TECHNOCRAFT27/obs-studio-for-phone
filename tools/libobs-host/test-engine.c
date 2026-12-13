/*
 * Milestone 4 host test: the full engine, not just the backend.
 *
 * obs_reset_video() loads libobs-gles, compiles every core effect and starts the
 * video thread. obs_display then creates a swapchain from gs_init_data, and the
 * video thread renders into it every tick through the same code path an Android
 * surface uses (load swapchain, resize, begin scene, draw callbacks, present).
 *
 * There is no ANativeWindow here, so the display gets a pbuffer swapchain; what
 * this checks is everything around the surface: graphics init, effect loading,
 * the async-video source path, the display list and the render/present loop.
 *
 * Usage: test-engine <path to libobs-gles.so> <libobs data dir>
 */

#include <obs-module.h>
#include <util/dstr.h>
#include <util/platform.h>

#include <pthread.h>
#include <stdio.h>
#include <string.h>

/* The deterministic NV12 source the app registers statically. */
extern struct obs_source_info mobile_fake_camera_info;

struct render_stats {
	pthread_mutex_t mutex;
	obs_source_t *source;
	uint32_t calls;
	uint32_t cx;
	uint32_t cy;
};

static void draw_callback(void *param, uint32_t cx, uint32_t cy)
{
	struct render_stats *stats = param;

	pthread_mutex_lock(&stats->mutex);
	stats->calls++;
	stats->cx = cx;
	stats->cy = cy;
	pthread_mutex_unlock(&stats->mutex);

	/* The callback is given the display size; the source is what the app
	 * actually wants on screen. Rendering it proves the async video path
	 * (format_conversion.effect) runs inside a real display frame. */
	if (stats->source)
		obs_source_video_render(stats->source);
}

int main(int argc, char **argv)
{
	struct obs_video_info ovi;
	struct gs_init_data info;
	obs_data_t *settings;
	obs_source_t *source = NULL;
	obs_display_t *display;
	struct render_stats stats;
	uint32_t width = 640;
	uint32_t height = 360;
	uint32_t waited = 0;
	bool ok;
	int ret = 1;

	if (argc < 3) {
		fprintf(stderr,
			"usage: %s <libobs-gles.so> <libobs data dir>\n",
			argv[0]);
		return 2;
	}

	memset(&stats, 0, sizeof(stats));
	pthread_mutex_init(&stats.mutex, NULL);

	if (!obs_startup("en-US", NULL, NULL)) {
		fprintf(stderr, "FAIL: obs_startup\n");
		return 1;
	}

	/* Effects are loaded from here during obs_reset_video. obs_find_data_file
	 * concatenates the registered directory with the bare file name, so it
	 * needs the trailing separator. */
	{
		struct dstr data_path = {0};

		dstr_copy(&data_path, argv[2]);
		if (data_path.len && data_path.array[data_path.len - 1] != '/')
			dstr_cat_ch(&data_path, '/');

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
		obs_add_data_path(data_path.array);
#pragma GCC diagnostic pop

		dstr_free(&data_path);
	}

	obs_register_source(&mobile_fake_camera_info);

	memset(&ovi, 0, sizeof(ovi));
	ovi.graphics_module = argv[1];
	ovi.fps_num = 30;
	ovi.fps_den = 1;
	ovi.base_width = width;
	ovi.base_height = height;
	ovi.output_width = width;
	ovi.output_height = height;
	ovi.output_format = VIDEO_FORMAT_NV12;
	ovi.colorspace = VIDEO_CS_709;
	ovi.range = VIDEO_RANGE_PARTIAL;
	ovi.scale_type = OBS_SCALE_BILINEAR;

	/* obs_reset_video() returns an error code: OBS_VIDEO_SUCCESS is 0. */
	if (obs_reset_video(&ovi) != OBS_VIDEO_SUCCESS) {
		fprintf(stderr,
			"FAIL: obs_reset_video (could not load %s or compile "
			"the core effects)\n",
			argv[1]);
		goto shutdown_video;
	}

	settings = obs_data_create();
	source = obs_source_create("mobile_fake_camera", "engine-test",
				   settings, NULL);
	obs_data_release(settings);
	if (!source) {
		fprintf(stderr, "FAIL: obs_source_create\n");
		goto shutdown_video;
	}

	stats.source = source;

	memset(&info, 0, sizeof(info));
	info.cx = width;
	info.cy = height;
	info.num_backbuffers = 2;
	info.format = GS_RGBA;
	info.zsformat = GS_ZS_NONE;

	display = obs_display_create(&info, 0xFF000000);
	if (!display) {
		fprintf(stderr, "FAIL: obs_display_create\n");
		goto release_source;
	}

	obs_display_add_draw_callback(display, draw_callback, &stats);

	/* Let the video thread run a handful of frames. */
	for (waited = 0; waited < 3000; waited += 10) {
		uint32_t calls;

		pthread_mutex_lock(&stats.mutex);
		calls = stats.calls;
		pthread_mutex_unlock(&stats.mutex);

		if (calls >= 5)
			break;

		os_sleep_ms(10);
	}

	ok = stats.calls >= 5;

	printf("display frames: %u after %u ms (%ux%u)\n", stats.calls, waited,
	       stats.cx, stats.cy);

	if (stats.cx != width || stats.cy != height) {
		printf("FAIL: display size %ux%u, expected %ux%u\n", stats.cx,
		       stats.cy, width, height);
		ok = false;
	}

	if (!ok)
		fprintf(stderr, "FAIL: the display render loop did not run\n");

	obs_display_remove_draw_callback(display, draw_callback, &stats);
	obs_display_destroy(display);
	ret = ok ? 0 : 1;

release_source:
	obs_source_release(source);
shutdown_video:
	/* obs_reset_video(NULL) is not a teardown call in this libobs: it
	 * dereferences the info pointer. obs_shutdown() stops the video thread
	 * and frees the graphics device. */
	obs_shutdown();
	pthread_mutex_destroy(&stats.mutex);
	return ret;
}
