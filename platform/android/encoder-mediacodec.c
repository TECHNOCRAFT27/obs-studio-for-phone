#include <media/NdkMediaCodec.h>
#include <media/NdkMediaFormat.h>

#include <string.h>

#include <obs-module.h>
#include <util/bmem.h>
#include <util/platform.h>

/*
 * MediaCodec encoders — hardware H.264 video and AAC audio.
 *
 * libobs hands the encoder NV12 frames (video) and interleaved 16-bit PCM
 * (audio) on the encoder thread. We copy them into AMediaCodec input buffers
 * and turn output buffers into encoder_packets with microsecond timestamps
 * (timebase 1/1000000), which is what the obs-outputs muxers consume.
 *
 * The video encoder's codec-config output (SPS/PPS, Annex-B) is kept as the
 * encoder's extra data — the same shape x264 returns — and never emitted as
 * a media packet. AAC output may carry ADTS headers; those are stripped
 * because the MP4/FLV muxers expect raw AAC access units.
 *
 * CPU copies are the Phase 2 path. Zero-copy Surface input (feeding the
 * canvas render target straight into the codec) needs the display's canvas
 * texture wired to a SurfaceTexture, which is a later optimization.
 */

#define COLOR_FORMAT_YUV420_PLANAR 19
#define COLOR_FORMAT_YUV420_SEMIPLANAR 21

#define MC_DEFAULT_BITRATE 2500000
#define MC_DEFAULT_AUDIO_BITRATE 128000
#define MC_AUDIO_FRAME_SAMPLES 1024
#define MC_PACKET_CAPACITY (8 * 1024 * 1024)

/* ------------------------------------------------------------------ video */

struct mediacodec_video {
	obs_encoder_t *encoder;
	AMediaCodec *codec;
	char *mime;
	uint32_t width;
	uint32_t height;
	uint32_t fps_num;
	uint32_t fps_den;
	int32_t bitrate;
	int32_t color_format;
	int32_t stride;
	int32_t slice_height;
	uint8_t *extra_data;
	size_t extra_size;
	uint8_t *packet_data;
	size_t packet_capacity;
	bool eos_queued;
	bool warned_small_buffer;
};

static const char *mc_video_name(void *type_data)
{
	return type_data ? (const char *)type_data : "MediaCodec H.264";
}

static void mc_video_defaults(obs_data_t *settings)
{
	obs_data_set_default_int(settings, "bitrate", MC_DEFAULT_BITRATE);
	obs_data_set_default_int(settings, "keyint_sec", 2);
}

static bool mc_video_update(void *data, obs_data_t *settings);

