#include <media/NdkMediaCodec.h>
#include <media/NdkMediaExtractor.h>
#include <media/NdkMediaFormat.h>

#include <pthread.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include <obs-module.h>
#include <util/bmem.h>
#include <util/platform.h>

/*
 * android_video — MediaCodec-decoded video-file source (SPIKE, unwired).
 *
 * No picker/UI and no registration yet: the Media Engineer owns the file
 * picker (Kotlin hands us a real filesystem path via the "path" setting,
 * e.g. by copying a content:// pick into app storage first), and the
 * Coordinator wires this file after review:
 *   1. platform/android/CMakeLists.txt: add capture-video.c to the
 *      obsphone target_sources (mediandk is already linked there, which
 *      provides AMediaExtractor/AMediaCodec/AMediaFormat);
 *   2. core/module-registry.c: extern + obs_register_source(&android_video_info);
 *   3. optionally platform/android/android-camera.h (declare
 *      android_video_info + mobile_android_video_frames()) and
 *      core/mobile-context.c (first-frame gate for the video source,
 *      mirroring mobile_android_image_frames()).
 *
 * Settings:
 *   "path"  string, mp4/other extractor-readable video file (required).
 *   "loop"  bool-int: truthy (bool true or int != 0) loops on EOF.
 *   "fps"   int, 0 = file frame rate (track "frame-rate", clamped, else
 *           30); >0 paces output at that rate instead.
 *
 * Decode runs on the video_tick thread with zero-timeout dequeues only
 * (bounded pump tries), so the tick can never block on the codec. Each
 * decoded frame is CPU-copied to tight NV12 (stride == width) honouring
 * the output format's stride/slice-height/color-format, the same layout
 * discipline as encoder-mediacodec.c, then handed to libobs via
 * obs_source_output_video2 with synthetic monotonic timestamps spaced
 * by the effective frame interval. At most a few frames are output per
 * tick, so a file faster than the canvas tick still advances at file
 * rate (the async queue drops intermediates for display).
 *
 * On EOF: with loop, the codec EOS is drained, the extractor seeks to
 * 0 and the codec is flushed (stop/start fallback) and feeding resumes;
 * without loop the source simply stops outputting.
 *
 * A bad path, non-video file, unsupported codec or decode format logs
 * once per settings change and outputs nothing; it never crashes the
 * tick. create/update open the file eagerly (the probe is fast) so
 * get_width/get_height are correct immediately; the per-instance mutex
 * (held across obs_source_output_video2, which copies synchronously)
 * guards the codec/extractor/frame against update/destroy, mirroring
 * capture-image.c.
 *
 * Spike limits: first video track only, no audio, no rotation/crop/
 * SAR/HDR handling, semi-planar output assumed NV12-ordered (an NV21
 * decoder would swap chroma), CPU copy per frame (no Surface path).
 */

#define COLOR_FORMAT_YUV420_PLANAR 19
#define COLOR_FORMAT_YUV420_SEMIPLANAR 21
#define COLOR_FORMAT_VENDOR_SEMIPLANAR 0x7f000001
#define COLOR_FORMAT_VENDOR_PLANAR 0x7f000002

/* Bounded non-blocking pump per decode attempt, and bounded catch-up
 * outputs per tick: enough to feed a decoder's latency without ever
 * spinning on the video thread. */
#define AV_PUMP_TRIES 32
#define AV_MAX_OUTPUTS_PER_TICK 4
#define AV_DEFAULT_FPS 30
#define AV_MAX_FPS 240

struct android_video {
	obs_source_t *source;
	pthread_mutex_t lock;

	char *path;
	bool loop;
	uint32_t fps_setting; /* 0 = file rate */

	AMediaExtractor *extractor;
	AMediaCodec *codec;
	char *mime;
	uint32_t width;
	uint32_t height;
	uint32_t file_fps;
	/* Decoder output layout (never assume tight NV12). */
	uint32_t stride;
	uint32_t slice_height;
	int32_t color_format;

	/* Tight NV12, stride == width. */
	uint8_t *frame;

	bool opened;
	bool failed; /* logged + stopped until settings change */
	bool error_logged;
	bool finished; /* EOF reached with loop off */
	bool eof_logged;
	bool input_eos; /* codec EOS queued */
	bool restart_on_eos; /* loop decision captured at EOS queue */

