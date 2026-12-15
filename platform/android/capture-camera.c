#include "android-camera.h"

#include <android/hardware_buffer.h>
#include <media/NdkImageReader.h>

#include <pthread.h>
#include <string.h>

#include <obs-module.h>
#include <util/bmem.h>
#include <util/platform.h>

#include "yuv.h"

/*
 * android_camera — Camera2 output side.
 *
 * Kotlin builds the capture session; it needs a Surface, which we expose as
 * the ANativeWindow of an AImageReader created here. Every video_tick drains
 * the latest image, converts YUV_420_888 to NV12 using the image's real row
 * and pixel strides, and hands the frame to libobs.
 *
 * Frames arrive in sensor orientation. The Kotlin side computes the
 * clockwise turn that makes them upright for the current display rotation
 * (sensor orientation minus display rotation) and passes it as the
 * "rotation" setting; drain() then rotates the NV12 frame on the CPU before
 * handing it to libobs. A shader-side rotation would be cheaper, but the
 * CPU turn keeps one code path for preview, recording and streaming.
 * (Perf O4(b) spike inverts that last sentence while async rotation is
 * set: libobs rotates at draw time for preview and scene alike, and
 * drain skips the CPU turn — see apply_async_rotation().)
 *
 * Not done here (device work that needs a phone):
 *   - front-camera mirroring;
 *   - multi-camera / logical camera support;
 *   - AImageReader buffer-count tuning against the device's ISP.
 */

struct android_camera {
	obs_source_t *source;
	AImageReader *reader;
	ANativeWindow *window;
	/* Sensor-frame dimensions (what the reader was created with). */
	uint32_t width;
	uint32_t height;
	uint32_t fps;
	/* Clockwise degrees to turn sensor frames upright: 0/90/180/270. */
	uint32_t rotation;
	/* Perf O4(b) spike: last value handed to
	 * obs_source_set_async_rotation(). Drain skips the CPU rotate only
	 * while async_rotation == rotation (and rotation != 0); 0 = CPU
	 * path, also the initial state. See apply_async_rotation(). */
	uint32_t async_rotation;
	uint8_t *frame;
	size_t y_stride;
	size_t uv_stride;
	/* Rotated output frame, allocated when rotation != 0. Its dimensions
	 * are the rotated width/height (swapped for 90/270). */
	uint8_t *rot_frame;
	size_t rot_stride;
	bool reader_failed;
	/* Frames handed to libobs; the preview stays on the test pattern
	 * until the first real frame arrives (never black by design). */
	uint64_t frames_out;
	/* Drain diagnostics (rate-limited): ticks since the last output
	 * frame, drop-reason logs emitted for this reader, and whether the
	 * "no image at all" warning already fired for this stall. */
	uint32_t ticks_since_frame;
	uint32_t drops_logged;
	bool no_frame_logged;
};

static uint32_t normalize_rotation(int64_t degrees)
{
	int64_t angle = degrees % 360;

	if (angle < 0)
		angle += 360;
	return (uint32_t)(angle - angle % 90);
}

static bool rotation_swaps_axes(uint32_t rotation)
{
	return rotation == 90 || rotation == 270;
}

static bool alloc_rot_frame(struct android_camera *cam)
{
	uint32_t out_w = rotation_swaps_axes(cam->rotation) ? cam->height
							    : cam->width;
	uint32_t out_h = rotation_swaps_axes(cam->rotation) ? cam->width
							    : cam->height;

	bfree(cam->rot_frame);
	cam->rot_frame = NULL;
	cam->rot_stride = out_w;
	if (cam->rotation == 0)
		return true;
	cam->rot_frame = bzalloc(cam->rot_stride * (out_h + out_h / 2));
	return cam->rot_frame != NULL;
}

/*
 * Perf O4(b) SPIKE (swarm-perf3): rotate on the GPU via libobs
 * async_rotation instead of the CPU NV12 turn in drain.
 * obs_source_set_async_rotation(source, long) (obs.h:1453) takes
 * DEGREES (not millidegrees): rotate_async_video switches on
 * 90/180/270 and RAD()s the value (obs-source.c), applied at draw
 * time, so preview and scene/recording draws rotate identically
 * while drain outputs sensor-oriented frames. get_width/height
 * already return rotation-swapped dims, so they stay correct.
 * The setter is a plain field store (obs-source.c:3683), safe to
 * call from create/update here.
 *
 * SIGN (device-QA unknown, spike risk): we pass our
 * clockwise-in-image rotation directly, matching the only other
 * in-tree caller (win-dshow forwards metadata rotation). If QA
 * shows counter-rotation, negate the cast below — one line — and
 * retest; do not change anything else for a sign flip.
 *
 * REVERT (if the spike fails QA): make this helper a no-op (or
 * delete its create/update calls). async_rotation then stays 0,
 * drain's condition never skips, and the intact CPU rotate path
 * runs unchanged. rot_frame allocation is deliberately kept so
 * reverting costs nothing.
 */
