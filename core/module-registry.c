#include <obs-module.h>

/*
 * Static module registry.
 *
 * Mobile apps must not scan for .so plugins: iOS forbids unsigned dynamic code
 * and Android packaging/policy makes it a liability. Each kept module exposes a
 * plain registration function that we call here instead of obs_module_load().
 */

extern struct obs_source_info mobile_fake_camera_info;

#if defined(__ANDROID__)
extern struct obs_source_info android_camera_info;
extern struct obs_source_info android_mic_info;
extern struct obs_encoder_info mediacodec_h264_info;
extern struct obs_encoder_info mediacodec_aac_info;
extern struct obs_service_info mobile_rtmp_service_info;
/* OBS's own outputs, built from the pinned obs-studio checkout: the
 * standalone MP4/FLV muxers and the RTMP output with vendored librtmp. */
extern struct obs_output_info mp4_output_info;
extern struct obs_output_info mov_output_info;
extern struct obs_output_info flv_output_info;
extern struct obs_output_info rtmp_output_info;
extern struct obs_output_info null_output_info;
#endif

void obs_mobile_register_modules(void)
{
#if OBS_MOBILE_FAKE_SOURCES
	obs_register_source(&mobile_fake_camera_info);
#endif

#if defined(__ANDROID__)
	obs_register_source(&android_camera_info);
	obs_register_source(&android_mic_info);
	obs_register_encoder(&mediacodec_h264_info);
	obs_register_encoder(&mediacodec_aac_info);
	obs_register_service(&mobile_rtmp_service_info);
	obs_register_output(&mp4_output_info);
	obs_register_output(&mov_output_info);
	obs_register_output(&flv_output_info);
	obs_register_output(&rtmp_output_info);
	obs_register_output(&null_output_info);
#endif
}