	int64_t next_due_ns; /* 0 = next frame ASAP */
	uint64_t frames_out;
};

/* Latest live instance, for the frames accessor only (mirrors
 * capture-image.c). Lock order: g_video_lock before instance lock. */
static struct android_video *g_video;
static pthread_mutex_t g_video_lock = PTHREAD_MUTEX_INITIALIZER;

static const char *android_video_name(void *unused)
{
	(void)unused;
	return "Android Video (MediaCodec file)";
}

static void android_video_defaults(obs_data_t *settings)
{
	obs_data_set_default_string(settings, "path", "");
	/* "loop" is bool-int: accept either a bool or an int from the
	 * caller, so register both defaults (a real value of either
	 * type wins over both). */
	obs_data_set_default_bool(settings, "loop", false);
	obs_data_set_default_int(settings, "loop", 0);
	obs_data_set_default_int(settings, "fps", 0);
}

/* Caller holds v->lock (or is still in create). Logs once per settings
 * change, then stops the source: `failed` keeps tick a no-op. */
static void fail_locked(struct android_video *v, const char *fmt, ...)
{
	char msg[512];
	va_list args;

	v->failed = true;
	if (v->error_logged)
		return;
	v->error_logged = true;
	va_start(args, fmt);
	vsnprintf(msg, sizeof(msg), fmt, args);
	va_end(args);
	blog(LOG_ERROR, "android_video: %s", msg);
}

/* Caller holds v->lock. */
static void close_locked(struct android_video *v)
{
	if (v->codec) {
		AMediaCodec_stop(v->codec);
		AMediaCodec_delete(v->codec);
		v->codec = NULL;
	}
	if (v->extractor) {
		AMediaExtractor_delete(v->extractor);
		v->extractor = NULL;
	}
	bfree(v->mime);
	v->mime = NULL;
	bfree(v->frame);
	v->frame = NULL;
	v->opened = false;
	v->input_eos = false;
	v->restart_on_eos = false;
	v->finished = false;
}

/* Caller holds v->lock. Pull stride/slice-height/color-format (and,
 * when the format reports them, width/height) off an output format,
 * clamping exactly like encoder-mediacodec.c's input-format read.
 * Reallocates the tight frame if the reported size changed. */
static void apply_output_format_locked(struct android_video *v,
				       AMediaFormat *fmt)
{
	int32_t value;
	uint32_t width = v->width, height = v->height;

	if (!fmt)
		return;
	if (AMediaFormat_getInt32(fmt, AMEDIAFORMAT_KEY_WIDTH, &value) &&
	    value >= 16)
		width = (uint32_t)(value & ~1);
	if (AMediaFormat_getInt32(fmt, AMEDIAFORMAT_KEY_HEIGHT, &value) &&
	    value >= 16)
		height = (uint32_t)(value & ~1);

	v->stride = width;
	v->slice_height = height;
	v->color_format = COLOR_FORMAT_YUV420_SEMIPLANAR;
	if (AMediaFormat_getInt32(fmt, AMEDIAFORMAT_KEY_STRIDE, &value) &&
	    value > 0)
		v->stride = (uint32_t)value;
	if (AMediaFormat_getInt32(fmt, AMEDIAFORMAT_KEY_SLICE_HEIGHT,
				  &value) &&
	    value > 0)
		v->slice_height = (uint32_t)value;
	if (AMediaFormat_getInt32(fmt, AMEDIAFORMAT_KEY_COLOR_FORMAT,
				  &value))
		v->color_format = value;
	if (v->stride < width)
		v->stride = width;
	if (v->slice_height < height)
		v->slice_height = height;

	if (width != v->width || height != v->height) {
		bfree(v->frame);
		v->frame = bzalloc((size_t)width * height * 3 / 2);
		v->width = width;
		v->height = height;
		if (!v->frame)
			fail_locked(v, "out of memory for %ux%u frame",
				    width, height);
	}
}

/* Caller holds v->lock. Opens extractor+decoder for v->path and probes
 * the first video track. Returns false (logged once) on any failure. */
