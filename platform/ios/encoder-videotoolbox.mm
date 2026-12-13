// VideoToolbox H.264/HEVC + AudioToolbox AAC encoders (Phase 3).
//
// VTCompressionSession encodes CVPixelBuffers we fill from the encoder's
// NV12 frames. VT emits AVCC-style length-prefixed NAL units; they are
// converted to Annex-B for the OBS muxers (the same shape MediaCodec/x264
// produce). SPS/PPS(/VPS) parameter sets become the encoder extra data.
// AAC uses AudioConverter with a pull callback over the PCM16 frame libobs
// hands us; packets are timestamped in microseconds like the Android pair.
//
// Written against the VideoToolbox/AudioToolbox headers; not run on
// hardware (no macOS toolchain in the development environment). See
// docs/phase-3.md.

#import <CoreFoundation/CoreFoundation.h>
#import <CoreMedia/CoreMedia.h>
#import <CoreVideo/CoreVideo.h>
#import <VideoToolbox/VideoToolbox.h>
#import <AudioToolbox/AudioToolbox.h>

#include <string.h>

#include <obs-module.h>
#include <util/bmem.h>
#include <util/platform.h>

struct vt_video {
	obs_encoder_t *encoder;
	VTCompressionSessionRef session;
	uint32_t width;
	uint32_t height;
	uint32_t fps_num;
	uint32_t fps_den;
	int32_t bitrate;
	bool hevc;
	uint8_t *extra_data;
	size_t extra_size;
	uint8_t *packet_data;
	size_t packet_capacity;
	size_t packet_size;
	int64_t packet_pts_us;
	bool packet_keyframe;
	bool has_packet;
};

struct vt_audio {
	obs_encoder_t *encoder;
	AudioConverterRef converter;
	uint32_t sample_rate;
	uint32_t channels;
	int32_t bitrate;
	// Pull state for the current input frame.
	const uint8_t *input_ptr;
	size_t input_remaining;
	uint64_t samples_encoded;
	uint8_t *asc;
	size_t asc_size;
	uint8_t *packet_data;
	size_t packet_capacity;
	bool eos;
};

#define VT_PACKET_CAPACITY (8 * 1024 * 1024)

/* ------------------------------------------------------------ video utils */

static void vt_stash_parameter_sets(struct vt_video *vt, CMFormatDescriptionRef fmt)
{
	size_t sps_size = 0, pps_size = 0, vps_size = 0;
	const uint8_t *sps = NULL, *pps = NULL, *vps = NULL;
	size_t total = 0;
	uint8_t *out;
	size_t offset = 0;

	if (vt->hevc) {
		if (CMVideoFormatDescriptionGetHEVCParameterSetAtIndex(
			    fmt, 0, &vps, &vps_size) != noErr ||
		    CMVideoFormatDescriptionGetHEVCParameterSetAtIndex(
			    fmt, 1, &sps, &sps_size) != noErr ||
		    CMVideoFormatDescriptionGetHEVCParameterSetAtIndex(
			    fmt, 2, &pps, &pps_size) != noErr)
			return;
	} else {
		if (CMVideoFormatDescriptionGetH264ParameterSetAtIndex(
			    fmt, 0, &sps, &sps_size) != noErr ||
		    CMVideoFormatDescriptionGetH264ParameterSetAtIndex(
			    fmt, 1, &pps, &pps_size) != noErr)
			return;
	}

	total = vps_size + sps_size + pps_size + 12;
	out = bmalloc(total);
	if (!out)
		return;

	const uint8_t *sets[3] = {vps, sps, pps};
	size_t sizes[3] = {vps_size, sps_size, pps_size};
	for (int i = 0; i < 3; i++) {
		if (!sets[i] || sizes[i] == 0)
			continue;
		out[offset++] = 0;
		out[offset++] = 0;
		out[offset++] = 0;
		out[offset++] = 1;
		memcpy(out + offset, sets[i], sizes[i]);
		offset += sizes[i];
	}

	bfree(vt->extra_data);
	vt->extra_data = out;
	vt->extra_size = offset;
}

