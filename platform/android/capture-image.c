#include "android-camera.h"

#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>

#include <libswscale/swscale.h>
#include <obs-module.h>
#include <util/bmem.h>
#include <util/platform.h>

/*
 * android_image — still picture source.
 *
 * The "path" setting names a raw image file whose layout follows the
 * "input_mode" setting: "nv12" (default) is a tight-stride NV12 file
 * (width*height luma bytes followed by half that many interleaved chroma
 * bytes); "argb" is a packed ARGB8888 file (width*height*4 bytes) that is
 * converted once, at load time, to tight NV12 with swscale. The
 * file is read once, on the first video_tick after create/update, into
 * a frame buffer with width-sized strides, and that same frame is handed
 * to libobs on every tick so it behaves like a frozen async source. A
 * missing, unreadable or undersized file only logs one error per
 * settings change and outputs nothing; it never crashes the tick.
 *
 * There is no window and no JNI singleton accessor into the frame: each
 * instance carries its own mutex and frame state. A latest-instance
 * pointer is still kept (below) purely so mobile_android_image_frames()
 * can mirror the camera/screen frame counters the core gate reads.
 * update() and
 * video_tick() run on different libobs threads and share the buffer, and
 * the lock is held across obs_source_output_video2() (which copies the
 * frame synchronously) so destroy() cannot free it mid-copy.
 */

struct android_image {
	obs_source_t *source;
	pthread_mutex_t lock;
	char *path;
	uint32_t width;
	uint32_t height;
	uint32_t fps;
	uint8_t *frame;
	size_t y_stride;
	/* True once `frame` holds the file contents. `error_logged` keeps a
	 * bad file from spamming the log on every tick; both reset whenever
	 * the settings change. */
	bool loaded;
	bool error_logged;
	/* File layout: false = tight NV12, true = packed ARGB8888 to be
	 * converted to NV12 at load. */
	bool argb_mode;
	uint64_t frames_out;
};

/* Latest live instance, for the frames accessor only (see header). Set
 * in create, cleared in destroy. Lock order is always g_image_lock
 * before the instance lock, never the reverse. */
static struct android_image *g_image;
static pthread_mutex_t g_image_lock = PTHREAD_MUTEX_INITIALIZER;

static const char *android_image_name(void *unused)
{
	(void)unused;
	return "Android Image (NV12 file)";
}

static void android_image_defaults(obs_data_t *settings)
{
	obs_data_set_default_int(settings, "width", 1280);
	obs_data_set_default_int(settings, "height", 720);
	obs_data_set_default_int(settings, "fps", 30);
	obs_data_set_default_string(settings, "path", "");
	obs_data_set_default_string(settings, "input_mode", "nv12");
}

/* Caller holds scr->lock (or is still in create). */
static void apply_settings(struct android_image *scr, obs_data_t *settings)
{
	uint32_t width = (uint32_t)obs_data_get_int(settings, "width");
	uint32_t height = (uint32_t)obs_data_get_int(settings, "height");
	const char *path = obs_data_get_string(settings, "path");
	const char *mode = obs_data_get_string(settings, "input_mode");
	bool argb_mode;
	uint32_t fps;

	if (!mode || !mode[0] || strcmp(mode, "nv12") == 0) {
		argb_mode = false;
	} else if (strcmp(mode, "argb") == 0) {
		argb_mode = true;
	} else {
		blog(LOG_WARNING,
		     "android_image: unknown input_mode '%s', using nv12", mode);
		argb_mode = false;
	}

	if (width < 16 || height < 16) {
		width = 1280;
		height = 720;
	}
	width &= ~1u;
	height &= ~1u;

	fps = (uint32_t)obs_data_get_int(settings, "fps");
	if (fps < 1)
		fps = 30;

	if (width != scr->width || height != scr->height ||
	    argb_mode != scr->argb_mode || !path || !scr->path ||
	    strcmp(path, scr->path) != 0) {
		bfree(scr->frame);
		scr->frame = NULL;
		scr->loaded = false;
		scr->error_logged = false;
		/* Reloading means no frame of the new file has been output
		 * yet; reset the counter like camera does on reader reopen,
		 * so a frames==0 gate cannot read a stale count. */
		scr->frames_out = 0;
		scr->width = width;
		scr->height = height;
		scr->argb_mode = argb_mode;
		scr->y_stride = width;
		bfree(scr->path);
		scr->path = bstrdup(path ? path : "");
	}
	scr->fps = fps;
}