static void *mc_video_create(obs_data_t *settings, obs_encoder_t *encoder)
{
	struct mediacodec_video *mc = bzalloc(sizeof(*mc));
	struct obs_video_info ovi;
	AMediaFormat *format;
	media_status_t status;

	if (!mc)
		return NULL;

	mc->encoder = encoder;
	/* Codec comes from core settings ("h264" default, or "hevc"). */
	mc->mime = strcmp(obs_data_get_string(settings, "codec"), "hevc") == 0
			   ? "video/hevc"
			   : "video/avc";
	mc->width = (uint32_t)obs_encoder_get_width(encoder);
	mc->height = (uint32_t)obs_encoder_get_height(encoder);
	if (mc->width < 16)
		mc->width = (uint32_t)obs_data_get_int(settings, "width");
	if (mc->height < 16)
		mc->height = (uint32_t)obs_data_get_int(settings, "height");
	if (mc->width < 16 || mc->height < 16) {
		blog(LOG_ERROR, "mediacodec_h264: no usable frame size");
		goto fail;
	}
	mc->width &= ~1u;
	mc->height &= ~1u;

	if (obs_get_video_info(&ovi) && ovi.fps_num && ovi.fps_den) {
		mc->fps_num = ovi.fps_num;
		mc->fps_den = ovi.fps_den;
	} else {
		mc->fps_num = 30;
		mc->fps_den = 1;
	}

	mc->bitrate = (int32_t)obs_data_get_int(settings, "bitrate");
	if (mc->bitrate <= 0)
		mc->bitrate = MC_DEFAULT_BITRATE;

	mc->codec = AMediaCodec_createEncoderByType(mc->mime);
	if (!mc->codec) {
		blog(LOG_ERROR, "mediacodec_h264: no encoder for %s", mc->mime);
		goto fail;
	}

	format = AMediaFormat_new();
	AMediaFormat_setString(format, AMEDIAFORMAT_KEY_MIME, mc->mime);
	AMediaFormat_setInt32(format, AMEDIAFORMAT_KEY_WIDTH,
			      (int32_t)mc->width);
	AMediaFormat_setInt32(format, AMEDIAFORMAT_KEY_HEIGHT,
			      (int32_t)mc->height);
	AMediaFormat_setInt32(format, AMEDIAFORMAT_KEY_BIT_RATE, mc->bitrate);
	AMediaFormat_setInt32(format, AMEDIAFORMAT_KEY_FRAME_RATE,
			      (int32_t)(mc->fps_num / mc->fps_den));
	AMediaFormat_setInt32(format, "bitrate-mode", 2 /* CBR */);
	AMediaFormat_setInt32(format, AMEDIAFORMAT_KEY_COLOR_FORMAT,
			      COLOR_FORMAT_YUV420_SEMIPLANAR);
	AMediaFormat_setInt32(
		format, AMEDIAFORMAT_KEY_I_FRAME_INTERVAL,
		(int32_t)obs_data_get_int(settings, "keyint_sec") > 0
			? (int32_t)obs_data_get_int(settings, "keyint_sec")
			: 2);

	status = AMediaCodec_configure(mc->codec, format, NULL, NULL,
				       AMEDIACODEC_CONFIGURE_FLAG_ENCODE);
	AMediaFormat_delete(format);
	if (status != AMEDIA_OK) {
		blog(LOG_ERROR, "mediacodec_h264: configure failed: %d",
		     (int)status);
		goto fail;
	}

	/* The input layout the codec actually accepted (stride/slice-height
	 * padding is device-specific, so never assume tight NV12). */
	{
		AMediaFormat *in = AMediaCodec_getInputFormat(mc->codec);

		mc->stride = (int32_t)mc->width;
		mc->slice_height = (int32_t)mc->height;
		mc->color_format = COLOR_FORMAT_YUV420_SEMIPLANAR;
		if (in) {
			int32_t value;

			if (AMediaFormat_getInt32(in, AMEDIAFORMAT_KEY_STRIDE,
						  &value))
				mc->stride = value;
			if (AMediaFormat_getInt32(in, "slice-height", &value))
				mc->slice_height = value;
			if (AMediaFormat_getInt32(
				    in, AMEDIAFORMAT_KEY_COLOR_FORMAT, &value))
				mc->color_format = value;
			AMediaFormat_delete(in);
		}
		if (mc->stride < (int32_t)mc->width)
			mc->stride = (int32_t)mc->width;
		if (mc->slice_height < (int32_t)mc->height)
			mc->slice_height = (int32_t)mc->height;
	}

	status = AMediaCodec_start(mc->codec);
	if (status != AMEDIA_OK) {
		blog(LOG_ERROR, "mediacodec_h264: start failed: %d", (int)status);
		goto fail;
	}

	mc->packet_data = bmalloc(MC_PACKET_CAPACITY);
	if (!mc->packet_data)
		goto fail;
	mc->packet_capacity = MC_PACKET_CAPACITY;
	return mc;

fail:
	if (mc->codec)
		AMediaCodec_delete(mc->codec);
	bfree(mc);
	return NULL;
}

static void mc_video_destroy(void *data)
{
	struct mediacodec_video *mc = data;

	if (!mc)
		return;
	if (mc->codec) {
		AMediaCodec_stop(mc->codec);
		AMediaCodec_delete(mc->codec);
	}
	bfree(mc->extra_data);
	bfree(mc->packet_data);
	bfree(mc);
}

