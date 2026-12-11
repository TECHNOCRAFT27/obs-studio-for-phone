/*
 * Phase 2 milestone 3: the OBS conversion effect renders an NV12 frame.
 *
 * This is the first milestone that draws a real video frame the way libobs
 * does it, not with a hand-rolled renderer:
 *
 *   1. mobile_test_pattern_nv12() fills the Y and interleaved UV planes of a
 *      640x360 BT.709 limited-range frame.
 *   2. The planes are uploaded as GS_R8 (luma) and GS_R8G8 (chroma) textures.
 *   3. format_conversion.effect's NV12_Reverse technique is compiled by the
 *      GLES shader backend and drawn with gs_draw(GS_TRIS, 0, 3). Its vertex
 *      shader builds the fullscreen triangle from VERTEXID, which is exactly
 *      what obs-source.c does when it renders an async NV12 source.
 *   4. The result is staged and read back, then checked against the pattern:
 *      the eight bars and the black box that moves between frames.
 *
 * Pixel assertions cover the whole path: texture format handling, the effect
 * parser/emitter, uniform upload, the colour matrix, two-sampler binding and
 * the draw itself. A wrong UV plane, swapped channels or a missing matrix
 * uniform cannot pass.
 */

#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include <graphics/graphics.h>
#include <graphics/vec4.h>
#include <media-io/video-io.h>
#include <util/bmem.h>

#include "test-pattern.h"

#define FRAME_WIDTH 640
#define FRAME_HEIGHT 360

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
			uint32_t y, int r, int g, int b, const char *what)
{
	const uint8_t *p = rgba + (size_t)y * linesize + (size_t)x * 4;
	int dr = (int)p[0] - r, dg = (int)p[1] - g, db = (int)p[2] - b;

	if (dr < -4 || dr > 4 || dg < -4 || dg > 4 || db < -4 || db > 4) {
		fprintf(stderr,
			"FAIL: %s at (%u,%u) is rgb(%u,%u,%u), "
			"expected ~rgb(%d,%d,%d)\n",
			what, x, y, p[0], p[1], p[2], r, g, b);
		failures++;
	}
}

/* The eight SMPTE bars exactly as test-pattern.c defines them: limited-range
 * values (16..235), which the BT.709 limited-range matrix decodes back to. */
static const int BARS[8][3] = {
	{235, 235, 235}, /* white   */
	{235, 235, 16},  /* yellow  */
	{16, 235, 235},  /* cyan    */
	{16, 235, 16},   /* green   */
	{235, 16, 235},  /* magenta */
	{235, 16, 16},   /* red     */
	{16, 16, 235},   /* blue    */
	{16, 16, 16},    /* black   */
};

#define LIM_WHITE 235, 235, 235
#define LIM_BLACK 16, 16, 16

static gs_eparam_t *param(gs_effect_t *effect, const char *name)
{
	gs_eparam_t *p = gs_effect_get_param_by_name(effect, name);

	if (!p) {
		fprintf(stderr, "FAIL: effect has no param '%s'\n", name);
		failures++;
	}
	return p;
}

