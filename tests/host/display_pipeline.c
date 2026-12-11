#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "mobile-display.h"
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

int main(void)
{
	struct mobile_display_desc desc;
	struct mobile_display *display = NULL;
	uint32_t w = 320, h = 180;
	size_t ys = w + 32, uvs = (w / 2 + 16) * 2;
	uint8_t *y = NULL, *uv = NULL;
	uint32_t first, second, resized;
	int rc;

	memset(&desc, 0, sizeof(desc));
	desc.width = w;
	desc.height = h;
	desc.offscreen = true;
	desc.quiet = true;
	desc.color_space = MOBILE_CS_709_LIMITED;

	/*
	 * A zero-size surface is what a SurfaceView reports before layout. It must
	 * fail cleanly and leave a reason behind, instead of crashing or failing
	 * silently forever.
	 */
	{
		struct mobile_display_desc bad;
		struct mobile_display *none = NULL;

		memset(&bad, 0, sizeof(bad));
		bad.offscreen = true;
		bad.quiet = true;
		CHECK(mobile_display_create(&bad, &none) == MOBILE_EGL_ERROR,
		      "zero-size display rejected");
		CHECK(none == NULL, "zero-size display leaves no handle");
		CHECK(mobile_egl_last_error()[0] != '\0',
		      "zero-size display explains itself");
	}

	rc = mobile_display_create(&desc, &display);
	if (rc == MOBILE_EGL_UNAVAILABLE) {
		fprintf(stderr, "skip: no EGL display\n");
		return 77;
	}
	CHECK(rc == MOBILE_EGL_OK, "display created");
	if (rc != MOBILE_EGL_OK)
		return 1;

	CHECK(!mobile_display_has_window(display), "offscreen display has no window");

	y = malloc(ys * h);
	uv = malloc(uvs * (h / 2));
	CHECK(y && uv, "buffers allocated");
	if (!y || !uv)
		goto done;

	mobile_test_pattern_nv12(y, ys, uv, uvs, w, h, 0);
	CHECK(mobile_display_submit_nv12(display, y, ys, uv, uvs, w, h),
	      "submit frame 0");
	CHECK(mobile_display_present(display), "present frame 0");
	first = mobile_display_hash(display);
	CHECK(first != 0, "frame 0 hash");

	mobile_test_pattern_nv12(y, ys, uv, uvs, w, h, 1);
	CHECK(mobile_display_submit_nv12(display, y, ys, uv, uvs, w, h),
	      "submit frame 1");
	CHECK(mobile_display_present(display), "present frame 1");
	second = mobile_display_hash(display);
	CHECK(second != first, "consecutive frames differ (marching box)");

	/* A geometry change from the platform must resize both EGL and GL. */
	CHECK(mobile_display_resize(display, 160, 90), "resize display");
	{
		size_t ys2 = 160 + 8, uvs2 = (160 / 2 + 4) * 2;
		uint8_t *y2 = malloc(ys2 * 90);
		uint8_t *uv2 = malloc(uvs2 * 45);

		CHECK(y2 && uv2, "resized buffers allocated");
		if (y2 && uv2) {
			mobile_test_pattern_nv12(y2, ys2, uv2, uvs2, 160, 90, 0);
			CHECK(mobile_display_submit_nv12(display, y2, ys2, uv2,
							 uvs2, 160, 90),
			      "submit after resize");
			CHECK(mobile_display_present(display),
			      "present after resize");
			resized = mobile_display_hash(display);
			CHECK(resized != 0, "resized frame hash");
		}
		free(y2);
		free(uv2);
	}

	/* Submitting a different frame size must adapt the renderer. */
	{
		size_t ys3 = 96 + 8, uvs3 = (96 / 2 + 4) * 2;
		uint8_t *y3 = malloc(ys3 * 64);
		uint8_t *uv3 = malloc(uvs3 * 32);

		CHECK(y3 && uv3, "adaptive buffers allocated");
		if (y3 && uv3) {
			mobile_test_pattern_nv12(y3, ys3, uv3, uvs3, 96, 64, 2);
			CHECK(mobile_display_submit_nv12(display, y3, ys3, uv3,
							 uvs3, 96, 64),
			      "submit with new geometry");
			CHECK(mobile_display_present(display),
			      "present with new geometry");
			CHECK(mobile_display_hash(display) != 0,
			      "adaptive frame hash");
		}
		free(y3);
		free(uv3);
	}

done:
	free(y);
	free(uv);
	mobile_display_destroy(display);

	if (failures) {
		fprintf(stderr, "%d display check(s) failed\n", failures);
		return 1;
	}
	printf("display_pipeline: ok\n");
	return 0;
}
