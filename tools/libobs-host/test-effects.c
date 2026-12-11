/*
 * Phase 2 milestone 2 (part 2): real OBS effects compile on GLES.
 *
 * The inline effect in test-effect.c proves the end-to-end draw path with a
 * fixture we control. This test makes sure the parser and the GLSL ES emitter
 * also accept the effects that ship with libobs, which is what sources and
 * scenes will actually ask for: includes, helper functions, sampler states,
 * ddx/ddy, texture_rect and multiple techniques per file.
 *
 * It only creates the effects (which compiles and links every shader); drawing
 * is covered by test-effect.c.
 */

#include <stdio.h>
#include <string.h>

#include <graphics/graphics.h>
#include <util/bmem.h>

static const char *EFFECTS[] = {
	"default.effect",
	"default_rect.effect",
	"area.effect",
	"bicubic_scale.effect",
	"bilinear_lowres_scale.effect",
	/* Milestone 3: the largest shipped effect (22 techniques, includes
	 * color.effect, every YUV/HDR format OBS can decode). */
	"format_conversion.effect",
};

int main(int argc, char **argv)
{
	graphics_t *graphics = NULL;
	char path[4096];
	int failures = 0;
	int err;

	if (argc < 3) {
		fprintf(stderr, "usage: %s <path-to-libobs-gles.so> <obs-data-dir>\n",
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

	for (size_t i = 0; i < sizeof(EFFECTS) / sizeof(EFFECTS[0]); i++) {
		char *error_string = NULL;
		gs_effect_t *effect;

		snprintf(path, sizeof(path), "%s/%s", argv[2], EFFECTS[i]);
		effect = gs_effect_create_from_file(path, &error_string);
		if (!effect) {
			fprintf(stderr, "FAIL: %s: %s\n", EFFECTS[i],
				error_string ? error_string : "(no error string)");
			failures++;
		} else {
			printf("loaded %s (%zu params)\n", EFFECTS[i],
			       gs_effect_get_num_params(effect));
			gs_effect_destroy(effect);
		}
		if (error_string)
			bfree(error_string);
	}

	gs_leave_context();
	gs_destroy(graphics);

	if (failures) {
		fprintf(stderr, "%d effect(s) failed\n", failures);
		return 1;
	}

	printf("libobs-gles: shipped effects compile OK\n");
	return 0;
}
