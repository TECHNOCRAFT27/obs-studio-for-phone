/*
 * Loads libobs-gles through libobs itself and renders offscreen.
 *
 * This is the point of Phase 2 milestone 1: not "the backend compiles" but
 * "libobs can dlopen it, create a device, clear a render target and read the
 * pixels back". Everything here goes through the public gs_* API, exactly the
 * way a source, a scene or the recorder would drive it.
 *
 * The test asserts portable properties (the colour that was cleared), not an
 * exact GPU hash, so llvmpipe in CI and a real driver both pass.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <graphics/graphics.h>
#include <graphics/vec4.h>

static int failures;

#define CHECK(cond, msg)                                                       \
	do {                                                                   \
		if (!(cond)) {                                                 \
			fprintf(stderr, "FAIL: %s (%s:%d)\n", msg, __FILE__,     \
				__LINE__);                                     \
			failures++;                                            \
		}                                                              \
	} while (0)

static void check_pixel(const uint8_t *rgba, uint32_t linesize, uint32_t x,
			uint32_t y, int r, int g, int b, int a, const char *what)
{
	const uint8_t *p = rgba + (size_t)y * linesize + (size_t)x * 4;
	int dr = (int)p[0] - r, dg = (int)p[1] - g, db = (int)p[2] - b,
	    da = (int)p[3] - a;

	if (dr < -2 || dr > 2 || dg < -2 || dg > 2 || db < -2 || db > 2 ||
	    da < -2 || da > 2) {
		fprintf(stderr,
			"FAIL: %s at (%u,%u) is rgba(%u,%u,%u,%u), "
			"expected ~rgba(%d,%d,%d,%d)\n",
			what, x, y, p[0], p[1], p[2], p[3], r, g, b, a);
		failures++;
	}
}

int main(int argc, char **argv)
{
	graphics_t *graphics = NULL;
	gs_texture_t *target = NULL;
	gs_stagesurf_t *stage = NULL;
	uint8_t *data = NULL;
	uint32_t linesize = 0;
	struct vec4 color;
	int err;

	if (argc < 2) {
		fprintf(stderr, "usage: %s <path-to-libobs-gles.so>\n", argv[0]);
		return 77; /* skipped: backend not built */
	}

	err = gs_create(&graphics, argv[1], 0);
	if (err != GS_SUCCESS) {
		fprintf(stderr, "FAIL: gs_create(%s) returned %d\n", argv[1],
			err);
		return 1;
	}

	gs_enter_context(graphics);

	printf("device: %s\n", gs_get_device_name());
	printf("driver: %s\n", gs_get_driver_version());

	/* 64x64 RGBA render target, cleared to a known colour. */
	target = gs_texture_create(64, 64, GS_RGBA, 1, NULL, GS_RENDER_TARGET);
	CHECK(target != NULL, "render target texture created");
	if (!target)
		goto done;

	gs_set_render_target(target, NULL);

	vec4_set(&color, 0.25f, 0.5f, 0.75f, 1.0f);
	gs_clear(GS_CLEAR_COLOR, &color, 1.0f, 0);
	gs_flush();

	stage = gs_stagesurface_create(64, 64, GS_RGBA);
	CHECK(stage != NULL, "stage surface created");
	if (!stage)
		goto done;

	gs_stage_texture(stage, target);
	CHECK(gs_stagesurface_map(stage, &data, &linesize), "stage map");
	if (!data)
		goto done;

	/* 0.25/0.5/0.75 in 8-bit is 64/128/191 (round-to-nearest). */
	check_pixel(data, linesize, 0, 0, 64, 128, 191, 255, "clear colour");
	check_pixel(data, linesize, 63, 63, 64, 128, 191, 255,
		    "clear colour far corner");

	gs_stagesurface_unmap(stage);

	/* A second clear on the same target must replace the first, which is
	 * what catches a backend that silently renders to the window instead
	 * of the bound texture. */
	vec4_set(&color, 1.0f, 0.0f, 0.0f, 1.0f);
	gs_clear(GS_CLEAR_COLOR, &color, 1.0f, 0);
	gs_flush();
	gs_stage_texture(stage, target);
	if (gs_stagesurface_map(stage, &data, &linesize)) {
		check_pixel(data, linesize, 32, 32, 255, 0, 0, 255,
			    "second clear");
		gs_stagesurface_unmap(stage);
	} else {
		CHECK(false, "stage map after second clear");
	}

done:
	if (stage)
		gs_stagesurface_destroy(stage);
	if (target)
		gs_texture_destroy(target);

	gs_leave_context();
	gs_destroy(graphics);

	if (failures) {
		fprintf(stderr, "%d check(s) failed\n", failures);
		return 1;
	}

	printf("libobs-gles: offscreen render + readback OK\n");
	return 0;
}