static bool mc_copy_frame(struct mediacodec_video *mc,
			  struct encoder_frame *frame, uint8_t *dst,
			  size_t dst_size)
{
	size_t need_y = (size_t)mc->stride * mc->slice_height;
	uint32_t row;

	if (mc->color_format == COLOR_FORMAT_YUV420_PLANAR) {
		size_t need = need_y +
			      2 * (size_t)(mc->stride / 2) *
				      (mc->slice_height / 2);
		uint8_t *u_dst = dst + need_y;
		uint8_t *v_dst = u_dst + (size_t)(mc->stride / 2) *
						 (mc->slice_height / 2);

		if (dst_size < need)
			return false;
		for (row = 0; row < mc->height; row++)
			memcpy(dst + (size_t)row * mc->stride,
			       frame->data[0] + (size_t)row * frame->linesize[0],
			       mc->width);
		for (row = 0; row < mc->height / 2; row++) {
			const uint8_t *uv =
				frame->data[1] + (size_t)row * frame->linesize[1];
			uint8_t *u_row = u_dst + (size_t)row * (mc->stride / 2);
			uint8_t *v_row = v_dst + (size_t)row * (mc->stride / 2);
			uint32_t x;

			for (x = 0; x < mc->width / 2; x++) {
				u_row[x] = uv[x * 2];
				v_row[x] = uv[x * 2 + 1];
			}
		}
		return true;
	}

	/* Semi-planar NV12: Y plane followed by interleaved UV. */
	if (dst_size < need_y + need_y / 2)
		return false;
	for (row = 0; row < mc->height; row++)
		memcpy(dst + (size_t)row * mc->stride,
		       frame->data[0] + (size_t)row * frame->linesize[0],
		       mc->width);
	for (row = 0; row < mc->height / 2; row++)
		memcpy(dst + need_y + (size_t)row * mc->stride,
		       frame->data[1] + (size_t)row * frame->linesize[1],
		       mc->width);
	return true;
}

static bool mc_video_encode(void *data, struct encoder_frame *frame,
			    struct encoder_packet *packet,
			    bool *received_packet)
{
	struct mediacodec_video *mc = data;
	AMediaCodecBufferInfo info;
	ssize_t index;
	int tries;

	*received_packet = false;

	if (frame) {
		int64_t pts_us = (int64_t)((double)frame->pts * mc->fps_den *
						   1000000.0 / mc->fps_num);

		index = AMediaCodec_dequeueInputBuffer(mc->codec, 0);
		if (index >= 0) {
			size_t size = 0;
			uint8_t *buffer =
				AMediaCodec_getInputBuffer(mc->codec, index,
							   &size);

			if (buffer && mc_copy_frame(mc, frame, buffer, size)) {
				size_t used =
					(size_t)mc->stride * mc->slice_height * 3 / 2;
				AMediaCodec_queueInputBuffer(
					mc->codec, index, 0, used, pts_us, 0);
			} else {
				if (!mc->warned_small_buffer) {
					mc->warned_small_buffer = true;
					blog(LOG_WARNING,
					     "mediacodec_h264: input buffer too "
					     "small (%zu bytes), dropping frame",
					     size);
				}
				AMediaCodec_queueInputBuffer(mc->codec, index,
							     0, 0, pts_us, 0);
			}
		}
	} else if (!mc->eos_queued) {
		mc->eos_queued = true;
		index = AMediaCodec_dequeueInputBuffer(mc->codec, 0);
		if (index >= 0)
			AMediaCodec_queueInputBuffer(
				mc->codec, index, 0, 0, 0,
				AMEDIACODEC_BUFFER_FLAG_END_OF_STREAM);
	}

	for (tries = 0; tries < 8; tries++) {
		uint8_t *buffer;
		size_t size = 0;

		index = AMediaCodec_dequeueOutputBuffer(mc->codec, &info, 0);
		if (index < 0)
			break;

		buffer = AMediaCodec_getOutputBuffer(mc->codec, index, &size);
		if (!buffer || info.size <= 0 ||
		    (size_t)info.size > mc->packet_capacity) {
			AMediaCodec_releaseOutputBuffer(mc->codec, index, false);
			continue;
		}

		if (info.flags & AMEDIACODEC_BUFFER_FLAG_CODEC_CONFIG) {
			/* SPS/PPS: keep as extra data, never a packet. */
			bfree(mc->extra_data);
			mc->extra_data = bmalloc((size_t)info.size);
			if (mc->extra_data) {
				memcpy(mc->extra_data,
				       buffer + info.offset, (size_t)info.size);
				mc->extra_size = (size_t)info.size;
			}
			AMediaCodec_releaseOutputBuffer(mc->codec, index, false);
			continue;
		}

		memcpy(mc->packet_data, buffer + info.offset, (size_t)info.size);
		AMediaCodec_releaseOutputBuffer(mc->codec, index, false);

		packet->data = mc->packet_data;
		packet->size = (size_t)info.size;
		packet->pts = info.presentationTimeUs;
		packet->dts = info.presentationTimeUs;
		packet->timebase_num = 1;
		packet->timebase_den = 1000000;
		packet->type = OBS_ENCODER_VIDEO;
		packet->keyframe =
			(info.flags & AMEDIACODEC_BUFFER_FLAG_KEY_FRAME) != 0;
		*received_packet = true;
		return true;
	}

	return true;
}

