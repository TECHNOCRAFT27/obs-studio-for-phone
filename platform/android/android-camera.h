#pragma once

/*
 * Android capture backend entry points.
 *
 * Kotlin owns Camera2 session management (lens choice, torch, exposure); the
 * native side owns the AImageReader the session renders into and converts
 * YUV_420_888 -> NV12 for libobs.
 *
 * v1 supports one camera source at a time; JNI uses the singleton accessors
 * below instead of poking into libobs source internals.
 */

#include <stdbool.h>

#include <android/native_window.h>

#include <obs.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Creates the AImageReader on first use and returns its ANativeWindow. Null on
 * failure. The caller (Kotlin) wraps it in a Surface and adds it to the
 * Camera2 capture session. */
ANativeWindow *mobile_android_camera_window(void);

/* Callback drain used by the obs source's video_tick; safe to call often. */
void mobile_android_camera_drain(void);

/* Frames handed to libobs so far; 0 = camera not producing pictures yet. */
uint64_t mobile_android_camera_frames(void);

/* Same pair for the MediaProjection screen source: Kotlin wraps the
 * returned window in a Surface for its VirtualDisplay. */
ANativeWindow *mobile_android_screen_window(void);

/* Screen frames handed to libobs; 0 = nothing captured yet. */
uint64_t mobile_android_screen_frames(void);

/* Still-image source (raw NV12 file, id "android_image"): it has no
 * window or singleton accessor, but the info struct is declared here so
 * capture-image.c and the static module registry share one prototype. */
extern struct obs_source_info android_image_info;

#ifdef __cplusplus
}
#endif