static bool open_locked(struct android_video *v)
{
	AMediaFormat *fmt = NULL;
	media_status_t status;
	size_t tracks, i;
	void *csd0 = NULL, *csd1 = NULL;
	size_t csd0_size = 0, csd1_size = 0;
	int32_t value;

	if (v->opened)
		return true;
	if (!v->path || !v->path[0]) {
		fail_locked(v, "no file path configured");
		return false;
	}

	v->extractor = AMediaExtractor_new();
	if (!v->extractor) {
		fail_locked(v, "AMediaExtractor_new failed");
		return false;
	}
	status = AMediaExtractor_setDataSource(v->extractor, v->path);
	if (status != AMEDIA_OK) {
		fail_locked(v, "cannot open '%s' (status %d)", v->path,
			    (int)status);
		goto fail;
	}

	tracks = AMediaExtractor_getTrackCount(v->extractor);
	for (i = 0; i < tracks; i++) {
		const char *mime = NULL;

		fmt = AMediaExtractor_getTrackFormat(v->extractor, i);
		if (!fmt)
			continue;
		if (AMediaFormat_getString(fmt, AMEDIAFORMAT_KEY_MIME,
					   &mime) &&
		    mime && strncmp(mime, "video/", 6) == 0)
			break;
		AMediaFormat_delete(fmt);
		fmt = NULL;
	}
	if (!fmt) {
		fail_locked(v, "'%s' has no video track", v->path);
		goto fail;
	}

	{
		const char *mime = NULL;

		if (!AMediaFormat_getString(fmt, AMEDIAFORMAT_KEY_MIME,
					    &mime) ||
		    !mime || !mime[0]) {
			fail_locked(v, "video track has no mime type");
			AMediaFormat_delete(fmt);
			goto fail;
		}
		v->mime = bstrdup(mime);
		if (!v->mime) {
			fail_locked(v, "out of memory copying mime type");
			AMediaFormat_delete(fmt);
			goto fail;
		}
	}
	v->width = 0;
	v->height = 0;
	if (AMediaFormat_getInt32(fmt, AMEDIAFORMAT_KEY_WIDTH, &value) &&
	    value >= 16)
		v->width = (uint32_t)(value & ~1);
	if (AMediaFormat_getInt32(fmt, AMEDIAFORMAT_KEY_HEIGHT, &value) &&
	    value >= 16)
		v->height = (uint32_t)(value & ~1);
	if (!v->width || !v->height) {
		fail_locked(v, "video track has no usable size");
		AMediaFormat_delete(fmt);
		goto fail;
	}

	v->file_fps = 0;
	{
		float rate = 0.f;

		if (AMediaFormat_getFloat(fmt, AMEDIAFORMAT_KEY_FRAME_RATE,
					  &rate) &&
		    rate >= 1.f && rate <= (float)AV_MAX_FPS)
			v->file_fps = (uint32_t)(rate + 0.5f);
		else if (AMediaFormat_getInt32(fmt,
					       AMEDIAFORMAT_KEY_FRAME_RATE,
					       &value) &&
			 value >= 1 && value <= AV_MAX_FPS)
			v->file_fps = (uint32_t)value;
	}

	/* Codec-specific data (SPS/PPS etc.) must reach the decoder.
	 * getBuffer hands out pointers owned by the track format, so
	 * duplicate the bytes now: the format is deleted below, and
	 * the copies are what we hand to configure (and bfree). */
	{
		void *raw = NULL;
		size_t raw_size = 0;

		if (AMediaFormat_getBuffer(fmt, AMEDIAFORMAT_KEY_CSD_0,
					   &raw, &raw_size) &&
		    raw && raw_size) {
			csd0 = bmalloc(raw_size);
			if (csd0) {
				memcpy(csd0, raw, raw_size);
				csd0_size = raw_size;
			}
		}
		raw = NULL;
		raw_size = 0;
		if (AMediaFormat_getBuffer(fmt, AMEDIAFORMAT_KEY_CSD_1,
					   &raw, &raw_size) &&
		    raw && raw_size) {
			csd1 = bmalloc(raw_size);
			if (csd1) {
				memcpy(csd1, raw, raw_size);
				csd1_size = raw_size;
			}
		}
	}
	AMediaFormat_delete(fmt);
	fmt = NULL;

	v->stride = v->width;
	v->slice_height = v->height;
	v->color_format = COLOR_FORMAT_YUV420_SEMIPLANAR;
	v->frame = bzalloc((size_t)v->width * v->height * 3 / 2);
	if (!v->frame) {
		fail_locked(v, "out of memory for %ux%u frame", v->width,
			    v->height);
		goto fail;
	}

	v->codec = AMediaCodec_createDecoderByType(v->mime);
	if (!v->codec) {
		fail_locked(v, "no decoder for %s", v->mime ? v->mime : "?");
		goto fail;
	}

	/* Configure, asking for semi-planar output first (attempt 0):
	 * getOutputFormat tells us what was actually granted, and
	 * copy_output_locked handles planar too. Some decoders reject
	 * an explicit color-format, so on failure recreate the codec
	 * and retry without the key (attempt 1) before giving up. */
	status = AMEDIA_ERROR_UNKNOWN;
	{
		int attempt;

		for (attempt = 0; attempt < 2; attempt++) {
			fmt = AMediaFormat_new();
			AMediaFormat_setString(fmt, AMEDIAFORMAT_KEY_MIME,
					       v->mime);
			AMediaFormat_setInt32(fmt, AMEDIAFORMAT_KEY_WIDTH,
					      (int32_t)v->width);
			AMediaFormat_setInt32(fmt, AMEDIAFORMAT_KEY_HEIGHT,
					      (int32_t)v->height);
			if (attempt == 0)
				AMediaFormat_setInt32(
					fmt, AMEDIAFORMAT_KEY_COLOR_FORMAT,
					COLOR_FORMAT_YUV420_SEMIPLANAR);
			if (csd0 && csd0_size)
				AMediaFormat_setBuffer(
					fmt, AMEDIAFORMAT_KEY_CSD_0, csd0,
					csd0_size);
			if (csd1 && csd1_size)
				AMediaFormat_setBuffer(
					fmt, AMEDIAFORMAT_KEY_CSD_1, csd1,
					csd1_size);

			status = AMediaCodec_configure(v->codec, fmt, NULL,
						       NULL, 0);
			AMediaFormat_delete(fmt);
			fmt = NULL;
			if (status == AMEDIA_OK)
				break;
			if (attempt == 0) {
				AMediaCodec_delete(v->codec);
				v->codec = AMediaCodec_createDecoderByType(
					v->mime);
				if (!v->codec) {
					fail_locked(v,
						    "no decoder for %s",
						    v->mime);
					goto fail;
				}
			}
		}
	}
	bfree(csd0);
	bfree(csd1);
	csd0 = csd1 = NULL;
	if (status != AMEDIA_OK) {
		fail_locked(v, "decoder configure failed for %s: %d",
			    v->mime, (int)status);
		goto fail;
	}

	status = AMediaCodec_start(v->codec);
	if (status != AMEDIA_OK) {
		fail_locked(v, "decoder start failed: %d", (int)status);
		goto fail;
	}

	/* The layout the codec actually accepted (stride/slice-height
	 * padding is device-specific; never assume tight NV12). */
	fmt = AMediaCodec_getOutputFormat(v->codec);
	apply_output_format_locked(v, fmt);
	if (fmt)
		AMediaFormat_delete(fmt);
	if (v->failed)
		goto fail;

	v->opened = true;
	v->input_eos = false;
	v->restart_on_eos = false;
	v->finished = false;
	v->next_due_ns = 0;
	blog(LOG_INFO,
	     "android_video: opened '%s' %ux%u %s file_fps=%u fps_setting=%u loop=%d",
	     v->path, v->width, v->height, v->mime, v->file_fps,
	     v->fps_setting, v->loop ? 1 : 0);
	return true;

fail:
	bfree(csd0);
	bfree(csd1);
	close_locked(v);
	return false;
}