static bool draw_nv12(gs_effect_t *effect, gs_texture_t *target,
		      gs_texture_t *luma, gs_texture_t *chroma)
{
	gs_technique_t *tech = gs_effect_get_technique(effect, "NV12_Reverse");
	float matrix[16], range_min[3], range_max[3];
	struct vec4 vec0, vec1, vec2;
	struct vec4 black;
	bool began = false;

	CHECK(tech != NULL, "technique NV12_Reverse found");
	if (!tech)
		return false;

	if (!video_format_get_parameters(VIDEO_CS_709, VIDEO_RANGE_PARTIAL,
					 matrix, range_min, range_max)) {
		fprintf(stderr, "FAIL: video_format_get_parameters\n");
		failures++;
		return false;
	}

	vec4_set(&vec0, matrix[0], matrix[1], matrix[2], matrix[3]);
	vec4_set(&vec1, matrix[4], matrix[5], matrix[6], matrix[7]);
	vec4_set(&vec2, matrix[8], matrix[9], matrix[10], matrix[11]);

	gs_set_render_target(target, NULL);
	vec4_set(&black, 0.0f, 0.0f, 0.0f, 1.0f);
	gs_clear(GS_CLEAR_COLOR, &black, 1.0f, 0);

	gs_effect_set_texture(param(effect, "image"), luma);
	gs_effect_set_texture(param(effect, "image1"), chroma);
	gs_effect_set_float(param(effect, "width"), (float)FRAME_WIDTH);
	gs_effect_set_float(param(effect, "height"), (float)FRAME_HEIGHT);
	gs_effect_set_float(param(effect, "width_d2"), FRAME_WIDTH * 0.5f);
	gs_effect_set_float(param(effect, "height_d2"), FRAME_HEIGHT * 0.5f);
	gs_effect_set_float(param(effect, "width_x2_i"), 0.5f / FRAME_WIDTH);
	gs_effect_set_float(param(effect, "height_x2_i"), 0.5f / FRAME_HEIGHT);
	gs_effect_set_vec4(param(effect, "color_vec0"), &vec0);
	gs_effect_set_vec4(param(effect, "color_vec1"), &vec1);
	gs_effect_set_vec4(param(effect, "color_vec2"), &vec2);
	gs_effect_set_val(param(effect, "color_range_min"), range_min,
			  sizeof(range_min));
	gs_effect_set_val(param(effect, "color_range_max"), range_max,
			  sizeof(range_max));

	/* Mirrors obs-source.c's update_async_texrender. */
	gs_enable_blending(false);
	gs_load_vertexbuffer(NULL);
	gs_load_indexbuffer(NULL);

	if (gs_technique_begin(tech) > 0) {
		if (gs_technique_begin_pass(tech, 0)) {
			gs_draw(GS_TRIS, 0, 3);
			gs_technique_end_pass(tech);
			began = true;
		}
		gs_technique_end(tech);
	}
	gs_enable_blending(true);

	CHECK(began, "NV12_Reverse draw pass ran");
	return began;
}

static void check_bars(const uint8_t *rgba, uint32_t linesize,
		       const char *frame_name)
{
	for (uint32_t bar = 0; bar < 8; bar++) {
		uint32_t x = (uint32_t)((bar + 0.5) * FRAME_WIDTH / 8.0);
		char what[96];

		snprintf(what, sizeof(what), "%s bar %u (top)", frame_name, bar);
		check_pixel(rgba, linesize, x, FRAME_HEIGHT / 10, BARS[bar][0],
			    BARS[bar][1], BARS[bar][2], what);
		snprintf(what, sizeof(what), "%s bar %u (bottom)", frame_name,
			 bar);
		check_pixel(rgba, linesize, x, FRAME_HEIGHT * 9 / 10,
			    BARS[bar][0], BARS[bar][1], BARS[bar][2], what);
	}
}

static const uint8_t *render_and_map(gs_effect_t *effect,
				     gs_texture_t *target,
				     gs_stagesurf_t *stage, uint32_t frame,
				     uint32_t *linesize)
{
	uint8_t *luma_data = bzalloc((size_t)FRAME_WIDTH * FRAME_HEIGHT);
	uint8_t *chroma_data =
		bzalloc((size_t)FRAME_WIDTH * FRAME_HEIGHT / 2);
	gs_texture_t *luma = NULL;
	gs_texture_t *chroma = NULL;
	const uint8_t *planes[1];
	uint8_t *mapped = NULL;

	mobile_test_pattern_nv12(luma_data, FRAME_WIDTH, chroma_data,
				 FRAME_WIDTH, FRAME_WIDTH, FRAME_HEIGHT, frame);

	planes[0] = luma_data;
	luma = gs_texture_create(FRAME_WIDTH, FRAME_HEIGHT, GS_R8, 1, planes, 0);
	planes[0] = chroma_data;
	chroma = gs_texture_create(FRAME_WIDTH / 2, FRAME_HEIGHT / 2, GS_R8G8, 1,
				   planes, 0);

	CHECK(luma != NULL, "GS_R8 luma texture created");
	CHECK(chroma != NULL, "GS_R8G8 chroma texture created");

	if (luma && chroma && draw_nv12(effect, target, luma, chroma)) {
		gs_flush();
		gs_stage_texture(stage, target);
		if (!gs_stagesurface_map(stage, &mapped, linesize))
			mapped = NULL;
	}

	if (luma)
		gs_texture_destroy(luma);
	if (chroma)
		gs_texture_destroy(chroma);
	bfree(luma_data);
	bfree(chroma_data);

	return mapped;
}

