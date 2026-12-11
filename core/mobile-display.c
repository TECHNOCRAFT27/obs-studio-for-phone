#include "mobile-display.h"

#include <stdlib.h>
#include <string.h>

#include "egl-context.h"

struct mobile_display {
	mobile_egl_t *egl;
	mobile_renderer_t *renderer;
};

int mobile_display_create(const struct mobile_display_desc *desc,
			  mobile_display_t **out)
{
	struct mobile_egl_desc egl_desc;
	struct mobile_renderer_desc r_desc;
	mobile_display_t *display;
	int rc;

	/* Width/height are validated by the EGL layer, which also records why it
	 * refused; a duplicate check here would hide that reason. */
	if (!desc || !out)
		return MOBILE_EGL_ERROR;

	display = calloc(1, sizeof(*display));
	if (!display)
		return MOBILE_EGL_ERROR;

	memset(&egl_desc, 0, sizeof(egl_desc));
	egl_desc.native_window = desc->native_window;
	egl_desc.width = desc->width;
	egl_desc.height = desc->height;
	egl_desc.offscreen = desc->offscreen;
	egl_desc.quiet = desc->quiet;

	rc = mobile_egl_create(&egl_desc, &display->egl);
	if (rc != MOBILE_EGL_OK) {
		free(display);
		return rc;
	}

	r_desc.width = desc->width;
	r_desc.height = desc->height;
	r_desc.color_space = desc->color_space;

	if (!mobile_renderer_create(&r_desc, &display->renderer)) {
		mobile_egl_destroy(display->egl);
		free(display);
		return MOBILE_EGL_ERROR;
	}

	*out = display;
	return MOBILE_EGL_OK;
}

void mobile_display_destroy(mobile_display_t *display)
{
	if (!display)
		return;
	if (display->egl)
		mobile_egl_make_current(display->egl);
	mobile_renderer_destroy(display->renderer);
	mobile_egl_destroy(display->egl);
	free(display);
}

bool mobile_display_resize(mobile_display_t *display, uint32_t width,
			   uint32_t height)
{
	if (!display)
		return false;
	if (!mobile_egl_make_current(display->egl))
		return false;
	if (!mobile_egl_resize(display->egl, width, height))
		return false;
	return mobile_renderer_resize(display->renderer, width, height);
}

bool mobile_display_recreate_surface(mobile_display_t *display,
				     void *native_window, uint32_t width,
				     uint32_t height)
{
	bool ok;

	if (!display)
		return false;
	ok = mobile_egl_recreate_surface(display->egl, native_window, width,
					 height);
	if (!ok)
		return false;
	return mobile_renderer_resize(display->renderer, width, height);
}

void mobile_display_detach(mobile_display_t *display)
{
	if (!display)
		return;
	mobile_egl_detach_surface(display->egl);
}

bool mobile_display_make_current(mobile_display_t *display)
{
	return display ? mobile_egl_make_current(display->egl) : false;
}

bool mobile_display_has_window(const mobile_display_t *display)
{
	return display ? mobile_egl_has_window(display->egl) : false;
}

bool mobile_display_submit_nv12(mobile_display_t *display, const uint8_t *y,
				size_t y_stride, const uint8_t *uv,
				size_t uv_stride, uint32_t width,
				uint32_t height)
{
	if (!display)
		return false;
	/* The surface may have been recreated on another Android thread; the
	 * context always has to be current before any GL call. */
	if (!mobile_egl_make_current(display->egl))
		return false;
	if (width != mobile_renderer_width(display->renderer) ||
	    height != mobile_renderer_height(display->renderer)) {
		if (!mobile_renderer_resize(display->renderer, width, height))
			return false;
	}
	return mobile_renderer_upload_nv12(display->renderer, y, y_stride, uv,
					   uv_stride, width, height);
}

bool mobile_display_present(mobile_display_t *display)
{
	if (!display)
		return false;
	if (!mobile_egl_make_current(display->egl))
		return false;

	if (mobile_egl_has_window(display->egl)) {
		uint32_t w = mobile_egl_width(display->egl);
		uint32_t h = mobile_egl_height(display->egl);

		if (!mobile_renderer_present_surface(display->renderer, w, h))
			return false;
		return mobile_egl_swap(display->egl);
	}

	return mobile_renderer_present_offscreen(display->renderer);
}

bool mobile_display_read_rgba(mobile_display_t *display, uint8_t *dst)
{
	if (!display || !dst)
		return false;
	if (!mobile_egl_make_current(display->egl))
		return false;
	return mobile_renderer_read_rgba(display->renderer, dst);
}

uint32_t mobile_display_hash(mobile_display_t *display)
{
	if (!display || !mobile_egl_make_current(display->egl))
		return 0;
	return mobile_renderer_hash(display->renderer);
}

const char *mobile_display_egl_renderer(const mobile_display_t *display)
{
	return display ? mobile_egl_renderer(display->egl) : "";
}

const char *mobile_display_egl_version(const mobile_display_t *display)
{
	return display ? mobile_egl_version(display->egl) : "";
}
