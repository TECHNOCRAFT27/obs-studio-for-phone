#include <android/hardware_buffer.h>
#include <media/NdkImageReader.h>

#include <pthread.h>
#include <string.h>

#include <obs-module.h>
#include <util/bmem.h>
#include <util/platform.h>

#include "yuv.h"

/*
 * android_screen — MediaProjection output side.
 *
 * Kotlin owns the consent prompt, the MediaProjection and the VirtualDisplay;
 * it needs a Surface to render into, which we expose as the ANativeWindow of
 * an AImageReader created here. VirtualDisplay frames already arrive in
 * display orientation (unlike the camera sensor), so no rotation is applied.
 * On device rotation Kotlin recreates the VirtualDisplay at the new size
 * and calls update() here, which rebuilds the reader.
 */

struct android_screen {
	obs_source_t *source;
	AImageReader *reader;
	ANativeWindow *window;
	uint32_t width;
	uint32_t height;
	uint32_t fps;
	uint8_t *frame;
	size_t y_stride;
	bool reader_failed;
	/* Frames handed to libobs; the preview stays on the test pattern
	 * until the first real frame arrives (never black by design). */
	uint64_t frames_out;
	/* Drain diagnostics (rate-limited), mirroring capture-camera.c:
	 * ticks since the last output frame, drop-reason logs emitted for
	 * this reader, and whether the "no image" warning fired for this
	 * stall. These previously silent drops made a dead screen source
	 * indistinguishable from a dead camera in owner logs. */
	uint32_t ticks_since_frame;
	uint32_t drops_logged;
	bool no_frame_logged;
};

static struct android_screen *g_screen;
static pthread_mutex_t g_screen_lock = PTHREAD_MUTEX_INITIALIZER;

static const char *android_screen_name(void *unused)
{
	(void)unused;
	return "Android Screen (MediaProjection)";
}

static void android_screen_defaults(obs_data_t *settings)
{
	obs_data_set_default_int(settings, "width", 720);
	obs_data_set_default_int(settings, "height", 1280);
	obs_data_set_default_int(settings, "fps", 30);
}

static void close_reader(struct android_screen *scr)
{
	if (scr->reader) {
		AImageReader_delete(scr->reader);
		scr->reader = NULL;
	}
	scr->window = NULL;
}

static bool open_reader(struct android_screen *scr, uint32_t width,
			uint32_t height)
{
	media_status_t status = AMEDIA_ERROR_UNKNOWN;
	/* Usage fallback ladder, mirroring capture-camera.c: the SDK
	 * table for AImageReader_newWithUsage allows only
	 * CPU_READ_RARELY/OFTEN for YUV_420_888. Some HALs/grallocs
	 * reject OFTEN at allocation (owner P0: camera+screen both dead
	 * on Xiaomi/Android 15 while the file image works) — try
	 * RARELY second instead of failing the source for life. */
	static const uint64_t usages[] = {
		AHARDWAREBUFFER_USAGE_CPU_READ_OFTEN,
		AHARDWAREBUFFER_USAGE_CPU_READ_RARELY,
	};
	size_t i;

	close_reader(scr);

	/* Record wanted size + reset the frame counter up front, even
	 * if creation fails below (camera D4 pattern): the window
	 * accessor retries a failed open with scr->width/height, and
	 * leaving them 0 after a failed first attempt made that retry
	 * dead code (window permanently null, "screen surface
	 * unavailable"). Resetting frames_out here also keeps a failed
	 * reopen from leaving a stale count that lifts the core
	 * first-frame gate on a dead source. */
	scr->width = width;
	scr->height = height;
	scr->frames_out = 0;

	for (i = 0; i < sizeof(usages) / sizeof(usages[0]); i++) {
		scr->reader = NULL;
		status = AImageReader_newWithUsage(
			width, height, AIMAGE_FORMAT_YUV_420_888, usages[i], 4,
			&scr->reader);
		if (status == AMEDIA_OK)
			break;
		blog(LOG_ERROR,
		     "android_screen: AImageReader_newWithUsage usage=%llu"
		     " %ux%u failed: %d",
		     (unsigned long long)usages[i], width, height,
		     (int)status);
	}
	if (status != AMEDIA_OK) {
		scr->reader = NULL;
		scr->reader_failed = true;
		return false;
	}
	if (i > 0)
		blog(LOG_WARNING,
		     "android_screen: reader created with fallback usage"
		     " CPU_READ_RARELY after CPU_READ_OFTEN failed");

	status = AImageReader_getWindow(scr->reader, &scr->window);
	if (status != AMEDIA_OK) {
		blog(LOG_ERROR, "android_screen: AImageReader_getWindow: %d",
		     (int)status);
		close_reader(scr);
		scr->reader_failed = true;
		return false;
	}

	scr->y_stride = width;
	bfree(scr->frame);
	scr->frame = bzalloc(scr->y_stride * (height + height / 2));
	if (!scr->frame) {
		close_reader(scr);
		scr->reader_failed = true;
		return false;
	}

	scr->ticks_since_frame = 0;
	scr->drops_logged = 0;
	scr->no_frame_logged = false;
	scr->reader_failed = false;
	return true;
}