/* Caller holds scr->lock. Converts packed ARGB8888 (src, tight
 * width*4 stride) into scr->frame as tight NV12. One-shot: the swscale
 * context exists only for this call. */
static bool convert_argb_to_nv12(struct android_image *scr, uint8_t *src)
{
	struct SwsContext *sws = sws_getContext(
		(int)scr->width, (int)scr->height, AV_PIX_FMT_ARGB,
		(int)scr->width, (int)scr->height, AV_PIX_FMT_NV12,
		SWS_BILINEAR, NULL, NULL, NULL);
	const uint8_t *src_data[4] = {src, NULL, NULL, NULL};
	int src_linesize[4] = {(int)(scr->width * 4), 0, 0, 0};
	uint8_t *dst_data[4] = {scr->frame,
				scr->frame + scr->y_stride * scr->height, NULL,
				NULL};
	int dst_linesize[4] = {(int)scr->y_stride, (int)scr->y_stride, 0, 0};

	if (!sws) {
		blog(LOG_ERROR, "android_image: sws_getContext(ARGB->NV12) failed");
		return false;
	}
	sws_scale(sws, src_data, src_linesize, 0, (int)scr->height, dst_data,
		  dst_linesize);
	sws_freeContext(sws);
	return true;
}

/* Caller holds scr->lock. Reads the configured file exactly once per
 * settings change; on any failure `frame` stays NULL and one error is
 * logged. */
static void load_frame_once(struct android_image *scr)
{
	FILE *fp;
	uint8_t *src = NULL;
	size_t nv12_size = scr->y_stride * (scr->height + scr->height / 2);
	size_t expected =
		scr->argb_mode ? (size_t)scr->width * scr->height * 4 : nv12_size;
	size_t got;

	if (scr->loaded || scr->error_logged)
		return;

	if (!scr->path || !scr->path[0]) {
		blog(LOG_ERROR, "android_image: no file path configured");
		scr->error_logged = true;
		return;
	}

	fp = fopen(scr->path, "rb");
	if (!fp) {
		blog(LOG_ERROR, "android_image: cannot open '%s': %s",
		     scr->path, strerror(errno));
		scr->error_logged = true;
		return;
	}

	scr->frame = bzalloc(nv12_size);
	if (!scr->frame) {
		blog(LOG_ERROR, "android_image: out of memory (%zu bytes)",
		     nv12_size);
		scr->error_logged = true;
		fclose(fp);
		return;
	}
	if (scr->argb_mode) {
		src = bzalloc(expected);
		if (!src) {
			blog(LOG_ERROR, "android_image: out of memory (%zu bytes)",
			     expected);
			bfree(scr->frame);
			scr->frame = NULL;
			scr->error_logged = true;
			fclose(fp);
			return;
		}
	}

	/* (Re)opening the file: nothing from it has been handed out yet. */
	scr->frames_out = 0;
	got = fread(scr->argb_mode ? src : scr->frame, 1, expected, fp);
	fclose(fp);
	if (got != expected) {
		blog(LOG_ERROR,
		     "android_image: '%s' has %zu bytes, expected %zu for %ux%u %s",
		     scr->path, got, expected, scr->width, scr->height,
		     scr->argb_mode ? "ARGB8888" : "NV12");
		bfree(src);
		bfree(scr->frame);
		scr->frame = NULL;
		scr->error_logged = true;
		return;
	}

	if (scr->argb_mode) {
		bool ok = convert_argb_to_nv12(scr, src);

		bfree(src);
		if (!ok) {
			bfree(scr->frame);
			scr->frame = NULL;
			scr->error_logged = true;
			return;
		}
	}

	scr->loaded = true;
}

static void *android_image_create(obs_data_t *settings, obs_source_t *source)
{
	struct android_image *scr = bzalloc(sizeof(*scr));

	if (!scr)
		return NULL;
	scr->source = source;
	pthread_mutex_init(&scr->lock, NULL);
	apply_settings(scr, settings);

	pthread_mutex_lock(&g_image_lock);
	g_image = scr;
	pthread_mutex_unlock(&g_image_lock);
	return scr;
}

