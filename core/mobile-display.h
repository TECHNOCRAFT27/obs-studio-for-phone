#pragma once

/*
 * mobile_display — the engine's preview surface.
 *
 * Owns an EGL context and an NV12 renderer for one native window (Android) or
 * an offscreen surface (host tests, thumbnails). It deliberately does not
 * depend on libobs' graphics backend yet: until libobs-gles exists, captured
 * frames are submitted here directly.
 *
 * Threading: create/make-current/destroy on the render thread. submit may be
 * called by the capture thread only while a render is not in flight; the
 * engine serialises both through its frame queue.
 */

#include <stdbool.h>
#include <stdint.h>

#include "egl-context.h"
#include "gles-renderer.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct mobile_display mobile_display_t;

struct mobile_display_desc {
	/* ANativeWindow* on Android; NULL for offscreen. */
	void *native_window;
	uint32_t width;
	uint32_t height;
	bool offscreen;
	bool quiet;
	enum mobile_color_space color_space;
};

/* Returns MOBILE_EGL_OK / MOBILE_EGL_ERROR / MOBILE_EGL_UNAVAILABLE (77). */
int mobile_display_create(const struct mobile_display_desc *desc,
			  mobile_display_t **out);
void mobile_display_destroy(mobile_display_t *display);

bool mobile_display_resize(mobile_display_t *display, uint32_t width,
			   uint32_t height);
/* Re-attach after the platform destroyed the native window. */
bool mobile_display_recreate_surface(mobile_display_t *display,
				     void *native_window, uint32_t width,
				     uint32_t height);
/* Surface gone (app paused / display off); GL objects survive. */
void mobile_display_detach(mobile_display_t *display);
bool mobile_display_make_current(mobile_display_t *display);
bool mobile_display_has_window(const mobile_display_t *display);

bool mobile_display_submit_nv12(mobile_display_t *display, const uint8_t *y,
				size_t y_stride, const uint8_t *uv,
				size_t uv_stride, uint32_t width,
				uint32_t height);

/* Draws the submitted frame and swaps if the display has a window. */
bool mobile_display_present(mobile_display_t *display);
/* Offscreen only: copies the rendered frame as RGBA, top-down. */
bool mobile_display_read_rgba(mobile_display_t *display, uint8_t *dst);
uint32_t mobile_display_hash(mobile_display_t *display);

const char *mobile_display_egl_renderer(const mobile_display_t *display);
const char *mobile_display_egl_version(const mobile_display_t *display);

#ifdef __cplusplus
}
#endif
