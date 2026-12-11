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

/* Golden from Phase 0: 640x360, BT.709 limited, padded strides. */
#define GOLDEN_640_360 0x53314465u

int main(void)
{
	struct mobile_egl_desc egl_desc;
	struct mobile_renderer_desc r_desc;
	mobile_egl_t *egl = NULL;
	mobile_renderer_t *renderer = NULL;
	uint32_t width = 640, height = 360;
	size_t y_stride = width + 32;
	size_t uv_stride = (width / 2 + 16) * 2;
	uint8_t *y = NULL, *uv = NULL;
	uint32_t h709, h601, hfull;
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
	CHECK(y && uv, "pattern buffers allocated");
	if (!y || !uv)
		goto done;

	mobile_test_pattern_nv12(y, y_stride, uv, uv_stride, width, height, 0);
	CHECK(mobile_renderer_upload_nv12(renderer, y, y_stride, uv, uv_stride,
					 width, height),
	      "NV12 upload");
	CHECK(mobile_renderer_present_offscreen(renderer), "offscreen present");

	h709 = mobile_renderer_hash(renderer);
	printf("709 limited hash 0x%08x (golden 0x%08x)\n", h709,
	       GOLDEN_640_360);
	CHECK(h709 == GOLDEN_640_360, "BT.709 limited matches Phase 0 golden");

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
	mobile_renderer_destroy(renderer);
	mobile_egl_destroy(egl);

	if (failures) {
		fprintf(stderr, "%d renderer check(s) failed\n", failures);
		return 1;
	}
	printf("renderer_golden: ok\n");
	return 0;
}
