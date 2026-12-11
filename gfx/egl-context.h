#pragma once

/*
 * EGL context management for the mobile renderer.
 *
 * Two modes share one implementation:
 *   - window:   an EGL window surface wrapping an ANativeWindow (Android) or
 *               any other native window handle the platform provides;
 *   - offscreen: surfaceless EGL (Mesa) or a pbuffer, used by host tests and
 *               thumbnail generation.
 *
 * The context is not thread-affine by itself: whoever calls make_current owns
 * it until another thread makes a context current. The engine keeps it on the
 * render thread.
 */

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct mobile_egl mobile_egl_t;

enum mobile_egl_result {
	MOBILE_EGL_OK = 0,
	MOBILE_EGL_ERROR = 1,
	/* No usable EGL display: tests treat this as a skip, not a failure. */
	MOBILE_EGL_UNAVAILABLE = 77,
};

struct mobile_egl_desc {
	/* ANativeWindow* on Android. Ignored when offscreen is true. */
	void *native_window;
	uint32_t width;
	uint32_t height;
	bool offscreen;
	bool quiet;
};

int mobile_egl_create(const struct mobile_egl_desc *desc, mobile_egl_t **out);
void mobile_egl_destroy(mobile_egl_t *egl);

bool mobile_egl_make_current(mobile_egl_t *egl);
/* No-op offscreen; calls eglSwapBuffers for a window surface. */
bool mobile_egl_swap(mobile_egl_t *egl);
bool mobile_egl_resize(mobile_egl_t *egl, uint32_t width, uint32_t height);

/*
 * Android destroys the native window on rotation, multi-window resize and
 * surface loss. Call this from surfaceChanged/surfaceDestroyed instead of
 * tearing the whole context down; the GL objects survive.
 */
bool mobile_egl_recreate_surface(mobile_egl_t *egl, void *native_window,
				 uint32_t width, uint32_t height);
/* Drops the window surface but keeps the context and its GL objects. */
void mobile_egl_detach_surface(mobile_egl_t *egl);
bool mobile_egl_has_window(const mobile_egl_t *egl);

const char *mobile_egl_renderer(const mobile_egl_t *egl);
const char *mobile_egl_version(const mobile_egl_t *egl);
uint32_t mobile_egl_width(const mobile_egl_t *egl);
uint32_t mobile_egl_height(const mobile_egl_t *egl);

/*
 * Why the last create/recreate/resize failed, as a short human string
 * ("eglCreateWindowSurface failed (0x3003)"). Empty if nothing failed. Used by
 * the Android status line so a blank screen reports its cause on the device.
 */
const char *mobile_egl_last_error(void);

#ifdef __cplusplus
}
#endif
