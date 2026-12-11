/*
 * Phase 2 milestone 2: an OBS .effect compiles to GLSL ES and draws.
 *
 * This is the end-to-end test for the shader slice of the GLES backend:
 *
 *   1. gs_effect_create() parses an OBS-style effect and the backend turns its
 *      vertex/pixel shaders into a linked GLES program.
 *   2. A 2x2 texture with four distinct corners is bound through the effect.
 *   3. A full-target quad is drawn with the effect's own ViewProj uniform.
 *   4. The render target is staged and read back.
 *
 * Asserting the four corners proves the whole path: parser, program link,
 * attribute layout, uniform upload, texture sampling and the draw call. If any
 * of those is wrong the corners come back black, swapped or blended.
 *
 * The expected orientation follows OBS's convention: texture row 0 is the top
 * of the image, and rendering to a texture flips the projection so the staged
 * readback row 0 is the bottom of the frame.
 */

#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include <graphics/graphics.h>
#include <graphics/vec2.h>
#include <graphics/vec3.h>
#include <graphics/vec4.h>
#include <util/bmem.h>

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

/*
 * A self-contained OBS effect. It deliberately uses the real OBS syntax
 * (uniform texture2d, image.Sample(sampler, uv), technique/pass) so the
 * parser is exercised the same way a shipped effect would exercise it.
 */
static const char *EFFECT_SRC =
	"uniform float4x4 ViewProj;\n"
	"uniform texture2d image;\n"
	"\n"
	"sampler_state def_sampler {\n"
	"	Filter   = Linear;\n"
	"	AddressU = Clamp;\n"
	"	AddressV = Clamp;\n"
	"};\n"
	"\n"
	"struct VertInOut {\n"
	"	float4 pos : POSITION;\n"
	"	float2 uv  : TEXCOORD0;\n"
	"};\n"
	"\n"
	"VertInOut VSDefault(VertInOut vert_in)\n"
	"{\n"
	"	VertInOut vert_out;\n"
	"	vert_out.pos = mul(float4(vert_in.pos.xyz, 1.0), ViewProj);\n"
	"	vert_out.uv  = vert_in.uv;\n"
	"	return vert_out;\n"
	"}\n"
	"\n"
	"float4 PSDrawBare(VertInOut vert_in) : TARGET\n"
	"{\n"
	"	return image.Sample(def_sampler, vert_in.uv);\n"
	"}\n"
	"\n"
	"technique Draw\n"
	"{\n"
	"	pass\n"
	"	{\n"
	"		vertex_shader = VSDefault(vert_in);\n"
	"		pixel_shader  = PSDrawBare(vert_in);\n"
	"	}\n"
	"}\n";

/* Four opaque corner colours, stored in texture order: row 0 is the top. */
static const uint8_t CORNERS[2][2][4] = {
	{{255, 0, 0, 255}, {0, 255, 0, 255}},
	{{0, 0, 255, 255}, {255, 255, 255, 255}},
};

static gs_vertbuffer_t *create_quad(void)
{
	struct gs_vb_data *vbd = gs_vbdata_create();
	struct vec3 *pts;
	struct vec2 *uvs;

	vbd->num = 4;
	vbd->points = bzalloc(sizeof(struct vec3) * 4);
	vbd->num_tex = 1;
	vbd->tvarray = bzalloc(sizeof(struct gs_tvertarray));
	vbd->tvarray[0].width = 2;
	vbd->tvarray[0].array = bzalloc(sizeof(struct vec2) * 4);

	pts = vbd->points;
	pts[0].x = -1.0f;
	pts[0].y = -1.0f;
	pts[1].x = 1.0f;
	pts[1].y = -1.0f;
	pts[2].x = -1.0f;
	pts[2].y = 1.0f;
	pts[3].x = 1.0f;
	pts[3].y = 1.0f;

	uvs = vbd->tvarray[0].array;
	uvs[0].x = 0.0f;
	uvs[0].y = 0.0f;
	uvs[1].x = 1.0f;
	uvs[1].y = 0.0f;
	uvs[2].x = 0.0f;
	uvs[2].y = 1.0f;
	uvs[3].x = 1.0f;
	uvs[3].y = 1.0f;

	gs_vertbuffer_t *vb = gs_vertexbuffer_create(vbd, GS_DUP_BUFFER);
	gs_vbdata_destroy(vbd);
	return vb;
}

