#include <aaudio/AAudio.h>

#include <string.h>

#include <obs-module.h>
#include <util/bmem.h>
#include <util/platform.h>

/*
 * android_mic — AAudio capture source.
 *
 * AAudio delivers 16-bit PCM on its own callback thread. The callback hands
 * the buffer straight to libobs, which copies it into the audio queue; the
 * engine timestamps it with os_gettime_ns() so the clock domain matches the
 * rest of libobs.
 *
 * Realtime caveat: obs_source_output_audio() takes a lock and may allocate.
 * That is acceptable for the Phase 1 scaffold; Phase 2 moves the callback to
 * a lock-free ring buffer drained by the engine thread.
 */

struct android_mic {
	obs_source_t *source;
	AAudioStream *stream;
	uint32_t sample_rate;
	uint32_t channels;
};

static const char *android_mic_name(void *unused)
{
	(void)unused;
	return "Android Microphone (AAudio)";
}

static void android_mic_defaults(obs_data_t *settings)
{
	obs_data_set_default_int(settings, "sample_rate", 48000);
	obs_data_set_default_int(settings, "channels", 1);
}

static aaudio_data_callback_result_t mic_data_callback(
	AAudioStream *stream, void *userdata, void *audio_data,
	int32_t num_frames)
{
	struct android_mic *mic = userdata;
	struct obs_source_audio out;

	(void)stream;

	if (!mic || num_frames <= 0)
		return AAUDIO_CALLBACK_RESULT_CONTINUE;

	memset(&out, 0, sizeof(out));
	out.data[0] = audio_data;
	out.frames = (uint32_t)num_frames;
	out.speakers = mic->channels >= 2 ? SPEAKERS_STEREO : SPEAKERS_MONO;
	out.format = AUDIO_FORMAT_16BIT;
	out.samples_per_sec = mic->sample_rate;
	out.timestamp = os_gettime_ns();

	obs_source_output_audio(mic->source, &out);
	return AAUDIO_CALLBACK_RESULT_CONTINUE;
}

static void mic_error_callback(AAudioStream *stream, void *userdata,
			       aaudio_result_t error)
{
	(void)userdata;
	blog(LOG_WARNING, "android_mic: stream %p error %d", (void *)stream,
	     (int)error);
}

static void close_stream(struct android_mic *mic)
{
	if (!mic->stream)
		return;
	AAudioStream_requestStop(mic->stream);
	AAudioStream_close(mic->stream);
	mic->stream = NULL;
}

static bool open_stream(struct android_mic *mic)
{
	AAudioStreamBuilder *builder = NULL;
	aaudio_result_t result;

	result = AAudio_createStreamBuilder(&builder);
	if (result != AAUDIO_OK)
		return false;

	AAudioStreamBuilder_setDirection(builder, AAUDIO_DIRECTION_INPUT);
	AAudioStreamBuilder_setPerformanceMode(
		builder, AAUDIO_PERFORMANCE_MODE_LOW_LATENCY);
	AAudioStreamBuilder_setSharingMode(builder, AAUDIO_SHARING_MODE_SHARED);
	AAudioStreamBuilder_setFormat(builder, AAUDIO_FORMAT_PCM_I16);
	AAudioStreamBuilder_setChannelCount(builder, mic->channels);
	AAudioStreamBuilder_setSampleRate(builder, mic->sample_rate);
	AAudioStreamBuilder_setDataCallback(builder, mic_data_callback, mic);
	AAudioStreamBuilder_setErrorCallback(builder, mic_error_callback, mic);

	result = AAudioStreamBuilder_openStream(builder, &mic->stream);
	AAudioStreamBuilder_delete(builder);
	if (result != AAUDIO_OK) {
		blog(LOG_ERROR, "android_mic: open failed: %d", (int)result);
		mic->stream = NULL;
		return false;
	}

	result = AAudioStream_requestStart(mic->stream);
	if (result != AAUDIO_OK) {
		blog(LOG_ERROR, "android_mic: start failed: %d", (int)result);
		close_stream(mic);
		return false;
	}
	return true;
}

static void *android_mic_create(obs_data_t *settings, obs_source_t *source)
{
	struct android_mic *mic = bzalloc(sizeof(*mic));

	mic->source = source;
	mic->sample_rate = (uint32_t)obs_data_get_int(settings, "sample_rate");
	mic->channels = (uint32_t)obs_data_get_int(settings, "channels");
	if (mic->sample_rate < 8000)
		mic->sample_rate = 48000;
	if (mic->channels < 1)
		mic->channels = 1;
	if (mic->channels > 2)
		mic->channels = 2;

	open_stream(mic);
	return mic;
}

static void android_mic_destroy(void *data)
{
	struct android_mic *mic = data;

	if (!mic)
		return;
	close_stream(mic);
	bfree(mic);
}

static void android_mic_update(void *data, obs_data_t *settings)
{
	struct android_mic *mic = data;
	uint32_t rate = (uint32_t)obs_data_get_int(settings, "sample_rate");
	uint32_t channels = (uint32_t)obs_data_get_int(settings, "channels");

	if (channels < 1)
		channels = 1;
	if (channels > 2)
		channels = 2;

	if (rate == mic->sample_rate && channels == mic->channels)
		return;

	close_stream(mic);
	mic->sample_rate = rate >= 8000 ? rate : 48000;
	mic->channels = channels;
	open_stream(mic);
}

static obs_properties_t *android_mic_properties(void *data)
{
	obs_properties_t *props = obs_properties_create();

	(void)data;
	obs_properties_add_int(props, "sample_rate", "Sample rate", 8000,
			       48000, 1);
	obs_properties_add_int(props, "channels", "Channels", 1, 2, 1);
	return props;
}

struct obs_source_info android_mic_info = {
	.id = "android_mic",
	.type = OBS_SOURCE_TYPE_INPUT,
	.output_flags = OBS_SOURCE_AUDIO | OBS_SOURCE_DO_NOT_SELF_MONITOR,
	.get_name = android_mic_name,
	.create = android_mic_create,
	.destroy = android_mic_destroy,
	.get_defaults = android_mic_defaults,
	.get_properties = android_mic_properties,
	.update = android_mic_update,
};