int main(int argc, char **argv)
{
	graphics_t *graphics = NULL;
	gs_texture_t *target = NULL;
	gs_stagesurf_t *stage = NULL;
	gs_effect_t *effect = NULL;
	char path[4096];
	char *error_string = NULL;
	int err;

	if (argc < 3) {
		fprintf(stderr,
			"usage: %s <path-to-libobs-gles.so> <obs-data-dir>\n",
			argv[0]);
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

	snprintf(path, sizeof(path), "%s/format_conversion.effect", argv[2]);
	effect = gs_effect_create_from_file(path, &error_string);
	if (!effect) {
		fprintf(stderr, "FAIL: format_conversion.effect: %s\n",
			error_string ? error_string : "(no error string)");
		failures++;
		goto done;
	}
	CHECK(true, "format_conversion.effect created");

	target = gs_texture_create(FRAME_WIDTH, FRAME_HEIGHT, GS_RGBA, 1, NULL,
				   GS_RENDER_TARGET);
	CHECK(target != NULL, "render target created");
	stage = gs_stagesurface_create(FRAME_WIDTH, FRAME_HEIGHT, GS_RGBA);
	CHECK(stage != NULL, "stage surface created");
	if (!target || !stage)
		goto done;

	for (uint32_t frame = 0; frame < 2; frame++) {
		uint32_t linesize = 0;
		const uint8_t *rgba =
			render_and_map(effect, target, stage, frame, &linesize);
		char name[32];

		snprintf(name, sizeof(name), "frame %u", frame);
		CHECK(rgba != NULL, "frame staged and mapped");
		if (!rgba)
			continue;

		check_bars(rgba, linesize, name);

		/* The box is drawn at the vertical centre and marches right by
		 * 16 pixels per frame. It is black on the white first bar. */
		if (frame == 0) {
			check_pixel(rgba, linesize, 30, FRAME_HEIGHT / 2,
				    LIM_BLACK, "frame 0 box at x=30");
			check_pixel(rgba, linesize, 70, FRAME_HEIGHT / 2,
				    LIM_WHITE, "frame 0 white right of box");
		} else {
			check_pixel(rgba, linesize, 8, FRAME_HEIGHT / 2,
				    LIM_WHITE, "frame 1 white left of box");
			check_pixel(rgba, linesize, 40, FRAME_HEIGHT / 2,
				    LIM_BLACK, "frame 1 box at x=40");
		}
		/* Above the box the white bar is untouched in both frames. */
		check_pixel(rgba, linesize, 30, FRAME_HEIGHT / 8, LIM_WHITE,
			    "white above the box");

		gs_stagesurface_unmap(stage);
	}

done:
	if (effect)
		gs_effect_destroy(effect);
	if (stage)
		gs_stagesurface_destroy(stage);
	if (target)
		gs_texture_destroy(target);
	if (error_string)
		bfree(error_string);

	gs_leave_context();
	gs_destroy(graphics);

	if (failures) {
		fprintf(stderr, "%d check(s) failed\n", failures);
		return 1;
	}

	printf("libobs-gles: NV12 pattern through format_conversion.effect OK\n");
	return 0;
}