static void apply_async_rotation(struct android_camera *cam)
{
	obs_source_set_async_rotation(cam->source, (long)cam->rotation);
	cam->async_rotation = cam->rotation;
}

static struct android_camera *g_camera;

/*
 * libobs calls update() from the settings thread and video_tick() from the
 * video thread, so the reader and the frame buffer need protecting. The lock
 * is held across obs_source_output_video2() too: that call copies the frame
 * into libobs' queue synchronously, and holding it keeps destroy() from
 * freeing `frame` mid-copy.
 */
static pthread_mutex_t g_camera_lock = PTHREAD_MUTEX_INITIALIZER;

static const char *android_camera_name(void *unused)
{
	(void)unused;
	return "Android Camera (Camera2)";
}

static void android_camera_defaults(obs_data_t *settings)
{
	obs_data_set_default_int(settings, "width", 1280);
	obs_data_set_default_int(settings, "height", 720);
	obs_data_set_default_int(settings, "fps", 30);
	obs_data_set_default_int(settings, "rotation", 0);
}

static void close_reader(struct android_camera *cam)
{
	if (cam->reader) {
		AImageReader_delete(cam->reader);
		cam->reader = NULL;
	}
	cam->window = NULL;
}

static bool open_reader(struct android_camera *cam, uint32_t width,
			uint32_t height)
{
	media_status_t status = AMEDIA_ERROR_UNKNOWN;
	/* Fallback ladder for HALs that reject one consumer usage at
	 * allocation time. The SDK header's compatibility table for
	 * AImageReader_newWithUsage allows only CPU_READ_RARELY/OFTEN for
	 * non-PRIVATE formats such as YUV_420_888 (a GPU_TEXTURE or
	 * CPU_WRITE flag is an invalid-parameter error), so the ladder
	 * stays within those two: OFTEN first (the plain
	 * AImageReader_new equivalent), RARELY second. */
	static const uint64_t usages[] = {
		AHARDWAREBUFFER_USAGE_CPU_READ_OFTEN,
		AHARDWAREBUFFER_USAGE_CPU_READ_RARELY,
	};
	size_t i;

	close_reader(cam);

	/* Record the wanted size up front, even if creation fails below:
	 * mobile_android_camera_window() retries a failed open with
	 * cam->width/height, and leaving them 0 after a failed first
	 * attempt turned that retry into dead code (window permanently
	 * null, Kotlin reports "camera surface unavailable"). */
	cam->width = width;
	cam->height = height;
	/* Reset the frame counter up front, not only on success below: a
	 * FAILED reopen of a previously live reader must not keep the old
	 * count, or the core first-frame gate (frames_out == 0 -> pattern)
	 * stays lifted on a dead source. The old reader is already closed
	 * above, so no frames can arrive during the attempt; the lock is
	 * held by callers, so the watchdog cannot observe a mid-attempt
	 * value either. (Its != test treats the reset as progress, then
	 * stall-ticks normally if nothing arrives.) */
	cam->frames_out = 0;

	for (i = 0; i < sizeof(usages) / sizeof(usages[0]); i++) {
		cam->reader = NULL;
		status = AImageReader_newWithUsage(
			width, height, AIMAGE_FORMAT_YUV_420_888, usages[i], 4,
			&cam->reader);
		if (status == AMEDIA_OK)
			break;
		blog(LOG_ERROR,
		     "android_camera: AImageReader_newWithUsage usage=%llu"
		     " %ux%u failed: %d",
		     (unsigned long long)usages[i], width, height,
		     (int)status);
	}
	if (status != AMEDIA_OK) {
		cam->reader = NULL;
		cam->reader_failed = true;
		return false;
	}
	if (i > 0)
		blog(LOG_WARNING,
		     "android_camera: reader created with fallback usage"
		     " CPU_READ_RARELY after CPU_READ_OFTEN failed");

	status = AImageReader_getWindow(cam->reader, &cam->window);
	if (status != AMEDIA_OK) {
		blog(LOG_ERROR, "android_camera: AImageReader_getWindow: %d",
		     (int)status);
		close_reader(cam);
		cam->reader_failed = true;
		return false;
	}

	cam->width = width;
	cam->height = height;
	cam->y_stride = width;
	cam->uv_stride = width;
	bfree(cam->frame);
	cam->frame = bzalloc(cam->y_stride * (height + height / 2));
	if (!cam->frame || !alloc_rot_frame(cam)) {
		close_reader(cam);
		cam->reader_failed = true;
		return false;
	}

	cam->ticks_since_frame = 0;
	cam->drops_logged = 0;
	cam->no_frame_logged = false;
	cam->reader_failed = false;
	return true;
}

