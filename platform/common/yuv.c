#include "yuv.h"

#include <string.h>

void mobile_yuv420_to_nv12(uint8_t *dst, size_t dst_stride, const uint8_t *y,
			   size_t y_stride, size_t y_pixel_stride,
			   const uint8_t *u, size_t u_stride,
			   size_t u_pixel_stride, const uint8_t *v,
			   size_t v_stride, size_t v_pixel_stride,
			   uint32_t width, uint32_t height)
{
	uint32_t row, x;

	if (!dst || !y || !u || !v || width == 0 || height == 0)
		return;

	for (row = 0; row < height; row++) {
		const uint8_t *src = y + (size_t)row * y_stride;
		uint8_t *out = dst + (size_t)row * dst_stride;

		if (y_pixel_stride == 1) {
			memcpy(out, src, width);
		} else {
			for (x = 0; x < width; x++)
				out[x] = src[(size_t)x * y_pixel_stride];
		}
	}

	for (row = 0; row < height / 2; row++) {
		const uint8_t *us = u + (size_t)row * u_stride;
		const uint8_t *vs =
			(v == u) ? us : v + (size_t)row * v_stride;
		uint8_t *out = dst + (size_t)(height + row) * dst_stride;

		for (x = 0; x < width / 2; x++) {
			size_t sx = (size_t)x * u_pixel_stride;

			out[x * 2] = us[sx];
			if (v == u) {
				/* Interleaved U,V,U,V...: pixel_stride is 2
				 * bytes, so V is the next byte. */
				out[x * 2 + 1] = us[sx + 1];
			} else {
				out[x * 2 + 1] =
					vs[(size_t)x * v_pixel_stride];
			}
		}
	}
}
