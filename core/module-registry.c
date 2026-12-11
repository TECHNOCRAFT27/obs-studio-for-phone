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
#endif

void obs_mobile_register_modules(void)
{
#if OBS_MOBILE_FAKE_SOURCES
	obs_register_source(&mobile_fake_camera_info);
#endif

#if defined(__ANDROID__)
	obs_register_source(&android_camera_info);
	obs_register_source(&android_mic_info);
#endif
}