static void *android_camera_create(obs_data_t *settings, obs_source_t *source)
{
	struct android_camera *cam = bzalloc(sizeof(*cam));
	uint32_t width, height;

	if (!cam)
		return NULL;

	cam->source = source;
	cam->fps = (uint32_t)obs_data_get_int(settings, "fps");
	if (cam->fps < 1)
		cam->fps = 30;
	cam->rotation =
		normalize_rotation(obs_data_get_int(settings, "rotation"));
	apply_async_rotation(cam);

	width = (uint32_t)obs_data_get_int(settings, "width");
	height = (uint32_t)obs_data_get_int(settings, "height");
	if (width < 16 || height < 16) {
		width = 1280;
		height = 720;
	}

	open_reader(cam, width & ~1u, height & ~1u);
	pthread_mutex_lock(&g_camera_lock);
	g_camera = cam;
	pthread_mutex_unlock(&g_camera_lock);
	return cam;
}

static void android_camera_destroy(void *data)
{
	struct android_camera *cam = data;

	if (!cam)
		return;
	pthread_mutex_lock(&g_camera_lock);
	close_reader(cam);
	bfree(cam->frame);
	cam->frame = NULL;
	bfree(cam->rot_frame);
	cam->rot_frame = NULL;
	if (g_camera == cam)
		g_camera = NULL;
	pthread_mutex_unlock(&g_camera_lock);
	bfree(cam);
}

static void android_camera_update(void *data, obs_data_t *settings)
{
	struct android_camera *cam = data;
	uint32_t width = (uint32_t)obs_data_get_int(settings, "width");
	uint32_t height = (uint32_t)obs_data_get_int(settings, "height");

	if (width < 16 || height < 16) {
		width = 1280;
		height = 720;
	}

	pthread_mutex_lock(&g_camera_lock);
	cam->fps = (uint32_t)obs_data_get_int(settings, "fps");
	if (cam->fps < 1)
		cam->fps = 30;

	{
		uint32_t rotation = normalize_rotation(
			obs_data_get_int(settings, "rotation"));

		if (rotation != cam->rotation) {
			uint32_t previous = cam->rotation;

			cam->rotation = rotation;
			/* Reallocating the rotated frame is enough; the
			 * reader itself still produces sensor frames. On
			 * allocation failure keep the old rotation (and
			 * re-allocate for it) so drain never labels an
			 * unrotated buffer with swapped output dims. */
			if (!alloc_rot_frame(cam)) {
				cam->rotation = previous;
				alloc_rot_frame(cam);
			}
			/* Sync GPU rotation with the (possibly reverted)
			 * value; rotation==0 here clears it (=0), which
			 * re-enables the CPU path in drain. */
			apply_async_rotation(cam);
		}
	}

	if ((width & ~1u) != cam->width || (height & ~1u) != cam->height)
		open_reader(cam, width & ~1u, height & ~1u);
	pthread_mutex_unlock(&g_camera_lock);
}

/* libobs asks for the size of the frames the source outputs, which are the
 * rotated dimensions once a turn is applied. */
static uint32_t android_camera_width(void *data)
{
	struct android_camera *cam = data;
	uint32_t width;

	pthread_mutex_lock(&g_camera_lock);
	width = rotation_swaps_axes(cam->rotation) ? cam->height : cam->width;
	pthread_mutex_unlock(&g_camera_lock);
	return width;
}