static void android_image_destroy(void *data)
{
	struct android_image *scr = data;

	if (!scr)
		return;
	pthread_mutex_lock(&g_image_lock);
	if (g_image == scr)
		g_image = NULL;
	pthread_mutex_unlock(&g_image_lock);
	pthread_mutex_lock(&scr->lock);
	bfree(scr->frame);
	scr->frame = NULL;
	bfree(scr->path);
	scr->path = NULL;
	pthread_mutex_unlock(&scr->lock);
	pthread_mutex_destroy(&scr->lock);
	bfree(scr);
}

static void android_image_update(void *data, obs_data_t *settings)
{
	struct android_image *scr = data;

	pthread_mutex_lock(&scr->lock);
	apply_settings(scr, settings);
	pthread_mutex_unlock(&scr->lock);
}

static uint32_t android_image_width(void *data)
{
	struct android_image *scr = data;
	uint32_t width;

	pthread_mutex_lock(&scr->lock);
	width = scr->width;
	pthread_mutex_unlock(&scr->lock);
	return width;
}

static uint32_t android_image_height(void *data)
{
	struct android_image *scr = data;
	uint32_t height;

	pthread_mutex_lock(&scr->lock);
	height = scr->height;
	pthread_mutex_unlock(&scr->lock);
	return height;
}

static void android_image_tick(void *data, float seconds)
{
	struct android_image *scr = data;
	struct obs_source_frame2 out;

	(void)seconds;

	pthread_mutex_lock(&scr->lock);
	load_frame_once(scr);
	if (!scr->frame)
		goto done;

	memset(&out, 0, sizeof(out));
	out.data[0] = scr->frame;
	out.data[1] = scr->frame + scr->y_stride * scr->height;
	out.linesize[0] = (uint32_t)scr->y_stride;
	out.linesize[1] = (uint32_t)scr->y_stride;
	out.width = scr->width;
	out.height = scr->height;
	out.timestamp = os_gettime_ns();
	out.format = VIDEO_FORMAT_NV12;
	out.range = VIDEO_RANGE_PARTIAL;
	video_format_get_parameters(VIDEO_CS_709, VIDEO_RANGE_PARTIAL,
				    out.color_matrix, out.color_range_min,
				    out.color_range_max);

	obs_source_output_video2(scr->source, &out);
	scr->frames_out++;

done:
	pthread_mutex_unlock(&scr->lock);
}

static obs_properties_t *android_image_properties(void *data)
{
	obs_properties_t *props = obs_properties_create();

	(void)data;
	obs_property_t *mode;

	obs_properties_add_path(props, "path", "Image file", OBS_PATH_FILE,
				"*.nv12;*.argb", NULL);
	mode = obs_properties_add_list(props, "input_mode", "Input mode",
				       OBS_COMBO_TYPE_LIST,
				       OBS_COMBO_FORMAT_STRING);
	obs_property_list_add_string(mode, "NV12 (raw)", "nv12");
	obs_property_list_add_string(mode, "ARGB8888 (converted)", "argb");
	obs_properties_add_int(props, "width", "Width", 16, 4096, 2);
	obs_properties_add_int(props, "height", "Height", 16, 4096, 2);
	obs_properties_add_int(props, "fps", "Frames per second", 1, 120, 1);
	return props;
}

struct obs_source_info android_image_info = {
	.id = "android_image",
	.type = OBS_SOURCE_TYPE_INPUT,
	.output_flags = OBS_SOURCE_VIDEO | OBS_SOURCE_ASYNC_VIDEO |
			OBS_SOURCE_DO_NOT_SELF_MONITOR,
	.get_name = android_image_name,
	.create = android_image_create,
	.destroy = android_image_destroy,
	.get_width = android_image_width,
	.get_height = android_image_height,
	.get_defaults = android_image_defaults,
	.get_properties = android_image_properties,
	.update = android_image_update,
	.video_tick = android_image_tick,
};

uint64_t mobile_android_image_frames(void)
{
	uint64_t frames = 0;

	pthread_mutex_lock(&g_image_lock);
	if (g_image) {
		pthread_mutex_lock(&g_image->lock);
		frames = g_image->frames_out;
		pthread_mutex_unlock(&g_image->lock);
	}
	pthread_mutex_unlock(&g_image_lock);
	return frames;
}