/* Caller holds v->lock. Reads settings; a changed path reopens the
 * file immediately (resetting the once-log and frames_out, like
 * capture-image.c reloads), loop/fps changes apply live. */
static void apply_settings_locked(struct android_video *v,
				  obs_data_t *settings)
{
	const char *path = obs_data_get_string(settings, "path");
	long long fps = obs_data_get_int(settings, "fps");

	/* bool-int: accept "loop" as bool or as int (see defaults). */
	v->loop = obs_data_get_bool(settings, "loop") ||
		  obs_data_get_int(settings, "loop") != 0;
	v->fps_setting = fps > 0 ? (uint32_t)fps : 0;
	if (v->fps_setting > AV_MAX_FPS)
		v->fps_setting = AV_MAX_FPS;

	if (!path)
		path = "";
	if (v->path && strcmp(path, v->path) == 0)
		return;

	close_locked(v);
	bfree(v->path);
	v->path = bstrdup(path);
	v->width = 0;
	v->height = 0;
	v->file_fps = 0;
	v->failed = false;
	v->error_logged = false;
	v->eof_logged = false;
	v->next_due_ns = 0;
	/* Nothing from the new file has been output yet. */
	v->frames_out = 0;

	open_locked(v);
}

/* Caller holds v->lock. Looping restart after the codec reported EOS:
 * seek the extractor to the start and flush the codec (stop/start if
 * flush is rejected after EOS on this device). */