// AVCC (4-byte length-prefixed NALs) -> Annex-B (start codes).
static bool vt_avcc_to_annexb(struct vt_video *vt, const uint8_t *data,
			      size_t size)
{
	size_t in = 0, out = 0;

	while (in + 4 <= size) {
		uint32_t nal_len = ((uint32_t)data[in] << 24) |
				   ((uint32_t)data[in + 1] << 16) |
				   ((uint32_t)data[in + 2] << 8) | data[in + 3];
		in += 4;
		if (nal_len == 0 || in + nal_len > size ||
		    out + 4 + nal_len > vt->packet_capacity)
			return false;
		vt->packet_data[out++] = 0;
		vt->packet_data[out++] = 0;
		vt->packet_data[out++] = 0;
		vt->packet_data[out++] = 1;
		memcpy(vt->packet_data + out, data + in, nal_len);
		out += nal_len;
		in += nal_len;
	}
	vt->packet_size = out;
	return out > 0;
}

static void vt_output_callback(void *outputCallbackRefCon, void *sourceFrameRefCon,
			       OSStatus status, VTEncodeInfoFlags infoFlags,
			       CMSampleBufferRef sampleBuffer)
{
	struct vt_video *vt = (struct vt_video *)outputCallbackRefCon;

	(void)sourceFrameRefCon;
	(void)infoFlags;
	if (status != noErr || !sampleBuffer || vt->has_packet)
		return;

	CMFormatDescriptionRef fmt = CMSampleBufferGetFormatDescription(sampleBuffer);
	if (fmt && !vt->extra_data)
		vt_stash_parameter_sets(vt, fmt);

	CMBlockBufferRef block = CMSampleBufferGetDataBuffer(sampleBuffer);
	if (!block)
		return;

	size_t length = CMBlockBufferGetDataLength(block);
	const uint8_t *data = NULL;
	if (CMBlockBufferGetDataPointer(block, 0, NULL, &length, (const char **)&data) !=
	    kCMBlockBufferNoErr)
		return;

	if (!vt_avcc_to_annexb(vt, data, length))
		return;

	bool is_key = false;
	CFArrayRef attachments = CMSampleBufferGetSampleAttachmentsArray(sampleBuffer, false);
	if (attachments && CFArrayGetCount(attachments) > 0) {
		CFDictionaryRef att = (CFDictionaryRef)CFArrayGetValueAtIndex(attachments, 0);
		CFBooleanRef not_sync = (CFBooleanRef)CFDictionaryGetValue(
			att, kCMSampleAttachmentKey_NotSync);
		is_key = !not_sync || !CFBooleanGetValue(not_sync);
	}

	CMTime pts = CMSampleBufferGetPresentationTimeStamp(sampleBuffer);
	vt->packet_pts_us = (int64_t)(pts.value * 1000000 / (pts.timescale ? pts.timescale : 1));
	vt->packet_keyframe = is_key;
	vt->has_packet = true;
}

static const char *vt_video_name(void *type_data)
{
	return type_data ? (const char *)type_data : "VideoToolbox H.264";
}

static void vt_video_defaults(obs_data_t *settings)
{
	obs_data_set_default_int(settings, "bitrate", 2500000);
	obs_data_set_default_int(settings, "keyint_sec", 2);
}