static bool mc_video_get_extra_data(void *data, uint8_t **extra_data,
				    size_t *size)
{
	struct mediacodec_video *mc = data;

	if (!mc->extra_data)
		return false;
	*extra_data = mc->extra_data;
	*size = mc->extra_size;
	return true;
}

static void mc_video_get_info(void *data, struct video_scale_info *info)
{
	(void)data;
	info->format = VIDEO_FORMAT_NV12;
	info->range = VIDEO_RANGE_PARTIAL;
	info->colorspace = VIDEO_CS_709;
}

static bool mc_video_update(void *data, obs_data_t *settings)
{
	struct mediacodec_video *mc = data;
	int32_t bitrate = (int32_t)obs_data_get_int(settings, "bitrate");
	AMediaFormat *params;

	if (bitrate <= 0 || bitrate == mc->bitrate || !mc->codec)
		return true;

	params = AMediaFormat_new();
	AMediaFormat_setInt32(params, AMEDIAFORMAT_KEY_BIT_RATE, bitrate);
	if (AMediaCodec_setParameters(mc->codec, params) == AMEDIA_OK)
		mc->bitrate = bitrate;
	AMediaFormat_delete(params);
	return true;
}

static obs_properties_t *mc_video_properties(void *data)
{
	obs_properties_t *props = obs_properties_create();

	(void)data;
	obs_properties_add_int(props, "bitrate", "Video bitrate (bps)", 100000,
			       50000000, 100000);
	obs_properties_add_int(props, "keyint_sec", "Key frame interval (s)",
			       1, 10, 1);
	return props;
}

struct obs_encoder_info mediacodec_h264_info = {
	.id = "mobile_mediacodec_h264",
	.type = OBS_ENCODER_VIDEO,
	.codec = "h264",
	.get_name = mc_video_name,
	.create = mc_video_create,
	.destroy = mc_video_destroy,
	.encode = mc_video_encode,
	.get_defaults = mc_video_defaults,
	.get_properties = mc_video_properties,
	.update = mc_video_update,
	.get_extra_data = mc_video_get_extra_data,
	.get_video_info = mc_video_get_info,
	.type_data = "MediaCodec H.264",
};

/* Same implementation, HEVC mime via the "codec" setting the core passes. */
struct obs_encoder_info mediacodec_hevc_info = {
	.id = "mobile_mediacodec_hevc",
	.type = OBS_ENCODER_VIDEO,
	.codec = "hevc",
	.get_name = mc_video_name,
	.create = mc_video_create,
	.destroy = mc_video_destroy,
	.encode = mc_video_encode,
	.get_defaults = mc_video_defaults,
	.get_properties = mc_video_properties,
	.update = mc_video_update,
	.get_extra_data = mc_video_get_extra_data,
	.get_video_info = mc_video_get_info,
	.type_data = "MediaCodec HEVC",
};

/* ----------------------------------------------------------------- audio */

struct mediacodec_audio {
	obs_encoder_t *encoder;
	AMediaCodec *codec;
	uint32_t sample_rate;
	uint32_t channels;
	int32_t bitrate;
	uint8_t *packet_data;
	size_t packet_capacity;
	/* AudioSpecificConfig (AAC-LC) handed to the muxers as extra data. */
	uint8_t asc[2];
	bool eos_queued;
};

static const char *mc_audio_name(void *unused)
{
	(void)unused;
	return "MediaCodec AAC";
}

static void mc_audio_defaults(obs_data_t *settings)
{
	obs_data_set_default_int(settings, "sample_rate", 48000);
	obs_data_set_default_int(settings, "channels", 2);
	obs_data_set_default_int(settings, "bitrate", MC_DEFAULT_AUDIO_BITRATE);
}