static bool restart_after_eos_locked(struct android_video *v)
{
	media_status_t status;

	status = AMediaExtractor_seekTo(v->extractor, 0,
					AMEDIAEXTRACTOR_SEEK_CLOSEST_SYNC);
	if (status != AMEDIA_OK) {
		fail_locked(v, "loop seek failed: %d", (int)status);
		return false;
	}
	status = AMediaCodec_flush(v->codec);
	if (status != AMEDIA_OK) {
		status = AMediaCodec_stop(v->codec);
		if (status == AMEDIA_OK)
			status = AMediaCodec_start(v->codec);
	}
	if (status != AMEDIA_OK) {
		fail_locked(v, "codec restart after EOS failed: %d",
			    (int)status);
		return false;
	}
	v->input_eos = false;
	v->restart_on_eos = false;
	return true;
}

/* Caller holds v->lock. Copies one decoder output buffer (src/size
 * already bounded by the codec) into the tight NV12 frame, honouring
 * stride/slice-height and planar vs semi-planar layout. */
static bool copy_output_locked(struct android_video *v, const uint8_t *src,
			       size_t src_size)
{
	size_t need_y = (size_t)v->stride * v->slice_height;
	uint32_t row;

	if (!v->frame)
		return false;

	if (v->color_format == COLOR_FORMAT_YUV420_PLANAR ||
	    v->color_format == COLOR_FORMAT_VENDOR_PLANAR) {
		size_t plane = (size_t)(v->stride / 2) * (v->slice_height / 2);
		const uint8_t *u_src = src + need_y;
		const uint8_t *v_src = u_src + plane;

		if (src_size < need_y + 2 * plane)
			return false;
		for (row = 0; row < v->height; row++)
			memcpy(v->frame + (size_t)row * v->width,
			       src + (size_t)row * v->stride, v->width);
		for (row = 0; row < v->height / 2; row++) {
			const uint8_t *u_row =
				u_src + (size_t)row * (v->stride / 2);
			const uint8_t *v_row =
				v_src + (size_t)row * (v->stride / 2);
			uint8_t *uv = v->frame +
				      (size_t)v->width * v->height +
				      (size_t)row * v->width;
			uint32_t x;

			for (x = 0; x < v->width / 2; x++) {
				uv[x * 2] = u_row[x];
				uv[x * 2 + 1] = v_row[x];
			}
		}
		return true;
	}

	/* Semi-planar NV12: Y plane followed by interleaved UV. */
	if (src_size < need_y + need_y / 2)
		return false;
	for (row = 0; row < v->height; row++)
		memcpy(v->frame + (size_t)row * v->width,
		       src + (size_t)row * v->stride, v->width);
	for (row = 0; row < v->height / 2; row++)
		memcpy(v->frame + (size_t)v->width * v->height +
			       (size_t)row * v->width,
		       src + need_y + (size_t)row * v->stride, v->width);
	return true;
}

/* Caller holds v->lock. Pumps extractor->codec until one frame lands
 * in v->frame (true) or no frame is available this tick (false:
 * still decoding, EOS reached, or failure logged). Never blocks. */