static void apply_settings(struct android_screen *scr, obs_data_t *settings)
{
	uint32_t width = (uint32_t)obs_data_get_int(settings, "width");
	uint32_t height = (uint32_t)obs_data_get_int(settings, "height");

	if (width < 16 || height < 16) {
		width = 720;
		height = 1280;
	}
	width &= ~1u;
	height &= ~1u;

	scr->fps = (uint32_t)obs_data_get_int(settings, "fps");
	if (scr->fps < 1)
		scr->fps = 30;

	if (width != scr->width || height != scr->height)
		open_reader(scr, width, height);
}

static void *android_screen_create(obs_data_t *settings, obs_source_t *source)
{
	struct android_screen *scr = bzalloc(sizeof(*scr));

	if (!scr)
		return NULL;
	scr->source = source;
	apply_settings(scr, settings);

	pthread_mutex_lock(&g_screen_lock);
	g_screen = scr;
	pthread_mutex_unlock(&g_screen_lock);
	return scr;
}

static void android_screen_destroy(void *data)
{
	struct android_screen *scr = data;

	if (!scr)
		return;
	pthread_mutex_lock(&g_screen_lock);
	close_reader(scr);
	bfree(scr->frame);
	scr->frame = NULL;
	if (g_screen == scr)
		g_screen = NULL;
	pthread_mutex_unlock(&g_screen_lock);
	bfree(scr);
}

static void android_screen_update(void *data, obs_data_t *settings)
{
	struct android_screen *scr = data;

	pthread_mutex_lock(&g_screen_lock);
	apply_settings(scr, settings);
	pthread_mutex_unlock(&g_screen_lock);
}

static uint32_t android_screen_width(void *data)
{
	struct android_screen *scr = data;
	uint32_t width;

	pthread_mutex_lock(&g_screen_lock);
	width = scr->width;
	pthread_mutex_unlock(&g_screen_lock);
	return width;
}

static uint32_t android_screen_height(void *data)
{
	struct android_screen *scr = data;
	uint32_t height;

	pthread_mutex_lock(&g_screen_lock);
	height = scr->height;
	pthread_mutex_unlock(&g_screen_lock);
	return height;
}

static bool image_plane(AImage *image, int plane, uint8_t **data,
			int32_t *row_stride, int32_t *pixel_stride)
{
	if (AImage_getPlaneData(image, plane, data, NULL) != AMEDIA_OK)
		return false;
	if (AImage_getPlaneRowStride(image, plane, row_stride) != AMEDIA_OK)
		return false;
	if (AImage_getPlanePixelStride(image, plane, pixel_stride) !=
	    AMEDIA_OK)
		return false;
	return true;
}