static void *vt_video_create(obs_data_t *settings, obs_encoder_t *encoder)
{
	struct vt_video *vt = bzalloc(sizeof(*vt));
	struct obs_video_info ovi;
	CFStringRef profile = NULL;
	OSStatus status;

	if (!vt)
		return NULL;

	vt->encoder = encoder;
	vt->hevc = strcmp(obs_data_get_string(settings, "codec"), "hevc") == 0;
	vt->width = obs_encoder_get_width(encoder);
	vt->height = obs_encoder_get_height(encoder);
	if (vt->width < 16)
		vt->width = (uint32_t)obs_data_get_int(settings, "width");
	if (vt->height < 16)
		vt->height = (uint32_t)obs_data_get_int(settings, "height");
	if (vt->width < 16 || vt->height < 16) {
		blog(LOG_ERROR, "videotoolbox: no usable frame size");
		goto fail;
	}
	vt->width &= ~1u;
	vt->height &= ~1u;

	if (obs_get_video_info(&ovi) && ovi.fps_num && ovi.fps_den) {
		vt->fps_num = ovi.fps_num;
		vt->fps_den = ovi.fps_den;
	} else {
		vt->fps_num = 30;
		vt->fps_den = 1;
	}

	vt->bitrate = (int32_t)obs_data_get_int(settings, "bitrate");
	if (vt->bitrate <= 0)
		vt->bitrate = 2500000;

	vt->packet_data = bmalloc(VT_PACKET_CAPACITY);
	if (!vt->packet_data)
		goto fail;
	vt->packet_capacity = VT_PACKET_CAPACITY;

	CMVideoCodecType codecType =
		vt->hevc ? kCMVideoCodecType_HEVC : kCMVideoCodecType_H264;
	status = VTCompressionSessionCreate(NULL, vt->width, vt->height, codecType,
					    NULL, NULL, NULL, &vt->session);
	if (status != noErr || !vt->session) {
		blog(LOG_ERROR, "videotoolbox: session create failed: %d", (int)status);
		goto fail;
	}

	VTSessionSetProperty(vt->session, kVTCompressionPropertyKey_RealTime,
			     kCFBooleanTrue);
	VTSessionSetProperty(vt->session, kVTCompressionPropertyKey_Width,
			     (__bridge CFNumberRef)@(vt->width));
	VTSessionSetProperty(vt->session, kVTCompressionPropertyKey_Height,
			     (__bridge CFNumberRef)@(vt->height));
	profile = vt->hevc ? kVTProfileLevel_HEVC_Main_AutoLevel
			   : kVTProfileLevel_H264_High_AutoLevel;
	VTSessionSetProperty(vt->session, kVTCompressionPropertyKey_ProfileLevel,
			     profile);
	VTSessionSetProperty(vt->session, kVTCompressionPropertyKey_AllowFrameReordering,
			     kCFBooleanFalse);
	int32_t keyint = (int32_t)obs_data_get_int(settings, "keyint_sec");
	if (keyint <= 0)
		keyint = 2;
	VTSessionSetProperty(vt->session,
			     kVTCompressionPropertyKey_MaxKeyFrameInterval,
			     (__bridge CFNumberRef)@(keyint));
	VTSessionSetProperty(vt->session, kVTCompressionPropertyKey_AverageBitRate,
			     (__bridge CFNumberRef)@(vt->bitrate));

	status = VTCompressionSessionPrepareToEncodeFrames(vt->session);
	if (status != noErr) {
		blog(LOG_ERROR, "videotoolbox: prepare failed: %d", (int)status);
		goto fail;
	}
	return vt;

fail:
	if (vt->session)
		CFRelease(vt->session);
	bfree(vt->packet_data);
	bfree(vt);
	return NULL;
}

static void vt_video_destroy(void *data)
{
	struct vt_video *vt = data;

	if (!vt)
		return;
	if (vt->session) {
		VTCompressionSessionInvalidate(vt->session);
		CFRelease(vt->session);
	}
	bfree(vt->extra_data);
	bfree(vt->packet_data);
	bfree(vt);
}

static CVPixelBufferRef vt_make_pixel_buffer(struct vt_video *vt,
					     struct encoder_frame *frame)
{
	NSDictionary *attrs = @{
		(id)kCVPixelBufferPixelFormatTypeKey :
			@(kCVPixelBufferPixelFormatType_420YpCbCr8BiPlanarVideoRange),
		(id)kCVPixelBufferWidthKey : @(vt->width),
		(id)kCVPixelBufferHeightKey : @(vt->height),
	};
	CVPixelBufferRef buffer = NULL;

	if (CVPixelBufferCreate(kCFAllocatorDefault, vt->width, vt->height,
				kCVPixelBufferPixelFormatType_420YpCbCr8BiPlanarVideoRange,
				(__bridge CFDictionaryRef)attrs, &buffer) != kCVReturnSuccess)
		return NULL;