static bool decode_one_locked(struct android_video *v)
{
	int tries;

	if (!v->codec || !v->extractor || v->finished || v->failed)
		return false;

	for (tries = 0; tries < AV_PUMP_TRIES; tries++) {
		AMediaCodecBufferInfo info;
		ssize_t index;

		if (!v->input_eos) {
			index = AMediaCodec_dequeueInputBuffer(v->codec, 0);
			if (index >= 0) {
				size_t cap = 0;
				uint8_t *inbuf = AMediaCodec_getInputBuffer(
					v->codec, (size_t)index, &cap);
				ssize_t sample = inbuf
						       ? AMediaExtractor_getSampleSize(
							       v->extractor)
						       : -1;

				if (!inbuf || cap == 0) {
					AMediaCodec_queueInputBuffer(
						v->codec, index, 0, 0, 0, 0);
				} else if (sample > (ssize_t)cap) {
					fail_locked(v,
						    "sample too large for codec input (%zd > %zu bytes)",
						    sample, cap);
					return false;
				} else if (sample > 0) {
					ssize_t got = AMediaExtractor_readSampleData(
						v->extractor, inbuf, cap);
					int64_t pts = AMediaExtractor_getSampleTime(v->extractor);

					if (got != sample) {
						fail_locked(v,
							    "extractor read %zd of %zd sample bytes",
							    got, sample);
						return false;
					}
					AMediaCodec_queueInputBuffer(
						v->codec, index, 0, got, pts, 0);
					AMediaExtractor_advance(v->extractor);
				} else {
					/* EOF: queue EOS on this input
					 * slot; pending outputs drain
					 * before the EOS output. */
					AMediaCodec_queueInputBuffer(
						v->codec, index, 0, 0, 0,
						AMEDIACODEC_BUFFER_FLAG_END_OF_STREAM);
					v->input_eos = true;
					v->restart_on_eos = v->loop;
				}
			}
		}

		index = AMediaCodec_dequeueOutputBuffer(v->codec, &info, 0);
		if (index == AMEDIACODEC_INFO_OUTPUT_FORMAT_CHANGED) {
			AMediaFormat *fmt =
				AMediaCodec_getOutputFormat(v->codec);

			apply_output_format_locked(v, fmt);
			if (fmt)
				AMediaFormat_delete(fmt);
			if (v->failed)
				return false;
			continue;
		}
		if (index < 0)
			continue; /* try again later / no output yet */

		{
			size_t cap = 0;
			uint8_t *outbuf = AMediaCodec_getOutputBuffer(
				v->codec, (size_t)index, &cap);
			bool eos = (info.flags &
				    AMEDIACODEC_BUFFER_FLAG_END_OF_STREAM) != 0;

			if (!eos && info.size > 0 && outbuf &&
			    info.offset >= 0 &&
			    (size_t)info.offset + (size_t)info.size <= cap &&
			    copy_output_locked(v, outbuf + info.offset,
					       (size_t)info.size)) {
				AMediaCodec_releaseOutputBuffer(v->codec,
								index, false);
				return true;
			}
			AMediaCodec_releaseOutputBuffer(v->codec, index,
							false);

			if (!eos && info.size > 0) {
				fail_locked(v,
					    "unsupported decoder output (color=%d stride=%u slice_height=%u size=%d)",
					    v->color_format, v->stride,
					    v->slice_height, info.size);
				return false;
			}
			if (eos) {
				if (v->restart_on_eos) {
					/* Loop: restart and keep
					 * pumping within this call's
					 * bounded tries (never recurse:
					 * an empty/short file would
					 * otherwise spin the stack). */
					if (!restart_after_eos_locked(v))
						return false;
					continue;
				}
				v->finished = true;
				if (!v->eof_logged) {
					v->eof_logged = true;
					blog(LOG_INFO,
					     "android_video: '%s' finished (%llu frames)",
					     v->path,
					     (unsigned long long)v->frames_out);
				}
				return false;
			}
			/* Empty output buffer: keep pumping. */
		}
	}
	return false;
}

static uint32_t effective_fps_locked(struct android_video *v)
{
	if (v->fps_setting)
		return v->fps_setting;
	if (v->file_fps >= 1 && v->file_fps <= AV_MAX_FPS)
		return v->file_fps;
	return AV_DEFAULT_FPS;
}

static void *android_video_create(obs_data_t *settings,
				  obs_source_t *source)
{
	struct android_video *v = bzalloc(sizeof(*v));

	if (!v)
		return NULL;
	v->source = source;
	pthread_mutex_init(&v->lock, NULL);
	apply_settings_locked(v, settings);

	pthread_mutex_lock(&g_video_lock);
	g_video = v;
	pthread_mutex_unlock(&g_video_lock);
	return v;
}

static void android_video_destroy(void *data)
{
	struct android_video *v = data;

	if (!v)
		return;
	pthread_mutex_lock(&g_video_lock);
	if (g_video == v)
		g_video = NULL;
	pthread_mutex_unlock(&g_video_lock);

	pthread_mutex_lock(&v->lock);
	close_locked(v);
	bfree(v->path);
	v->path = NULL;
	pthread_mutex_unlock(&v->lock);
	pthread_mutex_destroy(&v->lock);
	bfree(v);
}