static uint32_t android_camera_height(void *data)
{
	struct android_camera *cam = data;
	uint32_t height;

	pthread_mutex_lock(&g_camera_lock);
	height = rotation_swaps_axes(cam->rotation) ? cam->width : cam->height;
	pthread_mutex_unlock(&g_camera_lock);
	return height;
}

static bool image_plane(AImage *image, int plane, uint8_t **data,
			int32_t *row_stride, int32_t *pixel_stride)
{
	int32_t length = 0;

	if (AImage_getPlaneData(image, plane, data, &length) != AMEDIA_OK)
		return false;
	if (AImage_getPlaneRowStride(image, plane, row_stride) != AMEDIA_OK)
		return false;
	if (AImage_getPlanePixelStride(image, plane, pixel_stride) !=
	    AMEDIA_OK)
		return false;
	return true;
}

void mobile_android_camera_drain(void)
{
	struct android_camera *cam;
	AImage *image = NULL;
	uint8_t *yp = NULL, *up = NULL, *vp = NULL;
	int32_t y_row = 0, y_pix = 1, u_row = 0, u_pix = 1, v_row = 0,
		v_pix = 1;
	int32_t width = 0, height = 0;
	media_status_t status;
	struct obs_source_frame2 out;

	pthread_mutex_lock(&g_camera_lock);
	cam = g_camera;
	if (!cam || !cam->reader || !cam->frame)
		goto done;

	cam->ticks_since_frame++;
	status = AImageReader_acquireLatestImage(cam->reader, &image);
	if (status != AMEDIA_OK) {
		/* AMEDIA_ERROR_UNKNOWN_AGAIN just means "no image this
		 * tick", which is normal between frames — but ~90 ticks
		 * (~3 s at 30 fps) without one image while a session is
		 * supposedly streaming means the HAL is delivering
		 * nothing. Say so once per stall instead of failing
		 * silently (the Kotlin watchdog only sees frames_out
		 * frozen and cannot tell this apart from a size or
		 * plane drop). */
		if (!cam->no_frame_logged && cam->ticks_since_frame >= 90) {
			cam->no_frame_logged = true;
			blog(LOG_WARNING,
			     "android_camera: no image after %u ticks"
			     " (acquire=%d) reader=%ux%u frames_out=%llu",
			     cam->ticks_since_frame, (int)status,
			     cam->width, cam->height,
			     (unsigned long long)cam->frames_out);
		}
		goto done;
	}

	if (AImage_getWidth(image, &width) != AMEDIA_OK ||
	    AImage_getHeight(image, &height) != AMEDIA_OK ||
	    width <= 0 || height <= 0) {
		/* Was silent: images arriving with unreadable dims stalled
		 * the watchdog with no android_camera line at all. Same
		 * rate limit as the mismatch/plane drops below. */
		if (cam->drops_logged < 3) {
			cam->drops_logged++;
			blog(LOG_WARNING,
			     "android_camera: image size query failed"
			     " (reader %ux%u, frames_out=%llu)"
			     " — dropping frame",
			     cam->width, cam->height,
			     (unsigned long long)cam->frames_out);
		}
		goto done;
	}

	if ((uint32_t)width != cam->width || (uint32_t)height != cam->height) {
		/* The session was reconfigured behind our back. Do not rebuild the
		 * reader while we hold one of its images; drop the frame and let
		 * the next update() (or the Kotlin reattach) resize it.
		 * Rate-limited: at 30 fps an unfiltered warning here is
		 * pure log spam. */
		if (cam->drops_logged < 3) {
			cam->drops_logged++;
			blog(LOG_WARNING,
			     "android_camera: frame %dx%d does not match reader %ux%u",
			     width, height, cam->width, cam->height);
		}
		goto done;
	}

	if (!image_plane(image, 0, &yp, &y_row, &y_pix) ||
	    !image_plane(image, 1, &up, &u_row, &u_pix) ||
	    !image_plane(image, 2, &vp, &v_row, &v_pix)) {
		if (cam->drops_logged < 3) {
			cam->drops_logged++;
			blog(LOG_WARNING,
			     "android_camera: image plane query failed"
			     " (%dx%d, frames_out=%llu) — dropping frame",
			     width, height,
			     (unsigned long long)cam->frames_out);
		}
		goto done;
	}

	mobile_yuv420_to_nv12(cam->frame, cam->y_stride, yp, (size_t)y_row,
			      (size_t)y_pix, up, (size_t)u_row,
			      (size_t)u_pix, vp, (size_t)v_row,
			      (size_t)v_pix, (uint32_t)width,
			      (uint32_t)height);

	memset(&out, 0, sizeof(out));
	/* O4(b) spike: async_rotation == rotation means libobs rotates
	 * at draw time, so output the sensor frame as-is (frames_out
	 * still increments below). Any mismatch (e.g. rotation 0, or
	 * the spike reverted) keeps the CPU rotate fallback. */
	if (cam->rotation != 0 && cam->rot_frame &&
	    cam->async_rotation != cam->rotation) {
		bool swapped = rotation_swaps_axes(cam->rotation);

		mobile_nv12_rotate(cam->rot_frame, cam->rot_stride, cam->frame,
				   cam->y_stride, (uint32_t)width,
				   (uint32_t)height, cam->rotation);
		out.data[0] = cam->rot_frame;
		out.data[1] = cam->rot_frame +
			      cam->rot_stride * (swapped ? width : height);
		out.linesize[0] = (uint32_t)cam->rot_stride;
		out.linesize[1] = (uint32_t)cam->rot_stride;
		out.width = swapped ? (uint32_t)height : (uint32_t)width;
		out.height = swapped ? (uint32_t)width : (uint32_t)height;
	} else {
		out.data[0] = cam->frame;
		out.data[1] = cam->frame + cam->y_stride * cam->height;
		out.linesize[0] = (uint32_t)cam->y_stride;
		out.linesize[1] = (uint32_t)cam->uv_stride;
		out.width = (uint32_t)width;
		out.height = (uint32_t)height;
	}
	out.timestamp = os_gettime_ns();
	out.format = VIDEO_FORMAT_NV12;
	out.range = VIDEO_RANGE_PARTIAL;
	video_format_get_parameters(VIDEO_CS_709, VIDEO_RANGE_PARTIAL,
				    out.color_matrix, out.color_range_min,
				    out.color_range_max);

	obs_source_output_video2(cam->source, &out);
	cam->frames_out++;
	cam->ticks_since_frame = 0;
	cam->no_frame_logged = false;

done:
	if (image)
		AImage_delete(image);
	pthread_mutex_unlock(&g_camera_lock);
}