	CVPixelBufferLockBaseAddress(buffer, 0);
	uint32_t row;
	for (row = 0; row < vt->height; row++) {
		uint8_t *dst = ((uint8_t *)CVPixelBufferGetBaseAddressOfPlane(buffer, 0) +
				(size_t)row * CVPixelBufferGetBytesPerRowOfPlane(buffer, 0));
		memcpy(dst, frame->data[0] + (size_t)row * frame->linesize[0], vt->width);
	}
	for (row = 0; row < vt->height / 2; row++) {
		uint8_t *dst = ((uint8_t *)CVPixelBufferGetBaseAddressOfPlane(buffer, 1) +
				(size_t)row * CVPixelBufferGetBytesPerRowOfPlane(buffer, 1));
		memcpy(dst, frame->data[1] + (size_t)row * frame->linesize[1], vt->width);
	}
	CVPixelBufferUnlockBaseAddress(buffer, 0);
	return buffer;
}

static bool vt_video_encode(void *data, struct encoder_frame *frame,
			    struct encoder_packet *packet, bool *received_packet)
{
	struct vt_video *vt = data;

	*received_packet = false;

	if (frame) {
		CVPixelBufferRef buffer = vt_make_pixel_buffer(vt, frame);
		int64_t pts_us = (int64_t)((double)frame->pts * vt->fps_den * 1000000.0 /
					   vt->fps_num);

		if (buffer) {
			CMTime pts = CMTimeMake(pts_us, 1000000);
			VTCompressionSessionEncodeFrame(
				vt->session, buffer, pts, kCMTimeInvalid, NULL, NULL,
				vt_output_callback, vt);
			CFRelease(buffer);
		}
	} else {
		VTCompressionSessionCompleteFrames(vt->session,
						   kCMTimeInvalid);
	}

	if (!vt->has_packet)
		return true;

	vt->has_packet = false;
	packet->data = vt->packet_data;
	packet->size = vt->packet_size;
	packet->pts = vt->packet_pts_us;
	packet->dts = vt->packet_pts_us;
	packet->timebase_num = 1;
	packet->timebase_den = 1000000;
	packet->type = OBS_ENCODER_VIDEO;
	packet->keyframe = vt->packet_keyframe;
	*received_packet = true;
	return true;
}

static bool vt_video_get_extra_data(void *data, uint8_t **extra_data, size_t *size)
{
	struct vt_video *vt = data;

	if (!vt->extra_data)
		return false;
	*extra_data = vt->extra_data;
	*size = vt->extra_size;
	return true;
}

static void vt_video_get_info(void *data, struct video_scale_info *info)
{
	(void)data;
	info->format = VIDEO_FORMAT_NV12;
	info->range = VIDEO_RANGE_PARTIAL;
	info->colorspace = VIDEO_CS_709;
}

static bool vt_video_update(void *data, obs_data_t *settings)
{
	struct vt_video *vt = data;
	int32_t bitrate = (int32_t)obs_data_get_int(settings, "bitrate");

	if (bitrate > 0 && vt->session) {
		VTSessionSetProperty(vt->session,
				     kVTCompressionPropertyKey_ExpectedSourceFrameRate,
				     (__bridge CFNumberRef)@(vt->fps_num / vt->fps_den));
		VTSessionSetProperty(vt->session,
				     kVTCompressionPropertyKey_AverageBitRate,
				     (__bridge CFNumberRef)@(bitrate));
		vt->bitrate = bitrate;
	}
	return true;
}

static obs_properties_t *vt_video_properties(void *data)
{
	obs_properties_t *props = obs_properties_create();

	(void)data;
	obs_properties_add_int(props, "bitrate", "Video bitrate (bps)", 100000,
			       50000000, 100000);
	obs_properties_add_int(props, "keyint_sec", "Key frame interval (s)", 1,
			       10, 1);
	return props;
}

struct obs_encoder_info videotoolbox_h264_info = {
	.id = "ios_videotoolbox_h264",
	.type = OBS_ENCODER_VIDEO,
	.codec = "h264",
	.get_name = vt_video_name,
	.create = vt_video_create,
	.destroy = vt_video_destroy,
	.encode = vt_video_encode,
	.get_defaults = vt_video_defaults,
	.get_properties = vt_video_properties,
	.update = vt_video_update,
	.get_extra_data = vt_video_get_extra_data,
	.get_video_info = vt_video_get_info,
	.type_data = "VideoToolbox H.264",
};

