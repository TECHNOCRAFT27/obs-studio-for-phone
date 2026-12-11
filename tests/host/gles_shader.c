#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <GLES3/gl3.h>

#include "egl-context.h"
#include "gles-shader.h"

static int failures;

#define CHECK(cond, msg)                                                       \
	do {                                                                   \
		if (!(cond)) {                                                 \
			fprintf(stderr, "FAIL: %s (%s:%d)\n", msg, __FILE__,     \
				__LINE__);                                      \
			failures++;                                            \
		}                                                              \
	} while (0)

static const char *VERTEX_SRC =
	"#version 330\n"
	"layout(location = 0) in vec2 a_pos;\n"
	"attribute vec2 a_legacy;\n"
	"out vec2 v_uv;\n"
	"void main() {\n"
	"    v_uv = a_pos * 0.5 + 0.5;\n"
	"    gl_Position = vec4(a_pos + a_legacy * 0.0, 0.0, 1.0);\n"
	"}\n";

static const char *FRAGMENT_SRC =
	"#version 330\n"
	"// varying texture2D gl_FragColor in a comment\n"
	"varying vec2 v_uv;\n"
	"uniform sampler2D tex;\n"
	"void main() {\n"
	"    /* gl_FragColor must stay in this block comment */\n"
	"    gl_FragColor = texture2D(tex, v_uv);\n"
	"}\n";

int main(void)
{
	struct mobile_egl_desc desc;
	mobile_egl_t *egl = NULL;
	char *vertex, *fragment, *again;
	char log[2048];
	unsigned int vs = 0, fs = 0, program = 0;
	int rc;

	vertex = mobile_glsl_to_es(VERTEX_SRC, MOBILE_GLSL_VERTEX);
	fragment = mobile_glsl_to_es(FRAGMENT_SRC, MOBILE_GLSL_FRAGMENT);
	CHECK(vertex && fragment, "translation returned a string");
	if (!vertex || !fragment) {
		free(vertex);
		free(fragment);
		return 1;
	}

	CHECK(strstr(vertex, "#version 300 es\n") != NULL,
	      "vertex version rewritten");
	CHECK(strstr(vertex, "precision highp float;") != NULL,
	      "vertex precision added");
	CHECK(strstr(vertex, "in vec2 a_legacy;") != NULL,
	      "attribute rewritten to in");
	CHECK(strstr(vertex, "attribute") == NULL, "no attribute left");

	CHECK(strstr(fragment, "#version 300 es\n") != NULL,
	      "fragment version rewritten");
	CHECK(strstr(fragment, "out vec4 frag_color;") != NULL,
	      "frag_color declared");
	CHECK(strstr(fragment, "in vec2 v_uv;") != NULL,
	      "varying rewritten to in for fragment");
	CHECK(strstr(fragment, "texture(tex, v_uv)") != NULL,
	      "texture2D rewritten");
	CHECK(strstr(fragment, "gl_FragColor =") == NULL,
	      "gl_FragColor replaced outside comments");
	CHECK(strstr(fragment,
		     "// varying texture2D gl_FragColor in a comment") != NULL,
	      "line comment preserved verbatim");
	CHECK(strstr(fragment,
		     "/* gl_FragColor must stay in this block comment */") !=
		      NULL,
	      "block comment preserved verbatim");

	/* Translating ES output again must stay valid and not duplicate. */
	again = mobile_glsl_to_es(fragment, MOBILE_GLSL_FRAGMENT);
	CHECK(again != NULL, "idempotent translation returned a string");
	if (again) {
		CHECK(strstr(again, "#version 300 es\n") != NULL,
		      "idempotent version");
		CHECK(strstr(again, "#version 300 es\n#version") == NULL,
		      "no duplicate version directive");
		CHECK(strstr(again, "precision highp float;\nprecision highp int;\n"
				    "precision highp float;") == NULL,
		      "no duplicated precision block");
		free(again);
	}

	/* #extension lines must stay ahead of the injected declarations. */
	{
		static const char *EXT_SRC =
			"#version 330\n"
			"#extension GL_OES_standard_derivatives : enable\n"
			"varying vec2 v_uv;\n"
			"void main() { gl_FragColor = vec4(v_uv, 0.0, 1.0); }\n";
		char *ext = mobile_glsl_to_es(EXT_SRC, MOBILE_GLSL_FRAGMENT);
		const char *ext_pos, *prec_pos, *out_pos;

		CHECK(ext != NULL, "extension shader translated");
		if (ext) {
			ext_pos = strstr(ext, "#extension");
			prec_pos = strstr(ext, "precision highp float;");
			out_pos = strstr(ext, "out vec4 frag_color;");
			CHECK(ext_pos && prec_pos && out_pos,
			      "extension, precision and output all present");
			CHECK(ext_pos < prec_pos && prec_pos < out_pos,
			      "#extension precedes declarations");
			CHECK(strstr(ext, "derivatives") != NULL,
			      "extension name preserved");
			free(ext);
		}
	}

	/* An empty shader must not crash the translator. */
	{
		char *empty = mobile_glsl_to_es("", MOBILE_GLSL_VERTEX);

		CHECK(empty != NULL, "empty shader translated");
		if (empty) {
			CHECK(strncmp(empty, "#version 300 es\n", 14) == 0,
			      "empty shader still gets a version header");
			free(empty);
		}
	}

	/* Compile and link the translated sources on real GLES. */
	memset(&desc, 0, sizeof(desc));
	desc.width = 64;
	desc.height = 64;
	desc.offscreen = true;
	desc.quiet = true;

	rc = mobile_egl_create(&desc, &egl);
	if (rc == MOBILE_EGL_UNAVAILABLE) {
		fprintf(stderr, "skip: no EGL display\n");
		free(vertex);
		free(fragment);
		return 77;
	}
	CHECK(rc == MOBILE_EGL_OK, "EGL context created");
	if (rc != MOBILE_EGL_OK) {
		free(vertex);
		free(fragment);
		return 1;
	}

	vs = mobile_glsl_compile(GL_VERTEX_SHADER, vertex, log, sizeof(log));
	CHECK(vs != 0, log);
	fs = mobile_glsl_compile(GL_FRAGMENT_SHADER, fragment, log,
				 sizeof(log));
	CHECK(fs != 0, log);
	if (vs && fs) {
		program = mobile_glsl_link(vs, fs, log, sizeof(log));
		CHECK(program != 0, log);
		if (program)
			glDeleteProgram(program);
	}
	if (vs)
		glDeleteShader(vs);
	if (fs)
		glDeleteShader(fs);

	mobile_egl_destroy(egl);
	free(vertex);
	free(fragment);

	if (failures) {
		fprintf(stderr, "%d shader check(s) failed\n", failures);
		return 1;
	}
	printf("gles_shader: ok\n");
	return 0;
}