static void android_camera_tick(void *data, float seconds)
{
	(void)data;
	(void)seconds;
	mobile_android_camera_drain();
}

static obs_properties_t *android_camera_properties(void *data)
{
	obs_properties_t *props = obs_properties_create();

	(void)data;
	obs_properties_add_int(props, "width", "Width", 16, 4096, 2);
	obs_properties_add_int(props, "height", "Height", 16, 4096, 2);
	obs_properties_add_int(props, "fps", "Frames per second", 1, 120, 1);
	obs_properties_add_int(props, "rotation", "Rotation (clockwise)", 0,
			       270, 90);
	return props;
}

struct obs_source_info android_camera_info = {
	.id = "android_camera",
	.type = OBS_SOURCE_TYPE_INPUT,
	.output_flags = OBS_SOURCE_VIDEO | OBS_SOURCE_ASYNC_VIDEO |
			OBS_SOURCE_DO_NOT_SELF_MONITOR,
	.get_name = android_camera_name,
	.create = android_camera_create,
	.destroy = android_camera_destroy,
	.get_width = android_camera_width,
	.get_height = android_camera_height,
	.get_defaults = android_camera_defaults,
	.get_properties = android_camera_properties,
	.update = android_camera_update,
	.video_tick = android_camera_tick,
};

ANativeWindow *mobile_android_camera_window(void)
{
	ANativeWindow *window;

	pthread_mutex_lock(&g_camera_lock);
	if (!g_camera || g_camera->width < 16 || g_camera->height < 16) {
		pthread_mutex_unlock(&g_camera_lock);
		return NULL;
	}
	/* Retry even after a failure: a transient reader error must not be
	 * sticky for the source's whole life (Restart camera must recover). */
	if (!g_camera->window)
		open_reader(g_camera, g_camera->width, g_camera->height);
	window = g_camera->window;
	pthread_mutex_unlock(&g_camera_lock);
	return window;
}

uint64_t mobile_android_camera_frames(void)
{
	uint64_t frames;

	pthread_mutex_lock(&g_camera_lock);
	frames = g_camera ? g_camera->frames_out : 0;
	pthread_mutex_unlock(&g_camera_lock);
	return frames;
}
