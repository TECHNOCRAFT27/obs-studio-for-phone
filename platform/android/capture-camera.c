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
	media_status_t status;

	close_reader(cam);

	status = AImageReader_newWithUsage(
		width, height, AIMAGE_FORMAT_YUV_420_888,
		AHARDWAREBUFFER_USAGE_CPU_READ_OFTEN, 4, &cam->reader);
	if (status != AMEDIA_OK) {
		blog(LOG_ERROR, "android_camera: AImageReader_new failed: %d",
		     (int)status);
		cam->reader_failed = true;
		return false;
	}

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
	cam->frames_out = 0;
	bfree(cam->frame);
	cam->frame = bzalloc(cam->y_stride * (height + height / 2));
	if (!cam->frame || !alloc_rot_frame(cam)) {
		close_reader(cam);
		cam->reader_failed = true;
		return false;
	}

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
			cam->rotation = rotation;
			/* Reallocating the rotated frame is enough; the
			 * reader itself still produces sensor frames. */
			alloc_rot_frame(cam);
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
	struct obs_source_frame2 out;

	pthread_mutex_lock(&g_camera_lock);
	cam = g_camera;
	if (!cam || !cam->reader || !cam->frame)
		goto done;

	if (AImageReader_acquireLatestImage(cam->reader, &image) != AMEDIA_OK)
		goto done;

	if (AImage_getWidth(image, &width) != AMEDIA_OK ||
	    AImage_getHeight(image, &height) != AMEDIA_OK ||
	    width <= 0 || height <= 0)
		goto done;

	if ((uint32_t)width != cam->width || (uint32_t)height != cam->height) {
		/* The session was reconfigured behind our back. Do not rebuild the
		 * reader while we hold one of its images; drop the frame and let
		 * the next update() (or the Kotlin reattach) resize it. */
		blog(LOG_WARNING,
		     "android_camera: frame %dx%d does not match reader %ux%u",
		     width, height, cam->width, cam->height);
		goto done;
	}

	if (!image_plane(image, 0, &yp, &y_row, &y_pix) ||
	    !image_plane(image, 1, &up, &u_row, &u_pix) ||
	    !image_plane(image, 2, &vp, &v_row, &v_pix))
		goto done;

	mobile_yuv420_to_nv12(cam->frame, cam->y_stride, yp, (size_t)y_row,
			      (size_t)y_pix, up, (size_t)u_row,
			      (size_t)u_pix, vp, (size_t)v_row,
			      (size_t)v_pix, (uint32_t)width,
			      (uint32_t)height);

	memset(&out, 0, sizeof(out));
	if (cam->rotation != 0 && cam->rot_frame) {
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