static void *mc_audio_create(obs_data_t *settings, obs_encoder_t *encoder)
{
	struct mediacodec_audio *mc = bzalloc(sizeof(*mc));
	AMediaFormat *format;
	media_status_t status;

	if (!mc)
		return NULL;

	mc->encoder = encoder;
	mc->sample_rate = (uint32_t)obs_data_get_int(settings, "sample_rate");
	if (mc->sample_rate < 8000)
		mc->sample_rate = 48000;
	mc->channels = (uint32_t)obs_data_get_int(settings, "channels");
	if (mc->channels < 1)
		mc->channels = 1;
	if (mc->channels > 2)
		mc->channels = 2;
	mc->bitrate = (int32_t)obs_data_get_int(settings, "bitrate");
	if (mc->bitrate <= 0)
		mc->bitrate = MC_DEFAULT_AUDIO_BITRATE;

	{
		static const uint32_t rates[] = {96000, 88200, 64000, 48000,
						 44100, 32000, 24000, 22050,
						 16000, 12000, 11025, 8000};
		uint32_t idx = 3; /* 48000 */
		size_t i;

		for (i = 0; i < sizeof(rates) / sizeof(rates[0]); i++) {
			if (rates[i] == mc->sample_rate) {
				idx = (uint32_t)i;
				break;
			}
		}
		/* objectType(5)=2 (AAC LC), freqIndex(4), chanConfig(4) */
		mc->asc[0] = (uint8_t)((2 << 3) | (idx >> 1));
		mc->asc[1] = (uint8_t)(((idx & 1) << 7) | (mc->channels << 3));
	}

	mc->codec = AMediaCodec_createEncoderByType("audio/mp4a-latm");
	if (!mc->codec) {
		blog(LOG_ERROR, "mediacodec_aac: no AAC encoder on this device");
		bfree(mc);
		return NULL;
	}

	format = AMediaFormat_new();
	AMediaFormat_setString(format, AMEDIAFORMAT_KEY_MIME,
			       "audio/mp4a-latm");
	AMediaFormat_setInt32(format, AMEDIAFORMAT_KEY_SAMPLE_RATE,
			      (int32_t)mc->sample_rate);
	AMediaFormat_setInt32(format, AMEDIAFORMAT_KEY_CHANNEL_COUNT,
			      (int32_t)mc->channels);
	AMediaFormat_setInt32(format, AMEDIAFORMAT_KEY_BIT_RATE, mc->bitrate);
	/* AAC-LC audio object type. */
	AMediaFormat_setInt32(format, "aac-profile", 2);

	status = AMediaCodec_configure(mc->codec, format, NULL, NULL,
				       AMEDIACODEC_CONFIGURE_FLAG_ENCODE);
	AMediaFormat_delete(format);
	if (status != AMEDIA_OK) {
		blog(LOG_ERROR, "mediacodec_aac: configure failed: %d",
		     (int)status);
		AMediaCodec_delete(mc->codec);
		bfree(mc);
		return NULL;
	}

	status = AMediaCodec_start(mc->codec);
	if (status != AMEDIA_OK) {
		blog(LOG_ERROR, "mediacodec_aac: start failed: %d", (int)status);
		AMediaCodec_delete(mc->codec);
		bfree(mc);
		return NULL;
	}

	mc->packet_data = bmalloc(MC_PACKET_CAPACITY);
	if (!mc->packet_data) {
		AMediaCodec_stop(mc->codec);
		AMediaCodec_delete(mc->codec);
		bfree(mc);
		return NULL;
	}
	mc->packet_capacity = MC_PACKET_CAPACITY;
	return mc;
}

static void mc_audio_destroy(void *data)
{
	struct mediacodec_audio *mc = data;

	if (!mc)
		return;
	if (mc->codec) {
		AMediaCodec_stop(mc->codec);
		AMediaCodec_delete(mc->codec);
	}
	bfree(mc->packet_data);
	bfree(mc);
}

static size_t mc_audio_frame_size(void *data)
{
	(void)data;
	return MC_AUDIO_FRAME_SAMPLES;
}

/* MediaCodec AAC may prepend an ADTS header (7 bytes, +2 with CRC). The
 * MP4/FLV muxers want raw access units, so strip it when present. */
static size_t strip_adts(const uint8_t *data, size_t size)
{
	size_t header = 7;

	if (size < header || data[0] != 0xFF || (data[1] & 0xF0) != 0xF0)
		return 0;
	if ((data[1] & 0x01) == 0)
		header += 2; /* protection absent bit clear: CRC follows */
	return header < size ? header : 0;
}