static void android_screen_tick(void *data, float seconds)
{
	struct android_screen *scr = data;
	AImage *image = NULL;
	uint8_t *yp = NULL, *up = NULL, *vp = NULL;
	int32_t y_row = 0, y_pix = 1, u_row = 0, u_pix = 1, v_row = 0,
		v_pix = 1;
	int32_t width = 0, height = 0;
	media_status_t status;
	struct obs_source_frame2 out;

	(void)seconds;
	(void)data;

	pthread_mutex_lock(&g_screen_lock);
	if (!scr || !scr->reader || !scr->frame)
		goto done;

	scr->ticks_since_frame++;
	status = AImageReader_acquireLatestImage(scr->reader, &image);
	if (status != AMEDIA_OK) {
		/* Mirror of camera drain: AGAIN between frames is normal,
		 * but ~90 ticks (~3s) with no image while a VirtualDisplay
		 * is supposedly mirroring means the producer never
		 * delivers. Log once per stall (was fully silent). */
		if (!scr->no_frame_logged && scr->ticks_since_frame >= 90) {
			scr->no_frame_logged = true;
			blog(LOG_WARNING,
			     "android_screen: no image after %u ticks"
			     " (acquire=%d) reader=%ux%u frames_out=%llu",
			     scr->ticks_since_frame, (int)status,
			     scr->width, scr->height,
			     (unsigned long long)scr->frames_out);
		}
		goto done;
	}
	if (AImage_getWidth(image, &width) != AMEDIA_OK ||
	    AImage_getHeight(image, &height) != AMEDIA_OK || width <= 0 ||
	    height <= 0) {
		if (scr->drops_logged < 3) {
			scr->drops_logged++;
			blog(LOG_WARNING,
			     "android_screen: image size query failed"
			     " (reader %ux%u, frames_out=%llu)"
			     " — dropping frame",
			     scr->width, scr->height,
			     (unsigned long long)scr->frames_out);
		}
		goto done;
	}
	if ((uint32_t)width != scr->width || (uint32_t)height != scr->height) {
		/* Was silent: a VirtualDisplay size the OEM rounds
		 * differently from the requested capture size drops
		 * every frame forever with no trace. Log actual dims. */
		if (scr->drops_logged < 3) {
			scr->drops_logged++;
			blog(LOG_WARNING,
			     "android_screen: frame %dx%d does not match"
			     " reader %ux%u",
			     width, height, scr->width, scr->height);
		}
		goto done;
	}
	if (!image_plane(image, 0, &yp, &y_row, &y_pix) ||
	    !image_plane(image, 1, &up, &u_row, &u_pix) ||
	    !image_plane(image, 2, &vp, &v_row, &v_pix)) {
		if (scr->drops_logged < 3) {
			scr->drops_logged++;
			blog(LOG_WARNING,
			     "android_screen: image plane query failed"
			     " (%dx%d, frames_out=%llu) — dropping frame",
			     width, height,
			     (unsigned long long)scr->frames_out);
		}
		goto done;
	}

	mobile_yuv420_to_nv12(scr->frame, scr->y_stride, yp, (size_t)y_row,
			      (size_t)y_pix, up, (size_t)u_row,
			      (size_t)u_pix, vp, (size_t)v_row,
			      (size_t)v_pix, (uint32_t)width,
			      (uint32_t)height);

	memset(&out, 0, sizeof(out));
	out.data[0] = scr->frame;
	out.data[1] = scr->frame + scr->y_stride * scr->height;
	out.linesize[0] = (uint32_t)scr->y_stride;
	out.linesize[1] = (uint32_t)scr->y_stride;
	out.width = (uint32_t)width;
	out.height = (uint32_t)height;
	out.timestamp = os_gettime_ns();
	out.format = VIDEO_FORMAT_NV12;
	out.range = VIDEO_RANGE_PARTIAL;
	video_format_get_parameters(VIDEO_CS_709, VIDEO_RANGE_PARTIAL,
				    out.color_matrix, out.color_range_min,
				    out.color_range_max);

	obs_source_output_video2(scr->source, &out);
	scr->frames_out++;
	scr->ticks_since_frame = 0;
	scr->no_frame_logged = false;

done:
	if (image)
		AImage_delete(image);
	pthread_mutex_unlock(&g_screen_lock);
}

static obs_properties_t *android_screen_properties(void *data)
{
	obs_properties_t *props = obs_properties_create();

	(void)data;
	obs_properties_add_int(props, "width", "Width", 16, 4096, 2);
	obs_properties_add_int(props, "height", "Height", 16, 4096, 2);
	obs_properties_add_int(props, "fps", "Frames per second", 1, 120, 1);
	return props;
}

struct obs_source_info android_screen_info = {
	.id = "android_screen",
	.type = OBS_SOURCE_TYPE_INPUT,
	.output_flags = OBS_SOURCE_VIDEO | OBS_SOURCE_ASYNC_VIDEO |
			OBS_SOURCE_DO_NOT_SELF_MONITOR,
	.get_name = android_screen_name,
	.create = android_screen_create,
	.destroy = android_screen_destroy,
	.get_width = android_screen_width,
	.get_height = android_screen_height,
	.get_defaults = android_screen_defaults,
	.get_properties = android_screen_properties,
	.update = android_screen_update,
	.video_tick = android_screen_tick,
};

ANativeWindow *mobile_android_screen_window(void)
{
	ANativeWindow *window;

	pthread_mutex_lock(&g_screen_lock);
	if (!g_screen || g_screen->width < 16 || g_screen->height < 16) {
		pthread_mutex_unlock(&g_screen_lock);
		return NULL;
	}
	if (!g_screen->window)
		open_reader(g_screen, g_screen->width, g_screen->height);
	window = g_screen->window;
	pthread_mutex_unlock(&g_screen_lock);
	return window;
}

uint64_t mobile_android_screen_frames(void)
{
	uint64_t frames;

	pthread_mutex_lock(&g_screen_lock);
	frames = g_screen ? g_screen->frames_out : 0;
	pthread_mutex_unlock(&g_screen_lock);
	return frames;
}
