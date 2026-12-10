/*
 * mobile-egl-preview — offscreen EGL/GLES3 render of the NV12 test pattern.
 *
 * This is the Phase 0 proof of the mobile renderer path:
 *   CPU NV12 frame (padded strides) -> GLES textures -> BT.709 YUV->RGB shader
 *   -> FBO -> readback -> hash / PPM.
 *
 * It runs without a window server on Mesa (surfaceless EGL) and falls back to
 * a pbuffer. Exit code 77 means "EGL unavailable", which CTest treats as skip.
 */

#define EGL_EGLEXT_PROTOTYPES 1
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES3/gl3.h>

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "test-pattern.h"

#ifndef EGL_PLATFORM_SURFACELESS_MESA
#define EGL_PLATFORM_SURFACELESS_MESA 0x31DD
#endif
#ifndef EGL_OPENGL_ES3_BIT
#define EGL_OPENGL_ES3_BIT EGL_OPENGL_ES3_BIT_KHR
#endif

static const char *VS_SRC = "#version 300 es\n"
			    "layout(location = 0) in vec2 a_pos;\n"
			    "layout(location = 1) in vec2 a_uv;\n"
			    "out vec2 v_uv;\n"
			    "void main() {\n"
			    "    v_uv = a_uv;\n"
			    "    gl_Position = vec4(a_pos, 0.0, 1.0);\n"
			    "}\n";

static const char *FS_SRC =
	"#version 300 es\n"
	"precision highp float;\n"
	"in vec2 v_uv;\n"
	"uniform sampler2D u_tex_y;\n"
	"uniform sampler2D u_tex_uv;\n"
	"out vec4 frag_color;\n"
	"void main() {\n"
	"    float y = texture(u_tex_y, v_uv).r;\n"
	"    vec2 uv = texture(u_tex_uv, v_uv).rg;\n"
	"    float yy = (y - 16.0 / 255.0) * (255.0 / 219.0);\n"
	"    float u = (uv.x - 128.0 / 255.0) * (255.0 / 224.0);\n"
	"    float v = (uv.y - 128.0 / 255.0) * (255.0 / 224.0);\n"
	"    float r = yy + 1.5748 * v;\n"
	"    float g = yy - 0.1873 * u - 0.4681 * v;\n"
	"    float b = yy + 1.8556 * u;\n"
	"    frag_color = vec4(clamp(vec3(r, g, b), 0.0, 1.0), 1.0);\n"
	"}\n";

struct options {
	uint32_t width;
	uint32_t height;
	uint32_t frames;
	const char *out;
	int quiet;
};

static void usage(const char *argv0)
{
	fprintf(stderr,
		"usage: %s [--width N] [--height N] [--frames N] "
		"[--out frame.ppm] [--quiet]\n",
		argv0);
}

static int parse_args(int argc, char **argv, struct options *opts)
{
	int i;

	opts->width = 640;
	opts->height = 360;
	opts->frames = 1;
	opts->out = NULL;
	opts->quiet = 0;

	for (i = 1; i < argc; i++) {
		if (strcmp(argv[i], "--width") == 0 && i + 1 < argc) {
			opts->width = (uint32_t)strtoul(argv[++i], NULL, 10);
		} else if (strcmp(argv[i], "--height") == 0 && i + 1 < argc) {
			opts->height = (uint32_t)strtoul(argv[++i], NULL, 10);
		} else if (strcmp(argv[i], "--frames") == 0 && i + 1 < argc) {
			opts->frames = (uint32_t)strtoul(argv[++i], NULL, 10);
		} else if (strcmp(argv[i], "--out") == 0 && i + 1 < argc) {
			opts->out = argv[++i];
		} else if (strcmp(argv[i], "--quiet") == 0) {
			opts->quiet = 1;
		} else if (strcmp(argv[i], "--help") == 0) {
			usage(argv[0]);
			exit(0);
		} else {
			usage(argv[0]);
			return 1;
		}
	}

	if (opts->width < 16 || opts->height < 16 || opts->frames == 0) {
		fprintf(stderr, "invalid dimensions or frame count\n");
		return 1;
	}
	return 0;
}