static void android_video_update(void *data, obs_data_t *settings)
{
	struct android_video *v = data;

	pthread_mutex_lock(&v->lock);
	apply_settings_locked(v, settings);
	pthread_mutex_unlock(&v->lock);
}

static uint32_t android_video_width(void *data)
{
	struct android_video *v = data;
	uint32_t width;

	pthread_mutex_lock(&v->lock);
	width = v->width;
	pthread_mutex_unlock(&v->lock);
	return width;
}

static uint32_t android_video_height(void *data)
{
	struct android_video *v = data;
	uint32_t height;

	pthread_mutex_lock(&v->lock);
	height = v->height;
	pthread_mutex_unlock(&v->lock);
	return height;
}

static void android_video_tick(void *data, float seconds)
{
	struct android_video *v = data;
	int64_t interval_ns;
	int outputs;

	(void)seconds;

	pthread_mutex_lock(&v->lock);
	if (v->failed || v->finished)
		goto done;
	if (!v->opened && !open_locked(v))
		goto done;

	interval_ns = 1000000000LL / (int64_t)effective_fps_locked(v);

	for (outputs = 0; outputs < AV_MAX_OUTPUTS_PER_TICK; outputs++) {
		int64_t now = os_gettime_ns();
		struct obs_source_frame2 frame;
		int64_t base;

		if (v->next_due_ns && now < v->next_due_ns)
			break;
		if (!decode_one_locked(v))
			break;

		base = v->next_due_ns ? v->next_due_ns : now;
		memset(&frame, 0, sizeof(frame));
		frame.data[0] = v->frame;
		frame.data[1] = v->frame + (size_t)v->width * v->height;
		frame.linesize[0] = v->width;
		frame.linesize[1] = v->width;
		frame.width = v->width;
		frame.height = v->height;
		frame.timestamp = base;
		frame.format = VIDEO_FORMAT_NV12;
		frame.range = VIDEO_RANGE_PARTIAL;
		video_format_get_parameters(VIDEO_CS_709, VIDEO_RANGE_PARTIAL,
					    frame.color_matrix,
					    frame.color_range_min,
					    frame.color_range_max);

		obs_source_output_video2(v->source, &frame);
		v->frames_out++;

		v->next_due_ns = base + interval_ns;
		/* Long stall (tick starved by the canvas): snap the
		 * schedule to now instead of bursting stale frames
		 * forever catching up. */
		if (v->next_due_ns < now - interval_ns)
			v->next_due_ns = now;
		if (v->finished)
			break;
	}

done:
	pthread_mutex_unlock(&v->lock);
}

static obs_properties_t *android_video_properties(void *data)
{
	obs_properties_t *props = obs_properties_create();

	(void)data;
	obs_properties_add_path(props, "path", "Video file", OBS_PATH_FILE,
				"*.mp4;*.mov;*.mkv;*.webm;*.m4v", NULL);
	obs_properties_add_bool(props, "loop", "Loop");
	obs_properties_add_int(props, "fps", "Frames per second (0 = file rate)",
			       0, AV_MAX_FPS, 1);
	return props;
}

struct obs_source_info android_video_info = {
	.id = "android_video",
	.type = OBS_SOURCE_TYPE_INPUT,
	.output_flags = OBS_SOURCE_VIDEO | OBS_SOURCE_ASYNC_VIDEO |
			OBS_SOURCE_DO_NOT_SELF_MONITOR,
	.get_name = android_video_name,
	.create = android_video_create,
	.destroy = android_video_destroy,
	.get_width = android_video_width,
	.get_height = android_video_height,
	.get_defaults = android_video_defaults,
	.get_properties = android_video_properties,
	.update = android_video_update,
	.video_tick = android_video_tick,
};

/* Frames handed to libobs by the most recently created live instance
 * (the accessor mirrors the camera/image singleton pattern for the
 * core first-frame gate). 0 when nothing is live or playing. */
uint64_t mobile_android_video_frames(void)
{
	uint64_t frames = 0;

	pthread_mutex_lock(&g_video_lock);
	if (g_video) {
		pthread_mutex_lock(&g_video->lock);
		frames = g_video->frames_out;
		pthread_mutex_unlock(&g_video->lock);
	}
	pthread_mutex_unlock(&g_video_lock);
	return frames;
}