struct obs_encoder_info videotoolbox_hevc_info = {
	.id = "ios_videotoolbox_hevc",
	.type = OBS_ENCODER_VIDEO,
	.codec = "hevc",
	.get_name = vt_video_name,
	.create = vt_video_create,
	.destroy = vt_video_destroy,
	.encode = vt_video_encode,
	.get_defaults = vt_video_defaults,
	.get_properties = vt_video_properties,
	.update = vt_video_update,
	.get_extra_data = vt_video_get_extra_data,
	.get_video_info = vt_video_get_info,
	.type_data = "VideoToolbox HEVC",
};

/* ----------------------------------------------------------------- audio */

static const char *vt_audio_name(void *unused)
{
	(void)unused;
	return "AudioToolbox AAC";
}

static void vt_audio_defaults(obs_data_t *settings)
{
	obs_data_set_default_int(settings, "sample_rate", 48000);
	obs_data_set_default_int(settings, "channels", 2);
	obs_data_set_default_int(settings, "bitrate", 128000);
}

static OSStatus vt_audio_pull(void *inRefCon, AudioConverterRef inAudioConverter,
			      UInt32 *ioNumberDataPackets,
			      AudioBufferList *ioData,
			      AudioStreamPacketDescription **outDataPacketDescription,
			      void *inUserData)
{
	struct vt_audio *vt = (struct vt_audio *)inRefCon;

	(void)inAudioConverter;
	(void)outDataPacketDescription;
	(void)inUserData;

	if (vt->eos || vt->input_remaining == 0) {
		vt->eos = true;
		return kAudioConverterEndOfStreamErr;
	}

	size_t bytes = vt->input_remaining;
	if (ioData->mBuffers[0].mDataByteSize < bytes)
		bytes = ioData->mBuffers[0].mDataByteSize;
	memcpy(ioData->mBuffers[0].mData, vt->input_ptr, bytes);
	ioData->mBuffers[0].mDataByteSize = (UInt32)bytes;
	vt->input_ptr += bytes;
	vt->input_remaining -= bytes;
	*ioNumberDataPackets = 1;
	return noErr;
}

static void *vt_audio_create(obs_data_t *settings, obs_encoder_t *encoder)
{
	struct vt_audio *vt = bzalloc(sizeof(*vt));
	AudioStreamBasicDescription inFormat = {0};
	AudioStreamBasicDescription outFormat = {0};
	OSStatus status;

	if (!vt)
		return NULL;

	vt->encoder = encoder;
	vt->sample_rate = (uint32_t)obs_data_get_int(settings, "sample_rate");
	if (vt->sample_rate < 8000)
		vt->sample_rate = 48000;
	vt->channels = (uint32_t)obs_data_get_int(settings, "channels");
	if (vt->channels < 1)
		vt->channels = 1;
	if (vt->channels > 2)
		vt->channels = 2;
	vt->bitrate = (int32_t)obs_data_get_int(settings, "bitrate");
	if (vt->bitrate <= 0)
		vt->bitrate = 128000;

	inFormat.mSampleRate = vt->sample_rate;
	inFormat.mFormatID = kAudioFormatLinearPCM;
	inFormat.mFormatFlags =
		kAudioFormatFlagIsSignedInteger | kAudioFormatFlagIsPacked;
	inFormat.mBytesPerPacket = 2 * vt->channels;
	inFormat.mFramesPerPacket = 1;
	inFormat.mBytesPerFrame = 2 * vt->channels;
	inFormat.mChannelsPerFrame = vt->channels;
	inFormat.mBitsPerChannel = 16;

	outFormat.mSampleRate = vt->sample_rate;
	outFormat.mFormatID = kAudioFormatMPEG4AAC;
	outFormat.mChannelsPerFrame = vt->channels;
	outFormat.mFramesPerPacket = 1024;

	status = AudioConverterNew(&inFormat, &outFormat, &vt->converter);
	if (status != noErr || !vt->converter) {
		blog(LOG_ERROR, "audiotoolbox_aac: converter create failed: %d",
		     (int)status);
		bfree(vt);
		return NULL;
	}

	AudioConverterSetProperty(vt->converter, kAudioEncodeBitRateProperty,
				  sizeof(vt->bitrate), &vt->bitrate);

	UInt32 cookieSize = 0;
	status = AudioConverterGetProperty(vt->converter,
					   kAudioConverterDecompressionMagicCookie,
					   &cookieSize, NULL);
	if (status == noErr && cookieSize > 0) {
		vt->asc = bmalloc(cookieSize);
		if (vt->asc && AudioConverterGetProperty(
					 vt->converter,
					 kAudioConverterDecompressionMagicCookie,
					 &cookieSize, vt->asc) == noErr)
			vt->asc_size = cookieSize;
	}

	vt->packet_data = bmalloc(VT_PACKET_CAPACITY);
	if (!vt->packet_data) {
		AudioConverterDispose(vt->converter);
		bfree(vt);
		return NULL;
	}
	vt->packet_capacity = VT_PACKET_CAPACITY;
	return vt;
}

