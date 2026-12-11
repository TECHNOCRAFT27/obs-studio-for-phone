#pragma once

/*
 * NV12 → RGBA renderer for the mobile preview pipeline.
 *
 * Requires a current EGL context (see egl-context.h). The renderer owns its
 * program, textures and offscreen framebuffer; it never creates a context.
 * Upload and draw are separate calls so the caller can submit a frame and
 * decide when to composite or read it back.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * YUV→RGB matrices. The coefficients are the BT.709 / BT.601 luma weights;
 * `limited` selects the 16–235 / 16–240 studio range.
 */
enum mobile_color_space {
	MOBILE_CS_709_LIMITED,
	MOBILE_CS_709_FULL,
	MOBILE_CS_601_LIMITED,
	MOBILE_CS_601_FULL,
};

typedef struct mobile_renderer mobile_renderer_t;

struct mobile_renderer_desc {
	uint32_t width;
	uint32_t height;
	enum mobile_color_space color_space;
};

bool mobile_renderer_create(const struct mobile_renderer_desc *desc,
			    mobile_renderer_t **out);
void mobile_renderer_destroy(mobile_renderer_t *renderer);

bool mobile_renderer_resize(mobile_renderer_t *renderer, uint32_t width,
			    uint32_t height);
bool mobile_renderer_set_color_space(mobile_renderer_t *renderer,
				     enum mobile_color_space color_space);

/*
 * Uploads one NV12 frame with explicit strides. Width/height must match the
 * renderer size; call resize first on geometry changes.
 */
bool mobile_renderer_upload_nv12(mobile_renderer_t *renderer, const uint8_t *y,
				 size_t y_stride, const uint8_t *uv,
				 size_t uv_stride, uint32_t width,
				 uint32_t height);

/* Draws the last uploaded frame into the renderer's own FBO. */
bool mobile_renderer_present_offscreen(mobile_renderer_t *renderer);
/* Draws into the currently bound framebuffer (0 = EGL window surface). */
bool mobile_renderer_present_surface(mobile_renderer_t *renderer,
				     uint32_t surface_width,
				     uint32_t surface_height);

bool mobile_renderer_read_rgba(mobile_renderer_t *renderer, uint8_t *dst);
uint32_t mobile_renderer_hash(mobile_renderer_t *renderer);
uint32_t mobile_renderer_width(const mobile_renderer_t *renderer);
uint32_t mobile_renderer_height(const mobile_renderer_t *renderer);
enum mobile_color_space
mobile_renderer_color_space(const mobile_renderer_t *renderer);

#ifdef __cplusplus
}
#endif
