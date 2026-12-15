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

#include "yuv.h"

/*
 * android_video — MediaCodec-decoded video-file source.
 *
 * Wired by the Coordinator: platform/android/CMakeLists.txt obsphone
 * target_sources, core/module-registry.c registration, and the
 * mobile-context.c first-frame gate via mobile_android_video_frames().
 * Still no picker/UI here: Kotlin hands us a real filesystem path via
 * the "path" setting (copy a content:// pick into app storage first).
 *
 * Settings:
 *   "path"  string, mp4/other extractor-readable video file (required).
 *   "loop"  bool-int: truthy (bool true or int != 0) loops on EOF.
 *   "fps"   int, 0 = file frame rate (track "frame-rate", clamped, else
 *           30); >0 paces output at that rate instead.
 *
 * Decode runs on the video_tick thread with zero-timeout dequeues only
 * (bounded pump tries), so the tick can never block on the codec. Each
 * decoded frame is CPU-copied to tight NV12 honouring the output
 * format's stride/slice-height/color-format/crop-rect (same layout
 * discipline as encoder-mediacodec.c), optionally baked through
 * mobile_nv12_rotate() for track rotation metadata, then handed to
 * libobs via obs_source_output_video2.
 *
 * Pacing (Scout Round-10 precedents: HaishinKit first-PTS anchoring,
 * Media3 -firstPts offset): the first decoded frame's PTS anchors a
 * wall clock; later frames are held (one decoded frame lookahead)
 * until their PTS delta comes due, so playback never bursts the
 * whole file. A >250 ms lag re-anchors instead of bursting stale
 * frames. The "fps" setting overrides this with equal-interval
 * pacing. At most a few frames are output per tick.
 *
 * On EOF with loop: codec EOS is drained, then flush() (stop/start
 * only if flush is rejected), seekTo(0, PREVIOUS_SYNC), PTS anchor
 * reset, feeding resumes on the same codec (never recreated);
 * without loop the source simply stops outputting. Encrypted
 * samples are skipped and PARTIAL_FRAME outputs dropped (each
 * logged once per open); HDR (color-transfer 6/7 or "hdr"=1) and
 * unknown color-formats are rejected with one error log, no output.
 *
 * A bad path, non-video file, unsupported codec or decode format logs
 * once per settings change and outputs nothing; it never crashes the
 * tick. create/update open the file eagerly (the probe is fast) so
 * get_width/get_height are correct immediately; the per-instance mutex
 * (held across obs_source_output_video2, which copies synchronously)
 * guards the codec/extractor/frame against update/destroy, mirroring
 * capture-image.c.
 *
 * Limits: first video track only, no audio, no SAR handling;
 * semi-planar output assumed NV12-ordered (the NDK exposes no
 * NV12-vs-NV21 discriminator for byte-buffer output, so the swap
 * plumbing in copy_output_locked stays off); CPU copy per frame
 * (no Surface path); partial-frame outputs are dropped, not
 * accumulated.
 */

#define COLOR_FORMAT_YUV420_PLANAR 19
#define COLOR_FORMAT_YUV420_SEMIPLANAR 21
#define COLOR_FORMAT_VENDOR_SEMIPLANAR 0x7f000001
#define COLOR_FORMAT_VENDOR_PLANAR 0x7f000002
/* COLOR_FormatYUV420Flexible: byte-buffer layout is still reported
 * via stride/slice-height; treated as semi-planar here. */
