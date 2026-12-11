#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "egl-context.h"
#include "gles-renderer.h"
#include "test-pattern.h"

static int failures;

#define CHECK(cond, msg)                                                       \
	do {                                                                   \
		if (!(cond)) {                                                 \
			fprintf(stderr, "FAIL: %s (%s:%d)\n", msg, __FILE__,     \
				__LINE__);                                      \
			failures++;                                            \
		}                                                              \
	} while (0)

/*
 * Frame 0 of the 640x360 BT.709 limited pattern, as measured on the
 * development host (AMD radeonsi, Mesa 26.3.1). It is NOT asserted: the last
 * stage is a GPU YUV->RGB conversion and 8-bit quantization, and llvmpipe in
 * CI rounds it differently (0x84450325). The hash is printed so drift on a
 * given machine is still visible, while the assertions below test properties
 * every conformant GLES implementation must reproduce.
 */
#define HOST_REFERENCE_HASH 0x53314465u

struct rgb8 {
	int r, g, b;
};

/* RGBA readback is bottom-up; the pattern is vertically uniform outside the
 * marching box, which lives in the middle third. Sample the upper quarter. */
static struct rgb8 sample(const uint8_t *rgba, uint32_t width, uint32_t bar)
{
	uint32_t x = (width * (2 * bar + 1)) / 16;
	uint32_t y = 90;
	const uint8_t *p = rgba + ((size_t)y * width + x) * 4;
	struct rgb8 c = {p[0], p[1], p[2]};

	return c;
}

static void check_bar(const uint8_t *rgba, uint32_t width, uint32_t bar,
		      const char *name, int r_lo, int r_hi, int g_lo, int g_hi,
		      int b_lo, int b_hi)
{
	struct rgb8 c = sample(rgba, width, bar);

	if (c.r < r_lo || c.r > r_hi || c.g < g_lo || c.g > g_hi ||
	    c.b < b_lo || c.b > b_hi) {
		fprintf(stderr,
			"FAIL: bar %u (%s) is rgb(%d,%d,%d), expected "
			"r[%d..%d] g[%d..%d] b[%d..%d]\n",
			bar, name, c.r, c.g, c.b, r_lo, r_hi, g_lo, g_hi,
			b_lo, b_hi);
		failures++;
	}
}

