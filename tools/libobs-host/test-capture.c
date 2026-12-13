/*
 * Milestone 5 host test: capture-source lifecycle through the core API.
 *
 * There is no Camera2 or AAudio on the host, so mobile_engine_start_camera()
 * creates the fake pattern source instead of `android_camera`. What this
 * checks is the part that is portable: the engine starts, a display attaches
 * showing the test pattern, starting the camera swaps it onto the display,
 * a rotation update and a stop fall back cleanly, and shutdown releases
 * everything without hanging. The display uses a pbuffer swapchain, exactly
 * as in test-engine.c; frame rendering itself is test-engine's job.
 *
 * Usage: test-capture <path to libobs-gles.so> <libobs data dir>
 */

#include <obs-mobile.h>

#include <stdio.h>
#include <string.h>

#include <util/platform.h>

static int check(bool cond, const char *msg)
{
	if (!cond)
		fprintf(stderr, "FAIL: %s\n", msg);
	return cond ? 0 : 1;
}

int main(int argc, char **argv)
{
	struct mobile_config config;
	mobile_ctx_t *ctx = NULL;
	int dummy_window = 0;
	int failures = 0;

	if (argc < 3) {
		fprintf(stderr,
			"usage: %s <libobs-gles.so> <libobs data dir>\n",
			argv[0]);
		return 2;
	}

	memset(&config, 0, sizeof(config));
	config.locale = "en-US";
	config.data_path = argv[2];
	config.config_path = NULL;
	config.graphics_module = argv[1];
	config.base_width = 640;
	config.base_height = 360;
	config.output_width = 640;
	config.output_height = 360;
	config.fps_num = 30;
	config.fps_den = 1;
	config.audio_sample_rate = 48000;
	config.audio_speakers = SPEAKERS_STEREO;

	failures += check(mobile_startup(&config, &ctx), "mobile_startup");
	if (!ctx)
		return 1;
	failures += check(ctx != NULL, "ctx created");

	/* Display first: the test pattern is what the user sees. */
	failures += check(mobile_engine_attach_display(ctx, &dummy_window, 640,
						       360),
			  "attach display");
	failures += check(strstr(mobile_engine_source_label(ctx),
				 "test pattern") != NULL,
			  "label starts as test pattern");
	failures += check(!mobile_engine_camera_active(ctx),
			  "no camera yet");

	/* Camera start swaps the display source in place. */
	failures += check(mobile_engine_start_camera(ctx, 640, 360, 30, 0),
			  "start camera");
	failures += check(mobile_engine_camera_active(ctx), "camera active");
	failures += check(strstr(mobile_engine_source_label(ctx),
				 "camera 640x360@30") != NULL,
			  "label shows camera");
	failures += check(mobile_engine_camera_window(ctx) == NULL,
			  "no native camera window on host");

	/* Rotation re-aims the running camera (the host fake ignores the
	 * setting itself; the label tracks the requested orientation). */
	mobile_engine_set_camera_rotation(ctx, 90);
	failures += check(strstr(mobile_engine_source_label(ctx),
				 "camera 360x640@30") != NULL,
			  "label tracks rotation");
	mobile_engine_set_camera_rotation(ctx, 0);

	/* Let the video thread render camera frames for a moment. */
	os_sleep_ms(300);

	/* No microphone on the host: an honest false, camera unaffected. */
	failures += check(!mobile_engine_start_mic(ctx, 48000, 1),
			  "host mic reports unavailable");
	failures += check(mobile_engine_camera_active(ctx),
			  "camera survives mic failure");

	/* Stop falls back to the test pattern, display included. */
	mobile_engine_stop_capture(ctx);
	failures += check(!mobile_engine_camera_active(ctx), "camera stopped");
	failures += check(strstr(mobile_engine_source_label(ctx),
				 "test pattern") != NULL,
			  "label falls back to test pattern");
	os_sleep_ms(150);

	/* Detach/reattach (rotation) keeps sources alive. */
	mobile_engine_detach_display(ctx);
	failures += check(mobile_engine_attach_display(ctx, &dummy_window, 360,
						       640),
			  "reattach after detach");
	os_sleep_ms(150);

	/* No android_screen source on the host: must fail cleanly. */
	failures += check(!mobile_engine_start_screen(ctx, 720, 1280, 30),
			  "host screen share reports unavailable");
	failures += check(!mobile_engine_screen_active(ctx),
			  "screen not active after failure");

	/* No MediaCodec encoders on the host: record/stream must fail
	 * cleanly instead of crashing or half-starting an output. */
	failures += check(!mobile_engine_start_recording(ctx, "/nonexistent/test.mp4"),
			  "host recording reports unavailable");
	failures += check(!mobile_engine_is_recording(ctx),
			  "not recording after failure");
	failures += check(!mobile_engine_start_streaming(
				  ctx, "rtmp://127.0.0.1/live", "key"),
			  "host streaming reports unavailable");
	failures += check(!mobile_engine_is_streaming(ctx),
			  "not streaming after failure");
	mobile_engine_stop_recording(ctx);
	mobile_engine_stop_streaming(ctx);

	mobile_shutdown(ctx);

	if (failures) {
		fprintf(stderr, "test-capture: %d check(s) failed\n", failures);
		return 1;
	}
	printf("capture lifecycle: ok\n");
	return 0;
}
