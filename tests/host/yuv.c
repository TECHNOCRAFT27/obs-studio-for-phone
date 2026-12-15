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

/* Scalar reference for the semi-planar (U == V) case: the pre-O1 per-sample
 * loop, written out independently so a fast-path bug cannot hide behind
 * shared code. Y is pixel_stride 1 in every case below. */
static void scalar_ref_semiplanar(uint8_t *dst, size_t dst_stride,
				  const uint8_t *y, size_t y_stride,
				  const uint8_t *uv, size_t uv_stride,
				  size_t uv_pixel_stride, uint32_t w,
				  uint32_t h)
{
	uint32_t row, x;

	for (row = 0; row < h; row++)
		memcpy(dst + (size_t)row * dst_stride,
		       y + (size_t)row * y_stride, w);
	for (row = 0; row < h / 2; row++) {
		const uint8_t *us = uv + (size_t)row * uv_stride;
		uint8_t *out = dst + (size_t)(h + row) * dst_stride;

		for (x = 0; x < w / 2; x++) {
			size_t sx = (size_t)x * uv_pixel_stride;

			out[x * 2] = us[sx];
			out[x * 2 + 1] = us[sx + 1];
		}
	}
}

/* O1: the semi-planar memcpy fast path must be byte-identical to the scalar
 * loop for every layout — padded rows, tight rows, odd width (only w/2
 * chroma pairs exist), and pixel_stride != 2, where the fast path must NOT
 * trigger and the scalar gather decides. Whole-buffer memcmp also proves
 * row padding in dst stays untouched (both buffers start as 0xAA). */
static void test_semiplanar_matches_scalar(void)
{
	static const struct {
		uint32_t w, h;
		size_t y_stride, uv_stride, dst_stride, uv_pixel_stride;
	} cases[] = {
		{8, 4, 11, 14, 13, 2},  /* padded rows (the HAL-usual case) */
		{16, 6, 16, 16, 16, 2}, /* fully tight */
		{7, 4, 10, 15, 9, 2},   /* odd width: floor(w/2) pairs */
		{8, 4, 11, 20, 13, 4},  /* stride 4: scalar fallback, no memcpy */
	};
	size_t c;

	for (c = 0; c < sizeof(cases) / sizeof(cases[0]); c++) {
		uint32_t w = cases[c].w, h = cases[c].h;
		size_t y_stride = cases[c].y_stride;
		size_t uv_stride = cases[c].uv_stride;
		size_t dst_stride = cases[c].dst_stride;
		size_t dst_size = dst_stride * (h + h / 2);
		uint8_t *y = malloc(y_stride * h);
		uint8_t *uv = malloc(uv_stride * (h / 2));
		uint8_t *dst_fast = malloc(dst_size);
		uint8_t *dst_ref = malloc(dst_size);
		size_t i;

		CHECK(y && uv && dst_fast && dst_ref,
		      "semiplanar-scalar buffers allocated");
		if (!y || !uv || !dst_fast || !dst_ref) {
			free(y);
			free(uv);
			free(dst_fast);
			free(dst_ref);
			continue;
		}
		/* Distinct deterministic junk everywhere (incl. padding), so
		 * reading pad bytes or writing past a row cannot pass. */
		for (i = 0; i < y_stride * h; i++)
			y[i] = (uint8_t)(i * 37 + 11);
		for (i = 0; i < uv_stride * (h / 2); i++)
			uv[i] = (uint8_t)(i * 53 + 7);
		memset(dst_fast, 0xAA, dst_size);
		memset(dst_ref, 0xAA, dst_size);

		mobile_yuv420_to_nv12(dst_fast, dst_stride, y, y_stride, 1, uv,
				      uv_stride, cases[c].uv_pixel_stride, uv,
				      uv_stride, cases[c].uv_pixel_stride, w,
				      h);
		scalar_ref_semiplanar(dst_ref, dst_stride, y, y_stride, uv,
				      uv_stride, cases[c].uv_pixel_stride, w,
				      h);

		CHECK(memcmp(dst_fast, dst_ref, dst_size) == 0,
		      "semiplanar fast path == scalar reference");

		free(y);
		free(uv);
		free(dst_fast);
		free(dst_ref);
	}
}

/* NV12 rotation: luma values encode (y, x) so a wrong mapping shows up as a
 * wrong byte; UV pairs encode their chroma coordinates the same way. */
static void check_rotate(uint32_t angle)
{
	uint32_t w = 4, h = 6;

	angle %= 360;
	uint32_t out_w = (angle == 90 || angle == 270) ? h : w;
	uint32_t out_h = (angle == 90 || angle == 270) ? w : h;
	uint8_t src[64 * 2], dst[64 * 2];
	uint32_t x, y;

	memset(src, 0, sizeof(src));
	memset(dst, 0xAA, sizeof(dst));

	for (y = 0; y < h; y++)
		for (x = 0; x < w; x++)
			src[y * w + x] = (uint8_t)(y * 16 + x);
	for (y = 0; y < h / 2; y++)
		for (x = 0; x < w / 2; x++) {
			src[(h + y) * w + x * 2] = (uint8_t)(100 + y * 16 + x);
			src[(h + y) * w + x * 2 + 1] =
				(uint8_t)(200 + y * 16 + x);
		}

	mobile_nv12_rotate(dst, out_w, src, w, w, h, angle);

	for (y = 0; y < h; y++) {
		for (x = 0; x < w; x++) {
			uint32_t dx, dy;
			uint8_t want = (uint8_t)(y * 16 + x);

			switch (angle) {
			case 90:
				dx = h - 1 - y;
				dy = x;
				break;
			case 180:
				dx = w - 1 - x;
				dy = h - 1 - y;
				break;
			case 270:
				dx = y;
				dy = w - 1 - x;
				break;
			default:
				dx = x;
				dy = y;
				break;
			}
			CHECK(dst[dy * out_w + dx] == want, "rotate luma");
		}
	}

	for (y = 0; y < h / 2; y++) {
		for (x = 0; x < w / 2; x++) {
			uint32_t cw = w / 2, ch = h / 2;
			uint32_t dx, dy;
			uint8_t *pair;

			switch (angle) {
			case 90:
				dx = ch - 1 - y;
				dy = x;
				break;
			case 180:
				dx = cw - 1 - x;
				dy = ch - 1 - y;
				break;
			case 270:
				dx = y;
				dy = cw - 1 - x;
				break;
			default:
				dx = x;
				dy = y;
				break;
			}
			pair = dst + (out_h + dy) * out_w + dx * 2;
			CHECK(pair[0] == (uint8_t)(100 + y * 16 + x),
			      "rotate U");
			CHECK(pair[1] == (uint8_t)(200 + y * 16 + x),
			      "rotate V");
		}
	}
}

int main(void)
{
	test_interleaved();
	test_planar();
	test_semiplanar_matches_scalar();
	check_rotate(0);
	check_rotate(90);
	check_rotate(180);
	check_rotate(270);
	check_rotate(450); /* wraps to 90 */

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