int main(void)
{
	struct mobile_egl_desc egl_desc;
	struct mobile_renderer_desc r_desc;
	mobile_egl_t *egl = NULL;
	mobile_renderer_t *renderer = NULL;
	uint32_t width = 640, height = 360;
	size_t y_stride = width + 32;
	size_t uv_stride = (width / 2 + 16) * 2;
	uint8_t *y = NULL, *uv = NULL, *rgba = NULL;
	uint32_t h709, h601, hfull, hframe1;
	int rc;

	memset(&egl_desc, 0, sizeof(egl_desc));
	egl_desc.width = width;
	egl_desc.height = height;
	egl_desc.offscreen = true;
	egl_desc.quiet = true;

	rc = mobile_egl_create(&egl_desc, &egl);
	if (rc == MOBILE_EGL_UNAVAILABLE) {
		fprintf(stderr, "skip: no EGL display\n");
		return 77;
	}
	CHECK(rc == MOBILE_EGL_OK, "EGL context created");
	if (rc != MOBILE_EGL_OK)
		return 1;

	memset(&r_desc, 0, sizeof(r_desc));
	r_desc.width = width;
	r_desc.height = height;
	r_desc.color_space = MOBILE_CS_709_LIMITED;

	CHECK(mobile_renderer_create(&r_desc, &renderer), "renderer created");
	if (!renderer)
		goto done;

	y = malloc(y_stride * height);
	uv = malloc(uv_stride * (height / 2));
	rgba = malloc((size_t)width * height * 4);
	CHECK(y && uv && rgba, "frame buffers allocated");
	if (!y || !uv || !rgba)
		goto done;

	mobile_test_pattern_nv12(y, y_stride, uv, uv_stride, width, height, 0);
	CHECK(mobile_renderer_upload_nv12(renderer, y, y_stride, uv, uv_stride,
					  width, height),
	      "NV12 upload");
	CHECK(mobile_renderer_present_offscreen(renderer), "offscreen present");
	CHECK(mobile_renderer_read_rgba(renderer, rgba), "read RGBA");

	h709 = mobile_renderer_hash(renderer);
	printf("709 limited hash 0x%08x (host reference 0x%08x)\n", h709,
	       HOST_REFERENCE_HASH);

	/*
	 * Eight bars, in order: white, yellow, cyan, green, magenta, red, blue,
	 * black. Checking each channel triplet proves the YUV->RGB matrix, the
	 * limited-range expansion and the U/V order at once; a red/blue swap
	 * would fail the yellow and blue bars.
	 */
	check_bar(rgba, width, 0, "white", 220, 255, 220, 255, 220, 255);
	check_bar(rgba, width, 1, "yellow", 200, 255, 200, 255, 0, 44);
	check_bar(rgba, width, 2, "cyan", 0, 44, 200, 255, 200, 255);
	check_bar(rgba, width, 3, "green", 0, 44, 200, 255, 0, 44);
	check_bar(rgba, width, 4, "magenta", 200, 255, 0, 44, 200, 255);
	check_bar(rgba, width, 5, "red", 200, 255, 0, 44, 0, 44);
	check_bar(rgba, width, 6, "blue", 0, 44, 0, 44, 200, 255);
	check_bar(rgba, width, 7, "black", 0, 40, 0, 40, 0, 40);

	/* BT.601 and full range must actually change the output pixels. */
	CHECK(mobile_renderer_set_color_space(renderer, MOBILE_CS_601_LIMITED),
	      "switch to BT.601");
	CHECK(mobile_renderer_present_offscreen(renderer), "601 present");
	h601 = mobile_renderer_hash(renderer);
	CHECK(h601 != h709, "BT.601 differs from BT.709");

	CHECK(mobile_renderer_set_color_space(renderer, MOBILE_CS_709_FULL),
	      "switch to full range");
	CHECK(mobile_renderer_present_offscreen(renderer), "full present");
	hfull = mobile_renderer_hash(renderer);
	CHECK(hfull != h709, "full range differs from limited");
	CHECK(hfull != h601, "full range differs from BT.601");

	/* The marching box must move the pixels between consecutive frames. */
	CHECK(mobile_renderer_set_color_space(renderer, MOBILE_CS_709_LIMITED),
	      "back to BT.709 limited");
	mobile_test_pattern_nv12(y, y_stride, uv, uv_stride, width, height, 1);
	CHECK(mobile_renderer_upload_nv12(renderer, y, y_stride, uv, uv_stride,
					  width, height),
	      "upload frame 1");
	CHECK(mobile_renderer_present_offscreen(renderer), "present frame 1");
	hframe1 = mobile_renderer_hash(renderer);
	CHECK(hframe1 != h709, "frame 1 differs from frame 0");

	/* Reconfiguring the renderer must preserve drawing. */
	CHECK(mobile_renderer_resize(renderer, 320, 180), "resize to 320x180");
	{
		size_t ys = 320 + 8;
		size_t uvs = (320 / 2 + 4) * 2;
		uint8_t *y2 = malloc(ys * 180);
		uint8_t *uv2 = malloc(uvs * 90);

		CHECK(y2 && uv2, "small buffers allocated");
		if (y2 && uv2) {
			mobile_test_pattern_nv12(y2, ys, uv2, uvs, 320, 180, 0);
			CHECK(mobile_renderer_upload_nv12(
			      renderer, y2, ys, uv2, uvs, 320, 180),
			      "upload after resize");
			CHECK(mobile_renderer_present_offscreen(renderer),
			      "present after resize");
			CHECK(mobile_renderer_hash(renderer) != 0,
			      "non-empty frame after resize");
		}
		free(y2);
		free(uv2);
	}

done:
	free(y);
	free(uv);
	free(rgba);
	mobile_renderer_destroy(renderer);
	mobile_egl_destroy(egl);

	if (failures) {
		fprintf(stderr, "%d renderer check(s) failed\n", failures);
		return 1;
	}
	printf("renderer_golden: ok\n");
	return 0;
}
