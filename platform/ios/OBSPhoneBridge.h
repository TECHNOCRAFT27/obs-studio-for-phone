#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stdint.h>

/*
 * C bridge between the SwiftUI shell and the mobile core (Phase 3).
 * Mirrors the Android JNI surface. All calls must run on the engine
 * (main) thread the app dedicates to libobs.
 *
 * mobile_ios_attach_display needs the iOS graphics backend (EAGL shim over
 * libobs-gles or libobs-metal — see docs/phase-3.md spike notes); until it
 * lands it returns false and the preview stays black while capture/encode
 * paths are exercised headlessly in tests.
 */
bool mobile_ios_startup(const char *data_path, const char *config_path,
			uint32_t width, uint32_t height, uint32_t fps);
void mobile_ios_shutdown(void);
bool mobile_ios_attach_display(void *view, uint32_t width, uint32_t height);
bool mobile_ios_start_camera(uint32_t width, uint32_t height, uint32_t fps);
bool mobile_ios_start_mic(void);
void mobile_ios_stop_capture(void);
bool mobile_ios_start_recording(const char *path);
void mobile_ios_stop_recording(void);
bool mobile_ios_start_streaming(const char *server_url, const char *stream_key);
void mobile_ios_stop_streaming(void);
const char *mobile_ios_status_line(void);

#ifdef __cplusplus
}
#endif