static GLuint compile_shader(GLenum type, const char *src)
{
	GLuint shader = glCreateShader(type);
	GLint ok = 0;
	char log[4096];

	glShaderSource(shader, 1, &src, NULL);
	glCompileShader(shader);
	glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
	if (!ok) {
		glGetShaderInfoLog(shader, sizeof(log), NULL, log);
		fprintf(stderr, "shader compile failed:\n%s\n", log);
		glDeleteShader(shader);
		return 0;
	}
	return shader;
}

static GLuint link_program(void)
{
	GLuint vs = compile_shader(GL_VERTEX_SHADER, VS_SRC);
	GLuint fs, program;
	GLint ok = 0;
	char log[4096];

	if (!vs)
		return 0;
	fs = compile_shader(GL_FRAGMENT_SHADER, FS_SRC);
	if (!fs) {
		glDeleteShader(vs);
		return 0;
	}

	program = glCreateProgram();
	glAttachShader(program, vs);
	glAttachShader(program, fs);
	glLinkProgram(program);
	glGetProgramiv(program, GL_LINK_STATUS, &ok);
	glDeleteShader(vs);
	glDeleteShader(fs);
	if (!ok) {
		glGetProgramInfoLog(program, sizeof(log), NULL, log);
		fprintf(stderr, "program link failed:\n%s\n", log);
		glDeleteProgram(program);
		return 0;
	}
	return program;
}

static int write_ppm(const char *path, uint32_t width, uint32_t height,
		     const uint8_t *rgba)
{
	FILE *f = fopen(path, "wb");
	uint32_t row;

	if (!f) {
		perror(path);
		return 1;
	}

	fprintf(f, "P6\n%u %u\n255\n", width, height);
	for (row = height; row-- > 0;) {
		const uint8_t *p = rgba + (size_t)row * width * 4;
		uint32_t x;
		for (x = 0; x < width; x++) {
			fwrite(p + x * 4, 1, 3, f);
		}
	}
	fclose(f);
	return 0;
}

struct gl_state {
	EGLDisplay display;
	EGLContext context;
	EGLSurface surface;
	int quiet;
	GLuint program;
	GLuint vao;
	GLuint vbo;
	GLuint tex_y;
	GLuint tex_uv;
	GLuint fbo;
	GLuint color;
	uint32_t width;
	uint32_t height;
	size_t y_stride;
	size_t uv_stride;
	uint8_t *y;
	uint8_t *uv;
	uint8_t *rgba;
};

static int egl_init(struct gl_state *s, uint32_t width, uint32_t height)
{
	PFNEGLGETPLATFORMDISPLAYEXTPROC get_platform_display =
		(PFNEGLGETPLATFORMDISPLAYEXTPROC)eglGetProcAddress(
			"eglGetPlatformDisplayEXT");
	const char *client_exts =
		eglQueryString(EGL_NO_DISPLAY, EGL_EXTENSIONS);
	int surfaceless = 0;
	EGLint major = 0, minor = 0;
	EGLConfig config = NULL;
	EGLint num_configs = 0;

	/*
	 * EGL 1.5 is not required; surfaceless is opt-in. Note that
	 * eglQueryString(EGL_NO_DISPLAY, ...) is valid on EGL 1.5+ and most
	 * drivers before that.
	 */
	if (client_exts && strstr(client_exts, "EGL_MESA_platform_surfaceless") &&
	    get_platform_display) {
		s->display = get_platform_display(
			EGL_PLATFORM_SURFACELESS_MESA, EGL_DEFAULT_DISPLAY, NULL);
		surfaceless = 1;
	}

	if (s->display == EGL_NO_DISPLAY)
		s->display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
	if (s->display == EGL_NO_DISPLAY) {
		fprintf(stderr, "egl: no display (headless without surfaceless?)\n");
		return 77;
	}

	if (!eglInitialize(s->display, &major, &minor)) {
		fprintf(stderr, "egl: eglInitialize failed: 0x%x\n",
			eglGetError());
		return 77;
	}

	if (!eglBindAPI(EGL_OPENGL_ES_API)) {
		fprintf(stderr, "egl: eglBindAPI(ES) failed\n");
		return 1;
	}

	{
		EGLint attribs[] = {EGL_SURFACE_TYPE, EGL_PBUFFER_BIT,
				    EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
				    EGL_RED_SIZE, 8,
				    EGL_GREEN_SIZE, 8,
				    EGL_BLUE_SIZE, 8,
				    EGL_ALPHA_SIZE, 8,
				    EGL_NONE};

		if (!eglChooseConfig(s->display, attribs, &config, 1,
				     &num_configs) ||
		    num_configs < 1) {
			fprintf(stderr, "egl: no ES3 config\n");
			return 1;
		}
	}

	{
		EGLint ctx_attribs[] = {EGL_CONTEXT_CLIENT_VERSION, 3,
					EGL_NONE};
		s->context = eglCreateContext(s->display, config,
					      EGL_NO_CONTEXT, ctx_attribs);
		if (s->context == EGL_NO_CONTEXT) {
			fprintf(stderr, "egl: eglCreateContext failed: 0x%x\n",
				eglGetError());
			return 1;
		}
	}

	if (surfaceless) {
		if (!eglMakeCurrent(s->display, EGL_NO_SURFACE, EGL_NO_SURFACE,
				    s->context)) {
			fprintf(stderr,
				"egl: surfaceless make-current failed: 0x%x\n",
				eglGetError());
			return 1;
		}
	} else {
		EGLint pb_attribs[] = {EGL_WIDTH, (EGLint)width, EGL_HEIGHT,
				       (EGLint)height, EGL_NONE};
		s->surface = eglCreatePbufferSurface(s->display, config,
						     pb_attribs);
		if (s->surface == EGL_NO_SURFACE ||
		    !eglMakeCurrent(s->display, s->surface, s->surface,
				    s->context)) {
			fprintf(stderr, "egl: pbuffer make-current failed: 0x%x\n",
				eglGetError());
			return 1;
		}
	}

	if (!s->quiet) {
		fprintf(stdout, "egl: %d.%d, %s, %s\n", major, minor,
			(const char *)glGetString(GL_RENDERER),
			(const char *)glGetString(GL_VERSION));
	}
	return 0;
}

