#include "test-pattern.h"

#include <string.h>

struct rgb {
	uint8_t r, g, b;
};

/* Eight SMPTE-style bars, already inside the limited RGB range. */
static const struct rgb bars[8] = {
	{235, 235, 235}, /* white   */
	{235, 235, 16},  /* yellow  */
	{16, 235, 235},  /* cyan    */
	{16, 235, 16},   /* green   */
	{235, 16, 235},  /* magenta */
	{235, 16, 16},   /* red     */
	{16, 16, 235},   /* blue    */
	{16, 16, 16},    /* black   */
};

static uint8_t clamp_u8(int v)
{
	if (v < 0)
		return 0;
	if (v > 255)
		return 255;
	return (uint8_t)v;
}

/* BT.709 limited-range RGB -> YCbCr. */
static void rgb_to_yuv(const struct rgb *c, uint8_t *y, uint8_t *u, uint8_t *v)
{
	int r = c->r, g = c->g, b = c->b;

	*y = clamp_u8(((47 * r + 157 * g + 16 * b + 128) >> 8) + 16);
	*u = clamp_u8(((-26 * r - 87 * g + 112 * b + 128) >> 8) + 128);
	*v = clamp_u8(((112 * r - 102 * g - 10 * b + 128) >> 8) + 128);
}

static struct rgb pixel_at(uint32_t x, uint32_t y, uint32_t width,
			   uint32_t height, uint32_t frame_index)
{
	uint32_t bar = (uint32_t)(((uint64_t)x * 8) / width);
	uint32_t box = height / 6;

	/* A white box marches left-to-right so consecutive frames differ. */
	if (box > 0) {
		uint32_t span = width > box ? width - box : 1;
		int64_t bx = (int64_t)((frame_index * 16u) % span);
		int64_t by = (int64_t)(height / 2) - (int64_t)(box / 2);

		if (x >= (uint32_t)bx && x < (uint32_t)bx + box &&
		    y >= (uint32_t)by && y < (uint32_t)by + box)
			return bars[7]; /* black box, visible on the white bar */
	}

	return bars[bar];
}

void mobile_test_pattern_nv12(uint8_t *y, size_t y_stride, uint8_t *uv,
			      size_t uv_stride, uint32_t width,
			      uint32_t height, uint32_t frame_index)
{
	uint32_t x, row;

	if (!y || !uv || width == 0 || height == 0)
		return;

	for (row = 0; row < height; row++) {
		uint8_t *dst = y + (size_t)row * y_stride;

		for (x = 0; x < width; x++) {
			struct rgb c =
				pixel_at(x, row, width, height, frame_index);
			uint8_t u, v;
			rgb_to_yuv(&c, &dst[x], &u, &v);
		}
	}

	for (row = 0; row < height / 2; row++) {
		uint8_t *dst = uv + (size_t)row * uv_stride;

		for (x = 0; x < width / 2; x++) {
			struct rgb c = pixel_at(x * 2, row * 2, width, height,
						frame_index);
			uint8_t yy, u, v;
			rgb_to_yuv(&c, &yy, &u, &v);
			dst[x * 2] = u;
			dst[x * 2 + 1] = v;
		}
	}
}

uint32_t mobile_test_pattern_hash(const uint8_t *data, size_t size)
{
	uint32_t h = 2166136261u;
	size_t i;

	if (!data)
		return h;

	for (i = 0; i < size; i++) {
		h ^= data[i];
		h *= 16777619u;
	}
	return h;
}
