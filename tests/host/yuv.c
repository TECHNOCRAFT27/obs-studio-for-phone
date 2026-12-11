#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "yuv.h"

static int failures;

#define CHECK(cond, msg)                                                       \
	do {                                                                   \
		if (!(cond)) {                                                 \
			fprintf(stderr, "FAIL: %s (%s:%d)\n", msg, __FILE__,     \
				__LINE__);                                      \
			failures++;                                            \
		}                                                              \
	} while (0)

/* Camera2's usual layout: Y pixel stride 1, UV interleaved (U == V buffer,
 * pixel stride 2), both rows padded. */
static void test_interleaved(void)
{
	uint32_t w = 8, h = 4;
	size_t y_stride = w + 3;
	size_t uv_stride = w + 6;
	size_t dst_stride = w + 5;
	size_t dst_size = dst_stride * (h + h / 2);
	uint8_t *y = malloc(y_stride * h);
	uint8_t *uv = malloc(uv_stride * (h / 2));
	uint8_t *dst = malloc(dst_size);
	uint32_t row, t;

	CHECK(y && uv && dst, "interleaved buffers allocated");
	if (!y || !uv || !dst)
		goto out;

	memset(y, 0xCC, y_stride * h);
	memset(uv, 0xEE, uv_stride * (h / 2));
	for (row = 0; row < h; row++)
		for (t = 0; t < w; t++)
			y[row * y_stride + t] = (uint8_t)(row * 16 + t);
	for (row = 0; row < h / 2; row++) {
		for (t = 0; t < w / 2; t++) {
			uv[row * uv_stride + t * 2] =
				(uint8_t)(100 + row * 10 + t);
			uv[row * uv_stride + t * 2 + 1] =
				(uint8_t)(200 - row * 10 - t);
		}
	}
	memset(dst, 0xAA, dst_size);

	mobile_yuv420_to_nv12(dst, dst_stride, y, y_stride, 1, uv, uv_stride, 2,
			      uv, uv_stride, 2, w, h);

	for (row = 0; row < h; row++) {
		for (t = 0; t < w; t++) {
			if (dst[row * dst_stride + t] !=
			    (uint8_t)(row * 16 + t)) {
				fprintf(stderr, "interleaved: bad Y at %u,%u\n",
					t, row);
				failures++;
				goto out;
			}
		}
		for (t = w; t < dst_stride; t++) {
			if (dst[row * dst_stride + t] != 0xAA) {
				fprintf(stderr,
					"interleaved: Y row padding touched\n");
				failures++;
				goto out;
			}
		}
	}
	for (row = 0; row < h / 2; row++) {
		size_t base = (h + row) * dst_stride;

		for (t = 0; t < w / 2; t++) {
			CHECK(dst[base + t * 2] ==
				      (uint8_t)(100 + row * 10 + t),
			      "interleaved U sample");
			CHECK(dst[base + t * 2 + 1] ==
				      (uint8_t)(200 - row * 10 - t),
			      "interleaved V sample");
		}
		for (t = w; t < dst_stride; t++) {
			if (dst[base + t] != 0xAA) {
				fprintf(stderr,
					"interleaved: UV row padding touched\n");
				failures++;
				goto out;
			}
		}
	}

out:
	free(y);
	free(uv);
	free(dst);
}

/* I420: three separate planar buffers, pixel stride 1, padded rows. */
static void test_planar(void)
{
	uint32_t w = 6, h = 4;
	size_t y_stride = w + 2;
	size_t u_stride = w / 2 + 2;
	size_t v_stride = w / 2 + 3;
	size_t dst_stride = w;
	uint8_t *y = malloc(y_stride * h);
	uint8_t *u = malloc(u_stride * (h / 2));
	uint8_t *v = malloc(v_stride * (h / 2));
	uint8_t *dst = malloc(dst_stride * (h + h / 2));
	uint32_t row, t;

	CHECK(y && u && v && dst, "planar buffers allocated");
	if (!y || !u || !v || !dst)
		goto out;

	memset(y, 0xCC, y_stride * h);
	memset(u, 0xEE, u_stride * (h / 2));
	memset(v, 0xDD, v_stride * (h / 2));
	for (row = 0; row < h; row++)
		for (t = 0; t < w; t++)
			y[row * y_stride + t] = (uint8_t)(row + t);
	for (row = 0; row < h / 2; row++) {
		for (t = 0; t < w / 2; t++) {
			u[row * u_stride + t] = (uint8_t)(10 + row + t);
			v[row * v_stride + t] = (uint8_t)(90 - row - t);
		}
	}
	memset(dst, 0xAA, dst_stride * h);

	mobile_yuv420_to_nv12(dst, dst_stride, y, y_stride, 1, u, u_stride, 1,
			      v, v_stride, 1, w, h);

	for (row = 0; row < h; row++)
		for (t = 0; t < w; t++)
			CHECK(dst[row * dst_stride + t] == (uint8_t)(row + t),
			      "planar Y sample");
	for (row = 0; row < h / 2; row++) {
		size_t base = (h + row) * dst_stride;

		for (t = 0; t < w / 2; t++) {
			CHECK(dst[base + t * 2] == (uint8_t)(10 + row + t),
			      "planar U sample");
			CHECK(dst[base + t * 2 + 1] == (uint8_t)(90 - row - t),
			      "planar V sample");
		}
	}

out:
	free(y);
	free(u);
	free(v);
	free(dst);
}

int main(void)
{
	test_interleaved();
	test_planar();

	/* Defensive: no NULL dereference. */
	mobile_yuv420_to_nv12(NULL, 0, NULL, 0, 0, NULL, 0, 0, NULL, 0, 0, 0,
			      0);

	if (failures) {
		fprintf(stderr, "%d yuv check(s) failed\n", failures);
		return 1;
	}
	printf("yuv_convert: ok\n");
	return 0;
}