static int gl_init(struct gl_state *s, const struct options *opts)
{
	static const float quad[] = {
		/* x, y, u, v */
		-1.0f, -1.0f, 0.0f, 0.0f,
		1.0f,  -1.0f, 1.0f, 0.0f,
		-1.0f, 1.0f,  0.0f, 1.0f,
		1.0f,  1.0f,  1.0f, 1.0f,
	};
	GLint loc_y, loc_uv;
	GLenum status;

	s->width = opts->width;
	s->height = opts->height;
	s->y_stride = (size_t)s->width + 32;
	s->uv_stride = ((size_t)s->width / 2 + 16) * 2;
	s->y = malloc(s->y_stride * s->height);
	s->uv = malloc(s->uv_stride * (s->height / 2));
	s->rgba = malloc((size_t)s->width * s->height * 4);
	if (!s->y || !s->uv || !s->rgba) {
		fprintf(stderr, "out of memory\n");
		return 1;
	}

	s->program = link_program();
	if (!s->program)
		return 1;

	glGenVertexArrays(1, &s->vao);
	glBindVertexArray(s->vao);
	glGenBuffers(1, &s->vbo);
	glBindBuffer(GL_ARRAY_BUFFER, s->vbo);
	glBufferData(GL_ARRAY_BUFFER, sizeof(quad), quad, GL_STATIC_DRAW);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float),
			      (void *)0);
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float),
			      (void *)(2 * sizeof(float)));

	glGenTextures(1, &s->tex_y);
	glBindTexture(GL_TEXTURE_2D, s->tex_y);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, (GLsizei)s->width,
		     (GLsizei)s->height, 0, GL_RED, GL_UNSIGNED_BYTE, NULL);

	glGenTextures(1, &s->tex_uv);
	glBindTexture(GL_TEXTURE_2D, s->tex_uv);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RG8, (GLsizei)(s->width / 2),
		     (GLsizei)(s->height / 2), 0, GL_RG, GL_UNSIGNED_BYTE,
		     NULL);

	glGenTextures(1, &s->color);
	glBindTexture(GL_TEXTURE_2D, s->color);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, (GLsizei)s->width,
		     (GLsizei)s->height, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);

	glGenFramebuffers(1, &s->fbo);
	glBindFramebuffer(GL_FRAMEBUFFER, s->fbo);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
			       GL_TEXTURE_2D, s->color, 0);
	status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
	if (status != GL_FRAMEBUFFER_COMPLETE) {
		fprintf(stderr, "fbo incomplete: 0x%x\n", status);
		return 1;
	}

	glUseProgram(s->program);
	loc_y = glGetUniformLocation(s->program, "u_tex_y");
	loc_uv = glGetUniformLocation(s->program, "u_tex_uv");
	glUniform1i(loc_y, 0);
	glUniform1i(loc_uv, 1);
	return 0;
}