#define COLOR_FORMAT_YUV420_FLEXIBLE 2130708361
/* MediaFormat color-transfer: 6 = ST2084 (PQ/HDR10), 7 = HLG. */
#define COLOR_TRANSFER_ST2084 6
#define COLOR_TRANSFER_HLG 7
/* Lag beyond which PTS pacing re-anchors instead of bursting. */
#define AV_PTS_RESYNC_NS 250000000LL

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
	/* Coded dimensions from the format WIDTH/HEIGHT keys. */
	uint32_t width;
	uint32_t height;
	/* Display rect inside the coded frame (crop-rect; right/bottom
	 * exclusive), defaulting to the full coded frame. */
	uint32_t crop_left;
	uint32_t crop_top;
	uint32_t crop_width;
	uint32_t crop_height;
	/* Clockwise rotation-degrees from the track, baked via
	 * mobile_nv12_rotate when non-zero; out_* are post-rotation. */
	uint32_t rotation;
	uint32_t out_width;
	uint32_t out_height;
	uint32_t file_fps;
	/* Decoder output layout (never assume tight NV12). */
	uint32_t stride;
	uint32_t slice_height;
	int32_t color_format;
	/* NV21 chroma swap plumbing (no NDK discriminator: stays off). */
	bool swap_uv;

	/* Tight NV12 at crop size; rot_frame at out_* size when
	 * rotation != 0, else NULL and frame is output directly. */
	uint8_t *frame;
	uint8_t *rot_frame;

	bool opened;
	bool failed; /* logged + stopped until settings change */
	bool error_logged;
	bool finished; /* EOF reached with loop off */
	bool eof_logged;
	bool input_eos; /* codec EOS queued */
	bool restart_on_eos; /* loop decision captured at EOS queue */

	int64_t next_due_ns; /* fps-setting pacing; 0 = next frame ASAP */
	/* First-PTS anchoring: one decoded frame may be held pending
	 * its PTS due time (see android_video_tick). */
	bool have_pending;
	int64_t pending_pts_us;
	bool have_first_pts;
	int64_t first_pts_us;
	int64_t anchor_ns;
	int64_t last_ts_ns;
	/* Once-per-open warnings (reset in close_locked). */
	bool warned_partial;
	bool warned_encrypted;
	bool warned_crop;
	/* Loud-diagnostics latches (round 7): a source that opens but
	 * never produces a frame must say so, not fail silently. */
	int64_t opened_at_ns;
	bool stall_logged;
	bool first_frame_logged;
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
	bfree(v->rot_frame);
	v->rot_frame = NULL;
	v->opened = false;
	v->input_eos = false;
	v->restart_on_eos = false;
	v->finished = false;
	v->have_pending = false;
	v->have_first_pts = false;
	v->anchor_ns = 0;
	v->last_ts_ns = 0;
	v->next_due_ns = 0;
	v->warned_partial = false;
	v->warned_encrypted = false;
	v->warned_crop = false;
	v->opened_at_ns = 0;
	v->stall_logged = false;
	v->first_frame_logged = false;
}

/* HDR transfer (PQ/HLG) or an explicit "hdr"=1: we output plain
 * SDR NV12, so these are rejected rather than silently mis-decoded
 * (HaishinKit AssetVideoSource precedent). */
static bool format_is_hdr(AMediaFormat *fmt)
{
	int32_t value;

	if (AMediaFormat_getInt32(fmt, AMEDIAFORMAT_KEY_COLOR_TRANSFER,
				  &value) &&
	    (value == COLOR_TRANSFER_ST2084 || value == COLOR_TRANSFER_HLG))
		return true;
	if (AMediaFormat_getInt32(fmt, "hdr", &value) && value == 1)
		return true;
	return false;
}

static uint32_t normalize_rotation_degrees(int32_t degrees)
{
	int32_t angle = degrees % 360;

	if (angle < 0)
		angle += 360;
	angle -= angle % 90;
	return (uint32_t)angle;
}

/* Caller holds v->lock. Pull stride/slice-height/color-format/crop
 * (and, when the format reports them, coded width/height) off an
 * output format, clamping exactly like encoder-mediacodec.c's
 * input-format read. HDR and unknown color-formats are rejected
 * (fail_locked, logged once); an invalid crop rect is logged once
 * and ignored. Reallocates tight/rotated frames on size change. */
