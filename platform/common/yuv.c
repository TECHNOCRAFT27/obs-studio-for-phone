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
	/* Semi-planar: U/V alias one interleaved buffer with pixel_stride 2,
	 * so each chroma row's first `width` bytes are already NV12 UV
	 * pairs and can be copied wholesale (O1). Masking to an even width
	 * keeps odd widths byte-identical to the scalar path below, which
	 * writes only width/2 pairs. */
	const int semiplanar = (v == u && u_pixel_stride == 2);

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

		if (semiplanar) {
			memcpy(out, us, (size_t)(width & ~1u));
			continue;
		}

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

/* Maps a source pixel (x, y) in a w x h plane to its position in the
 * clockwise-rotated plane. The caller reads the destination size back from
 * the same angle. */
static void rotate_xy(uint32_t x, uint32_t y, uint32_t w, uint32_t h,
		      uint32_t angle, uint32_t *dx, uint32_t *dy)
{
	switch (angle) {
	case 90:
		*dx = h - 1 - y;
		*dy = x;
		break;
	case 180:
		*dx = w - 1 - x;
		*dy = h - 1 - y;
		break;
	default: /* 270 */
		*dx = y;
		*dy = w - 1 - x;
		break;
	}
}

void mobile_nv12_rotate(uint8_t *dst, size_t dst_stride, const uint8_t *src,
			size_t src_stride, uint32_t width, uint32_t height,
			uint32_t degrees_cw)
{
	uint32_t angle = degrees_cw % 360;
	uint32_t row, x;
	uint32_t out_w, out_h;

	if (!dst || !src || width == 0 || height == 0)
		return;

	if (angle == 0) {
		for (row = 0; row < height + height / 2; row++)
			memcpy(dst + (size_t)row * dst_stride,
			       src + (size_t)row * src_stride, width);
		return;
	}

	angle -= angle % 90;
	if (angle == 0) {
		for (row = 0; row < height + height / 2; row++)
			memcpy(dst + (size_t)row * dst_stride,
			       src + (size_t)row * src_stride, width);
		return;
	}

	if (angle == 90 || angle == 270) {
		out_w = height;
		out_h = width;
	} else {
		out_w = width;
		out_h = height;
	}

	/* Luma. */
	for (row = 0; row < height; row++) {
		for (x = 0; x < width; x++) {
			uint32_t dx, dy;

			rotate_xy(x, row, width, height, angle, &dx, &dy);
			dst[(size_t)dy * dst_stride + dx] =
				src[(size_t)row * src_stride + x];
		}
	}

	/* Chroma: UV pairs are single 2-byte samples on a w/2 x h/2 grid. */
	{
		const uint8_t *src_uv = src + (size_t)height * src_stride;
		uint8_t *dst_uv = dst + (size_t)out_h * dst_stride;

		for (row = 0; row < height / 2; row++) {
			for (x = 0; x < width / 2; x++) {
				uint32_t dx, dy;
				const uint8_t *pair =
					src_uv + (size_t)row * src_stride + x * 2;
				uint8_t *out;

				rotate_xy(x, row, width / 2, height / 2, angle,
					  &dx, &dy);
				out = dst_uv + (size_t)dy * dst_stride + dx * 2;
				out[0] = pair[0];
				out[1] = pair[1];
			}
		}
	}
}