static bool mc_audio_encode(void *data, struct encoder_frame *frame,
			    struct encoder_packet *packet,
			    bool *received_packet)
{
	struct mediacodec_audio *mc = data;
	AMediaCodecBufferInfo info;
	ssize_t index;
	int tries;

	*received_packet = false;

	if (frame) {
		int64_t pts_us = (int64_t)((uint64_t)frame->pts * 1000000 /
					    mc->sample_rate);

		index = AMediaCodec_dequeueInputBuffer(mc->codec, 0);
		if (index >= 0) {
			size_t size = 0;
			uint8_t *buffer =
				AMediaCodec_getInputBuffer(mc->codec, index,
							   &size);
			size_t bytes = (size_t)frame->frames * mc->channels * 2;

			if (buffer && bytes <= size) {
				memcpy(buffer, frame->data[0], bytes);
				AMediaCodec_queueInputBuffer(mc->codec, index,
							     0, bytes, pts_us,
							     0);
			} else {
				AMediaCodec_queueInputBuffer(mc->codec, index,
							     0, 0, pts_us, 0);
			}
		}
	} else if (!mc->eos_queued) {
		mc->eos_queued = true;
		index = AMediaCodec_dequeueInputBuffer(mc->codec, 0);
		if (index >= 0)
			AMediaCodec_queueInputBuffer(
				mc->codec, index, 0, 0, 0,
				AMEDIACODEC_BUFFER_FLAG_END_OF_STREAM);
	}

	for (tries = 0; tries < 8; tries++) {
		uint8_t *buffer;
		size_t size = 0;
		size_t skip, payload;

		index = AMediaCodec_dequeueOutputBuffer(mc->codec, &info, 0);
		if (index < 0)
			break;

		buffer = AMediaCodec_getOutputBuffer(mc->codec, index, &size);
		if (!buffer || info.size <= 0) {
			AMediaCodec_releaseOutputBuffer(mc->codec, index, false);
			continue;
		}

		skip = strip_adts(buffer + info.offset, (size_t)info.size);
		payload = (size_t)info.size - skip;
		if (payload > mc->packet_capacity) {
			AMediaCodec_releaseOutputBuffer(mc->codec, index, false);
			continue;
		}

		memcpy(mc->packet_data, buffer + info.offset + skip, payload);
		AMediaCodec_releaseOutputBuffer(mc->codec, index, false);

		packet->data = mc->packet_data;
		packet->size = payload;
		packet->pts = info.presentationTimeUs;
		packet->dts = info.presentationTimeUs;
		packet->timebase_num = 1;
		packet->timebase_den = 1000000;
		packet->type = OBS_ENCODER_AUDIO;
		packet->keyframe = true;
		*received_packet = true;
		return true;
	}

	return true;
}

static bool mc_audio_get_extra_data(void *data, uint8_t **extra_data,
				    size_t *size)
{
	struct mediacodec_audio *mc = data;

	*extra_data = mc->asc;
	*size = sizeof(mc->asc);
	return true;
}

static void mc_audio_get_info(void *data, struct audio_convert_info *info)
{
	struct mediacodec_audio *mc = data;

	info->format = AUDIO_FORMAT_16BIT;
	info->samples_per_sec = mc->sample_rate;
	info->speakers = mc->channels >= 2 ? SPEAKERS_STEREO : SPEAKERS_MONO;
	info->allow_clipping = false;
}

static obs_properties_t *mc_audio_properties(void *data)
{
	struct mediacodec_audio *mc = data;
	obs_properties_t *props = obs_properties_create();

	(void)mc;
	obs_properties_add_int(props, "bitrate", "Audio bitrate (bps)", 32000,
			       320000, 8000);
	obs_properties_add_int(props, "sample_rate", "Sample rate", 8000,
			       48000, 1000);
	obs_properties_add_int(props, "channels", "Channels", 1, 2, 1);
	return props;
}

struct obs_encoder_info mediacodec_aac_info = {
	.id = "mobile_mediacodec_aac",
	.type = OBS_ENCODER_AUDIO,
	.codec = "aac",
	.get_name = mc_audio_name,
	.create = mc_audio_create,
	.destroy = mc_audio_destroy,
	.encode = mc_audio_encode,
	.get_frame_size = mc_audio_frame_size,
	.get_defaults = mc_audio_defaults,
	.get_properties = mc_audio_properties,
	.get_extra_data = mc_audio_get_extra_data,
	.get_audio_info = mc_audio_get_info,
};