static void vt_audio_destroy(void *data)
{
	struct vt_audio *vt = data;

	if (!vt)
		return;
	if (vt->converter)
		AudioConverterDispose(vt->converter);
	bfree(vt->asc);
	bfree(vt->packet_data);
	bfree(vt);
}

static size_t vt_audio_frame_size(void *data)
{
	(void)data;
	return 1024;
}

static bool vt_audio_encode(void *data, struct encoder_frame *frame,
			    struct encoder_packet *packet, bool *received_packet)
{
	struct vt_audio *vt = data;
	AudioBufferList list;
	UInt32 num_packets = 1;
	OSStatus status;

	*received_packet = false;

	if (frame) {
		vt->eos = false;
		vt->input_ptr = frame->data[0];
		vt->input_remaining =
			(size_t)frame->frames * vt->channels * 2;
	}

	memset(&list, 0, sizeof(list));
	list.mNumberBuffers = 1;
	list.mBuffers[0].mNumberChannels = vt->channels;
	list.mBuffers[0].mData = vt->packet_data;
	list.mBuffers[0].mDataByteSize = (UInt32)vt->packet_capacity;

	status = AudioConverterFillComplexBuffer(vt->converter, vt_audio_pull, vt,
						 &num_packets, &list, NULL);
	if (status != noErr || num_packets == 0 ||
	    list.mBuffers[0].mDataByteSize == 0)
		return true;

	packet->data = vt->packet_data;
	packet->size = list.mBuffers[0].mDataByteSize;
	packet->pts = (int64_t)(vt->samples_encoded * 1000000 / vt->sample_rate);
	packet->dts = packet->pts;
	packet->timebase_num = 1;
	packet->timebase_den = 1000000;
	packet->type = OBS_ENCODER_AUDIO;
	packet->keyframe = true;
	*received_packet = true;
	vt->samples_encoded += 1024;
	return true;
}

static bool vt_audio_get_extra_data(void *data, uint8_t **extra_data, size_t *size)
{
	struct vt_audio *vt = data;

	if (!vt->asc)
		return false;
	*extra_data = vt->asc;
	*size = vt->asc_size;
	return true;
}

static void vt_audio_get_info(void *data, struct audio_convert_info *info)
{
	struct vt_audio *vt = data;

	info->format = AUDIO_FORMAT_16BIT;
	info->samples_per_sec = vt->sample_rate;
	info->speakers = vt->channels >= 2 ? SPEAKERS_STEREO : SPEAKERS_MONO;
	info->allow_clipping = false;
}

static obs_properties_t *vt_audio_properties(void *data)
{
	obs_properties_t *props = obs_properties_create();

	(void)data;
	obs_properties_add_int(props, "bitrate", "Audio bitrate (bps)", 32000,
			       320000, 8000);
	obs_properties_add_int(props, "sample_rate", "Sample rate", 8000, 48000,
			       1000);
	obs_properties_add_int(props, "channels", "Channels", 1, 2, 1);
	return props;
}

struct obs_encoder_info audiotoolbox_aac_info = {
	.id = "ios_audiotoolbox_aac",
	.type = OBS_ENCODER_AUDIO,
	.codec = "aac",
	.get_name = vt_audio_name,
	.create = vt_audio_create,
	.destroy = vt_audio_destroy,
	.encode = vt_audio_encode,
	.get_frame_size = vt_audio_frame_size,
	.get_defaults = vt_audio_defaults,
	.get_properties = vt_audio_properties,
	.get_extra_data = vt_audio_get_extra_data,
	.get_audio_info = vt_audio_get_info,
};