static void upload_and_draw(struct gl_state *s, uint32_t frame_index)
{
	mobile_test_pattern_nv12(s->y, s->y_stride, s->uv, s->uv_stride,
				 s->width, s->height, frame_index);

	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, s->tex_y);
	glPixelStorei(GL_UNPACK_ROW_LENGTH, (GLint)s->y_stride);
	glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, (GLsizei)s->width,
			(GLsizei)s->height, GL_RED, GL_UNSIGNED_BYTE, s->y);

	glActiveTexture(GL_TEXTURE1);
	glBindTexture(GL_TEXTURE_2D, s->tex_uv);
	glPixelStorei(GL_UNPACK_ROW_LENGTH,
		      (GLint)(s->uv_stride / 2)); /* pixels, RG = 2 bytes */
	glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, (GLsizei)(s->width / 2),
			(GLsizei)(s->height / 2), GL_RG, GL_UNSIGNED_BYTE,
			s->uv);

	glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);

	glViewport(0, 0, (GLsizei)s->width, (GLsizei)s->height);
	glBindFramebuffer(GL_FRAMEBUFFER, s->fbo);
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT);
	glUseProgram(s->program);
	glBindVertexArray(s->vao);
	glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

	glReadPixels(0, 0, (GLsizei)s->width, (GLsizei)s->height, GL_RGBA,
		     GL_UNSIGNED_BYTE, s->rgba);
}

int main(int argc, char **argv)
{
	struct options opts;
	struct gl_state state;
	uint32_t i;
	int rc = 0;

	memset(&state, 0, sizeof(state));
	state.display = EGL_NO_DISPLAY;
	state.context = EGL_NO_CONTEXT;
	state.surface = EGL_NO_SURFACE;

	if (parse_args(argc, argv, &opts) != 0)
		return 2;

	state.quiet = opts.quiet;

	{
		int egl_rc = egl_init(&state, opts.width, opts.height);

		/*
		 * 77 means "no EGL display" (for example a bare CI container):
		 * the renderer is not testable there, which is a skip, not a
		 * failure. Other EGL errors are real failures.
		 */
		if (egl_rc != 0)
			return egl_rc;
	}

	if (gl_init(&state, &opts) != 0) {
		rc = 1;
		goto done;
	}

	for (i = 0; i < opts.frames; i++) {
		upload_and_draw(&state, i);
		if (glGetError() != GL_NO_ERROR) {
			fprintf(stderr, "GL error on frame %u\n", i);
			rc = 1;
			break;
		}
		if (!opts.quiet) {
			printf("frame %u hash 0x%08x\n", i,
			       mobile_test_pattern_hash(
				       state.rgba,
				       (size_t)state.width * state.height * 4));
		}
	}

	if (rc == 0 && opts.out && write_ppm(opts.out, state.width,
					     state.height, state.rgba) != 0)
		rc = 1;

	if (rc == 0 && opts.out && !opts.quiet)
		printf("wrote %s (%ux%u)\n", opts.out, state.width,
		       state.height);

done:
	if (state.fbo)
		glDeleteFramebuffers(1, &state.fbo);
	if (state.color)
		glDeleteTextures(1, &state.color);
	if (state.tex_y)
		glDeleteTextures(1, &state.tex_y);
	if (state.tex_uv)
		glDeleteTextures(1, &state.tex_uv);
	if (state.program)
		glDeleteProgram(state.program);
	free(state.y);
	free(state.uv);
	free(state.rgba);

	if (state.display != EGL_NO_DISPLAY) {
		eglMakeCurrent(state.display, EGL_NO_SURFACE, EGL_NO_SURFACE,
			       EGL_NO_CONTEXT);
		if (state.surface != EGL_NO_SURFACE)
			eglDestroySurface(state.display, state.surface);
		if (state.context != EGL_NO_CONTEXT)
			eglDestroyContext(state.display, state.context);
		eglTerminate(state.display);
	}
	return rc;
}