int main(int argc, char **argv)
{
	graphics_t *graphics = NULL;
	gs_texture_t *target = NULL;
	gs_texture_t *source = NULL;
	gs_stagesurf_t *stage = NULL;
	gs_vertbuffer_t *quad = NULL;
	gs_effect_t *effect = NULL;
	gs_technique_t *technique = NULL;
	uint8_t *data = NULL;
	uint32_t linesize = 0;
	struct vec4 black;
	char *error_string = NULL;
	int err;
	bool drew = false;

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

	target = gs_texture_create(64, 64, GS_RGBA, 1, NULL, GS_RENDER_TARGET);
	CHECK(target != NULL, "render target created");
	if (!target)
		goto done;

	/* The source texture is 2x2 so each corner is a solid block of the
	 * stretched quad. Row 0 is the top of the image, per OBS convention. */
	{
		const uint8_t *planes[1] = {(const uint8_t *)CORNERS};
		source = gs_texture_create(2, 2, GS_RGBA, 1, planes, 0);
	}
	CHECK(source != NULL, "source texture created");
	if (!source)
		goto done;

	effect = gs_effect_create(EFFECT_SRC, "test-effect.effect",
				  &error_string);
	if (!effect) {
		fprintf(stderr, "FAIL: gs_effect_create: %s\n",
			error_string ? error_string : "(no error string)");
		failures++;
		goto done;
	}
	CHECK(true, "effect created");

	technique = gs_effect_get_technique(effect, "Draw");
	CHECK(technique != NULL, "technique 'Draw' found");
	if (!technique)
		goto done;

	quad = create_quad();
	CHECK(quad != NULL, "quad vertex buffer created");
	if (!quad)
		goto done;

	gs_set_render_target(target, NULL);
	vec4_set(&black, 0.0f, 0.0f, 0.0f, 1.0f);
	gs_clear(GS_CLEAR_COLOR, &black, 1.0f, 0);
	gs_flush();

	gs_effect_set_texture(gs_effect_get_param_by_name(effect, "image"),
			      source);
	gs_load_vertexbuffer(quad);

	if (gs_technique_begin(technique) > 0 &&
	    gs_technique_begin_pass(technique, 0)) {
		gs_draw(GS_TRISTRIP, 0, 4);
		gs_technique_end_pass(technique);
		drew = true;
	}
	gs_technique_end(technique);
	CHECK(drew, "draw pass ran");
	gs_flush();

	stage = gs_stagesurface_create(64, 64, GS_RGBA);
	CHECK(stage != NULL, "stage surface created");
	if (!stage)
		goto done;

	gs_stage_texture(stage, target);
	CHECK(gs_stagesurface_map(stage, &data, &linesize), "stage map");
	if (!data)
		goto done;

	/* Sample a little inside each corner so linear filtering has settled
	 * on the corner texel. Stage row 0 is the bottom of the frame, so the
	 * texture's bottom row appears at the top of this buffer. */
	check_pixel(data, linesize, 4, 4, 0, 0, 255, 255,
		    "bottom-left = blue");
	check_pixel(data, linesize, 59, 4, 255, 255, 255, 255,
		    "bottom-right = white");
	check_pixel(data, linesize, 4, 59, 255, 0, 0, 255, "top-left = red");
	check_pixel(data, linesize, 59, 59, 0, 255, 0, 255,
		    "top-right = green");

	gs_stagesurface_unmap(stage);
	data = NULL;

done:
	if (data && stage)
		gs_stagesurface_unmap(stage);
	if (stage)
		gs_stagesurface_destroy(stage);
	if (quad)
		gs_vertexbuffer_destroy(quad);
	if (effect)
		gs_effect_destroy(effect);
	if (source)
		gs_texture_destroy(source);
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

	printf("libobs-gles: effect compile + textured quad OK\n");
	return 0;
}