static void apply_output_format_locked(struct android_video *v,
				       AMediaFormat *fmt)
{
	int32_t value;
	uint32_t width = v->width, height = v->height;
	uint32_t cl = 0, ct = 0, cw, ch;
	int32_t left = 0, top = 0, right = 0, bottom = 0;
	bool have_crop = false;
	bool swapped;

	if (!fmt)
		return;
	if (format_is_hdr(fmt)) {
		fail_locked(v,
			    "HDR video rejected (PQ/HLG transfer) — use an SDR video");
		return;
	}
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

	/* Whitelist the layouts copy_output_locked can convert;
	 * anything else (10-bit, RGB, exotic vendor) is rejected
	 * loudly instead of being silently treated as NV12. */
	if (v->color_format != COLOR_FORMAT_YUV420_PLANAR &&
	    v->color_format != COLOR_FORMAT_YUV420_SEMIPLANAR &&
	    v->color_format != COLOR_FORMAT_VENDOR_PLANAR &&
	    v->color_format != COLOR_FORMAT_VENDOR_SEMIPLANAR &&
	    v->color_format != COLOR_FORMAT_YUV420_FLEXIBLE) {
		fail_locked(v,
			    "unsupported decoder color-format %d rejected (stride=%u slice_height=%u)",
			    v->color_format, v->stride,
			    v->slice_height);
		return;
	}

	/* Crop rect (right/bottom exclusive, as MediaFormat reports
	 * it): individual crop-* ints first, then the display-crop
	 * rect key. An invalid/odd/out-of-range rect is ignored
	 * (full coded frame) with one warning, never a crash. */
	if (AMediaFormat_getInt32(fmt, "crop-left", &left) &&
	    AMediaFormat_getInt32(fmt, "crop-top", &top) &&
	    AMediaFormat_getInt32(fmt, "crop-right", &right) &&
	    AMediaFormat_getInt32(fmt, "crop-bottom", &bottom))
		have_crop = true;
	else if (AMediaFormat_getRect(fmt, AMEDIAFORMAT_KEY_DISPLAY_CROP,
				      &left, &top, &right, &bottom))
		have_crop = true;

	cw = width;
	ch = height;
	if (have_crop) {
		if (left >= 0 && top >= 0 && right > left && bottom > top &&
		    (uint32_t)right <= width && (uint32_t)bottom <= height &&
		    (left & 1) == 0 && (top & 1) == 0 &&
		    ((right - left) & 1) == 0 &&
		    ((bottom - top) & 1) == 0 &&
		    (right - left) >= 16 && (bottom - top) >= 16) {
			cl = (uint32_t)left;
			ct = (uint32_t)top;
			cw = (uint32_t)(right - left);
			ch = (uint32_t)(bottom - top);
		} else if (!v->warned_crop) {
			v->warned_crop = true;
			blog(LOG_WARNING,
			     "android_video: ignoring invalid crop rect (%d,%d,%d,%d) for %ux%u — showing full frame",
			     left, top, right, bottom, width, height);
		}
	}

	swapped = v->rotation == 90 || v->rotation == 270;
	v->width = width;
	v->height = height;
	v->crop_left = cl;
	v->crop_top = ct;
	v->crop_width = cw;
	v->crop_height = ch;
	v->out_width = swapped ? ch : cw;
	v->out_height = swapped ? cw : ch;

	/* Format changes are rare (open + FORMAT_CHANGED): reallocating
	 * the tight buffers here keeps crop/rotation resizes simple. */
	bfree(v->frame);
	v->frame = bzalloc((size_t)cw * ch * 3 / 2);
	if (!v->frame) {
		fail_locked(v, "out of memory for %ux%u frame", cw, ch);
		return;
	}
	if (v->rotation) {
		bfree(v->rot_frame);
		v->rot_frame =
			bzalloc((size_t)v->out_width * v->out_height * 3 / 2);
		if (!v->rot_frame) {
			fail_locked(v, "out of memory for rotated %ux%u frame",
				    v->out_width, v->out_height);
			return;
		}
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

	/* Track rotation metadata (HaishinKit precedent): applied to
	 * decoded frames at output time, never baked into configure. */
	v->rotation = 0;
	if (AMediaFormat_getInt32(fmt, AMEDIAFORMAT_KEY_ROTATION, &value))
		v->rotation = normalize_rotation_degrees(value);

	if (format_is_hdr(fmt)) {
		fail_locked(v,
			    "HDR video rejected (PQ/HLG transfer) — use an SDR video");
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
	v->swap_uv = false;
	/* No crop known yet: output format may refine this in
	 * apply_output_format_locked right after start. */
	v->crop_left = 0;
	v->crop_top = 0;
	v->crop_width = v->width;
	v->crop_height = v->height;
	v->out_width = (v->rotation == 90 || v->rotation == 270)
			       ? v->height
			       : v->width;
	v->out_height = (v->rotation == 90 || v->rotation == 270)
				? v->width
				: v->height;
	v->frame = bzalloc((size_t)v->width * v->height * 3 / 2);
	if (!v->frame) {
		fail_locked(v, "out of memory for %ux%u frame", v->width,
			    v->height);
		goto fail;
	}
	if (v->rotation) {
		v->rot_frame = bzalloc((size_t)v->out_width * v->out_height *
				       3 / 2);
		if (!v->rot_frame) {
			fail_locked(v, "out of memory for rotated %ux%u frame",
				    v->out_width, v->out_height);
			goto fail;
		}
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
	v->opened_at_ns = os_gettime_ns();
	v->stall_logged = false;
	v->first_frame_logged = false;
	blog(LOG_INFO,
	     "android_video: opened '%s' %ux%u (crop %ux%u+%u,%u out %ux%u rot=%u) %s file_fps=%u fps_setting=%u loop=%d",
	     v->path, v->width, v->height, v->crop_width, v->crop_height,
	     v->crop_left, v->crop_top, v->out_width, v->out_height,
	     v->rotation, v->mime, v->file_fps, v->fps_setting,
	     v->loop ? 1 : 0);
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
	v->crop_left = 0;
	v->crop_top = 0;
	v->crop_width = 0;
	v->crop_height = 0;
	v->rotation = 0;
	v->out_width = 0;
	v->out_height = 0;
	v->file_fps = 0;
	v->failed = false;
	v->error_logged = false;
	v->eof_logged = false;
	v->next_due_ns = 0;
	/* Nothing from the new file has been output yet. */
	v->frames_out = 0;

	open_locked(v);
}

/* Caller holds v->lock. Looping restart after the codec reported EOS
 * (HaishinKit precedent): flush the same codec (stop/start only if
 * flush is rejected after EOS on this device — never recreate, which
 * would lose the negotiated output format), seek to the previous
 * sync frame at 0, and reset the PTS anchor for the new pass. */
static bool restart_after_eos_locked(struct android_video *v)
{
	media_status_t status;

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
	status = AMediaExtractor_seekTo(v->extractor, 0,
					AMEDIAEXTRACTOR_SEEK_PREVIOUS_SYNC);
	if (status != AMEDIA_OK) {
		fail_locked(v, "loop seek failed: %d", (int)status);
		return false;
	}
	v->input_eos = false;
	v->restart_on_eos = false;
	v->have_pending = false;
	v->have_first_pts = false;
	v->anchor_ns = 0;
	v->next_due_ns = 0;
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
	uint32_t cw = v->crop_width ? v->crop_width : v->width;
	uint32_t ch = v->crop_height ? v->crop_height : v->height;

	if (!v->frame)
		return false;

	if (v->color_format == COLOR_FORMAT_YUV420_PLANAR ||
	    v->color_format == COLOR_FORMAT_VENDOR_PLANAR) {
		size_t plane = (size_t)(v->stride / 2) * (v->slice_height / 2);
		const uint8_t *u_src = src + need_y +
				       (size_t)(v->crop_top / 2) *
					       (v->stride / 2) +
				       v->crop_left / 2;
		const uint8_t *v_src = src + need_y + plane +
				       (size_t)(v->crop_top / 2) *
					       (v->stride / 2) +
				       v->crop_left / 2;

		if (src_size < need_y + 2 * plane)
			return false;
		for (row = 0; row < ch; row++)
			memcpy(v->frame + (size_t)row * cw,
			       src + (size_t)(v->crop_top + row) * v->stride +
				       v->crop_left,
			       cw);
		for (row = 0; row < ch / 2; row++) {
			const uint8_t *u_row =
				u_src + (size_t)row * (v->stride / 2);
			const uint8_t *v_row =
				v_src + (size_t)row * (v->stride / 2);
			uint8_t *uv = v->frame + (size_t)cw * ch +
				      (size_t)row * cw;
			uint32_t x;

			for (x = 0; x < cw / 2; x++) {
				uv[x * 2] = u_row[x];
				uv[x * 2 + 1] = v_row[x];
			}
		}
		return true;
	}

	/* Semi-planar NV12: Y plane followed by interleaved UV. */
	if (src_size < need_y + need_y / 2)
		return false;
	for (row = 0; row < ch; row++)
		memcpy(v->frame + (size_t)row * cw,
		       src + (size_t)(v->crop_top + row) * v->stride +
			       v->crop_left,
		       cw);
	for (row = 0; row < ch / 2; row++) {
		const uint8_t *uv_src = src + need_y +
					(size_t)(v->crop_top / 2) *
						v->stride +
					v->crop_left +
					(size_t)row * v->stride;
		uint8_t *uv = v->frame + (size_t)cw * ch + (size_t)row * cw;

		if (v->swap_uv) {
			uint32_t x;

			for (x = 0; x < cw / 2; x++) {
				uv[x * 2] = uv_src[x * 2 + 1];
				uv[x * 2 + 1] = uv_src[x * 2];
			}
		} else {
			memcpy(uv, uv_src, cw);
		}
	}
	return true;
}

static uint32_t effective_fps_locked(struct android_video *v);

/* Caller holds v->lock. Pumps extractor->codec until one frame lands
 * in v->frame (true; its PTS is stashed in pending_pts_us for the
 * tick's pacing) or no frame is available this tick (false: still
 * decoding, EOS reached, or failure logged). Never blocks. */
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
					ssize_t got;
					int64_t pts = AMediaExtractor_getSampleTime(v->extractor);
					uint32_t flags = AMediaExtractor_getSampleFlags(v->extractor);

					if (flags & AMEDIAEXTRACTOR_SAMPLE_FLAG_ENCRYPTED) {
						/* Never feed ciphertext to
						 * the decoder (HaishinKit
						 * precedent): release the
						 * input slot empty, skip. */
						if (!v->warned_encrypted) {
							v->warned_encrypted = true;
							blog(LOG_WARNING,
							     "android_video: skipping encrypted sample(s) in '%s'",
							     v->path);
						}
						AMediaCodec_queueInputBuffer(
							v->codec, index, 0, 0,
							pts, 0);
						AMediaExtractor_advance(
							v->extractor);
						continue;
					}
					got = AMediaExtractor_readSampleData(
						v->extractor, inbuf, cap);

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
			bool partial = (info.flags &
					AMEDIACODEC_BUFFER_FLAG_PARTIAL_FRAME) != 0;

			if (!eos && !partial && info.size > 0 && outbuf &&
			    info.offset >= 0 &&
			    (size_t)info.offset + (size_t)info.size <= cap &&
			    copy_output_locked(v, outbuf + info.offset,
					       (size_t)info.size)) {
				AMediaCodec_releaseOutputBuffer(v->codec,
								index, false);
				v->pending_pts_us =
					info.presentationTimeUs >= 0
						? info.presentationTimeUs
						: (int64_t)v->frames_out *
							  (1000000LL /
							   effective_fps_locked(v));
				v->have_pending = true;
				return true;
			}
			AMediaCodec_releaseOutputBuffer(v->codec, index,
							false);

			if (partial && !eos) {
				/* Incomplete access unit: dropped,
				 * not accumulated (byte-buffer spike)
				 * and never shown as a torn frame. */
				if (!v->warned_partial) {
					v->warned_partial = true;
					blog(LOG_WARNING,
					     "android_video: dropping partial-frame output(s) from '%s'",
					     v->path);
				}
				continue;
			}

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
	if (v->failed) {
		/* create() still returns the instance (libobs pattern
		 * in this codebase), so say loudly that it will NOT
		 * play — otherwise callers report success/"Playing"
		 * for a source that can never output a frame. */
		blog(LOG_ERROR,
		     "android_video: create failed for '%s' — source will not play (reason above)",
		     v->path ? v->path : "?");
	}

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
	if (v->failed) {
		blog(LOG_ERROR,
		     "android_video: update failed for '%s' — video will not play (reason above)",
		     v->path ? v->path : "?");
	}
	pthread_mutex_unlock(&v->lock);
}

static uint32_t android_video_width(void *data)
{
	struct android_video *v = data;
	uint32_t width;

	pthread_mutex_lock(&v->lock);
	width = v->out_width ? v->out_width : v->crop_width;
	pthread_mutex_unlock(&v->lock);
	return width;
}

static uint32_t android_video_height(void *data)
{
	struct android_video *v = data;
	uint32_t height;

	pthread_mutex_lock(&v->lock);
	height = v->out_height ? v->out_height : v->crop_height;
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

	/* Loud stall report: opened fine but no frame after 5 s in
	 * ticks (decoder starved — e.g. source not scene-active so
	 * this tick barely runs, or codec wedged). Without this the
	 * failure is invisible everywhere except a frozen preview. */
	if (!v->frames_out && !v->stall_logged && v->opened_at_ns &&
	    os_gettime_ns() - v->opened_at_ns > 5000000000LL) {
		v->stall_logged = true;
		blog(LOG_ERROR,
		     "android_video: no decoded frame 5s after open '%s' (color=%d stride=%u slice_height=%u codec=%p) — see earlier android_video lines",
		     v->path ? v->path : "?", v->color_format, v->stride,
		     v->slice_height, (void *)v->codec);
	}

	for (outputs = 0; outputs < AV_MAX_OUTPUTS_PER_TICK; outputs++) {
		int64_t now = os_gettime_ns();
		struct obs_source_frame2 frame;
		uint8_t *out_data = v->frame;
		uint32_t ow = v->crop_width ? v->crop_width : v->width;
		uint32_t oh = v->crop_height ? v->crop_height : v->height;
		int64_t due, ts;

		/* "fps" setting: equal-interval pacing (decode only
		 * once due, as before). Default: first-PTS anchoring
		 * below — decode one frame ahead, hold it pending
		 * until its PTS delta is due, never burst the file. */
		if (v->fps_setting && v->next_due_ns && now < v->next_due_ns)
			break;
		if (!v->have_pending && !decode_one_locked(v))
			break;
		if (!v->have_pending || !out_data)
			break;

		if (v->fps_setting) {
			due = v->next_due_ns ? v->next_due_ns : now;
			ts = due;
		} else {
			if (!v->have_first_pts) {
				v->have_first_pts = true;
				v->first_pts_us = v->pending_pts_us;
				v->anchor_ns = now;
			}
			due = v->anchor_ns +
			      (v->pending_pts_us - v->first_pts_us) * 1000LL;
			if (due < now - AV_PTS_RESYNC_NS) {
				/* Fell >250 ms behind (canvas stall):
				 * re-anchor so we resume at now
				 * instead of bursting stale frames. */
				v->anchor_ns += now - due;
				due = now;
			}
			if (now < due)
				break; /* hold pending frame */
			ts = due > v->last_ts_ns ? due
						 : v->last_ts_ns + 1000;
		}

		if (v->rotation && v->rot_frame) {
			mobile_nv12_rotate(v->rot_frame, v->out_width,
					   v->frame, ow, ow, oh, v->rotation);
			out_data = v->rot_frame;
			ow = v->out_width;
			oh = v->out_height;
		}

		memset(&frame, 0, sizeof(frame));
		frame.data[0] = out_data;
		frame.data[1] = out_data + (size_t)ow * oh;
		frame.linesize[0] = ow;
		frame.linesize[1] = ow;
		frame.width = ow;
		frame.height = oh;
		frame.timestamp = ts;
		frame.format = VIDEO_FORMAT_NV12;
		frame.range = VIDEO_RANGE_PARTIAL;
		video_format_get_parameters(VIDEO_CS_709, VIDEO_RANGE_PARTIAL,
					    frame.color_matrix,
					    frame.color_range_min,
					    frame.color_range_max);

		obs_source_output_video2(v->source, &frame);
		v->frames_out++;
		if (!v->first_frame_logged) {
			v->first_frame_logged = true;
			blog(LOG_INFO,
			     "android_video: first frame %ux%u rot=%u from '%s'",
			     ow, oh, v->rotation, v->path ? v->path : "?");
		}
		v->last_ts_ns = ts;
		v->have_pending = false;

		if (v->fps_setting) {
			v->next_due_ns = due + interval_ns;
			/* Long stall: snap to now instead of
			 * bursting stale frames forever. */
			if (v->next_due_ns < now - interval_ns)
				v->next_due_ns = now;
		}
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
