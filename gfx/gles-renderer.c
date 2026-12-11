#include "gles-renderer.h"

#include <GLES3/gl3.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *VS_SRC = "#version 300 es\n"
			    "layout(location = 0) in vec2 a_pos;\n"
			    "layout(location = 1) in vec2 a_uv;\n"
			    "out vec2 v_uv;\n"
			    "void main() {\n"
			    "    v_uv = a_uv;\n"
			    "    gl_Position = vec4(a_pos, 0.0, 1.0);\n"
			    "}\n";

/*
 * yuv_offset/yuv_scale implement the range conversion, uv_transform flips V
 * for window presentation (GL's origin is bottom-left, decoded frames are
 * top-down).
 */
static const char *FS_SRC =
	"#version 300 es\n"
	"precision highp float;\n"
	"in vec2 v_uv;\n"
	"uniform sampler2D u_tex_y;\n"
	"uniform sampler2D u_tex_uv;\n"
	"uniform vec3 u_yuv_offset;\n"
	"uniform vec3 u_yuv_scale;\n"
	"uniform vec4 u_yuv_coeff;\n"
	"uniform vec2 u_uv_scale;\n"
	"uniform vec2 u_uv_bias;\n"
	"out vec4 frag_color;\n"
	"void main() {\n"
	"    vec2 st = v_uv * u_uv_scale + u_uv_bias;\n"
	"    float y = texture(u_tex_y, st).r;\n"
	"    vec2 uv = texture(u_tex_uv, st).rg;\n"
	"    float yy = (y - u_yuv_offset.x) * u_yuv_scale.x;\n"
	"    float u = (uv.x - u_yuv_offset.y) * u_yuv_scale.y;\n"
	"    float v = (uv.y - u_yuv_offset.z) * u_yuv_scale.z;\n"
	"    float r = yy + u_yuv_coeff.x * v;\n"
	"    float g = yy + u_yuv_coeff.y * u + u_yuv_coeff.z * v;\n"
	"    float b = yy + u_yuv_coeff.w * u;\n"
	"    frag_color = vec4(clamp(vec3(r, g, b), 0.0, 1.0), 1.0);\n"
	"}\n";

static const float QUAD[] = {
	/* x, y, u, v */
	-1.0f, -1.0f, 0.0f, 0.0f,
	1.0f,  -1.0f, 1.0f, 0.0f,
	-1.0f, 1.0f,  0.0f, 1.0f,
	1.0f,  1.0f,  1.0f, 1.0f,
};

struct mobile_renderer {
	uint32_t width;
	uint32_t height;
	enum mobile_color_space color_space;

	GLuint program;
	GLuint vao;
	GLuint vbo;
	GLuint tex_y;
	GLuint tex_uv;
	GLuint fbo;
	GLuint color;

	GLint loc_y;
	GLint loc_uv;
	GLint loc_offset;
	GLint loc_scale;
	GLint loc_coeff;
	GLint loc_uv_scale;
	GLint loc_uv_bias;

	uint8_t *rgba;
};

static GLuint compile(GLenum type, const char *src)
{
	GLuint shader = glCreateShader(type);
	GLint ok = 0;

	glShaderSource(shader, 1, &src, NULL);
	glCompileShader(shader);
	glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
	if (!ok) {
		char log[2048];
		glGetShaderInfoLog(shader, sizeof(log), NULL, log);
		fprintf(stderr, "mobile renderer: shader compile failed:\n%s\n",
			log);
		glDeleteShader(shader);
		return 0;
	}
	return shader;
}

static GLuint build_program(void)
{
	GLuint vs = compile(GL_VERTEX_SHADER, VS_SRC);
	GLuint fs;
	GLuint program;
	GLint ok = 0;

	if (!vs)
		return 0;
	fs = compile(GL_FRAGMENT_SHADER, FS_SRC);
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
		char log[2048];
		glGetProgramInfoLog(program, sizeof(log), NULL, log);
		fprintf(stderr, "mobile renderer: link failed:\n%s\n", log);
		glDeleteProgram(program);
		return 0;
	}
	return program;
}

/* BT.709: R=1.5748V, G=-0.1873U-0.4681V, B=1.8556U.
 * BT.601: R=1.4020V, G=-0.3441U-0.7141V, B=1.7720U. */
static void color_space_params(enum mobile_color_space cs, float *offset,
			       float *scale, float *coeff)
{
	float y_off = 0.0f, y_scale = 1.0f;

	coeff[0] = 1.5748f;
	coeff[1] = -0.1873f;
	coeff[2] = -0.4681f;
	coeff[3] = 1.8556f;

	if (cs == MOBILE_CS_601_LIMITED || cs == MOBILE_CS_601_FULL) {
		coeff[0] = 1.4020f;
		coeff[1] = -0.3441f;
		coeff[2] = -0.7141f;
		coeff[3] = 1.7720f;
	}

	if (cs == MOBILE_CS_709_LIMITED || cs == MOBILE_CS_601_LIMITED) {
		y_off = 16.0f / 255.0f;
		y_scale = 255.0f / 219.0f;
		offset[1] = 128.0f / 255.0f;
		offset[2] = 128.0f / 255.0f;
		scale[1] = 255.0f / 224.0f;
		scale[2] = 255.0f / 224.0f;
	} else {
		offset[1] = 0.5f;
		offset[2] = 0.5f;
		scale[1] = 1.0f;
		scale[2] = 1.0f;
	}

	offset[0] = y_off;
	scale[0] = y_scale;
}

static bool create_textures(mobile_renderer_t *r)
{
	GLenum status;

	glGenTextures(1, &r->tex_y);
	glBindTexture(GL_TEXTURE_2D, r->tex_y);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, (GLsizei)r->width,
		     (GLsizei)r->height, 0, GL_RED, GL_UNSIGNED_BYTE, NULL);

	glGenTextures(1, &r->tex_uv);
	glBindTexture(GL_TEXTURE_2D, r->tex_uv);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RG8, (GLsizei)(r->width / 2),
		     (GLsizei)(r->height / 2), 0, GL_RG, GL_UNSIGNED_BYTE,
		     NULL);

	glGenTextures(1, &r->color);
	glBindTexture(GL_TEXTURE_2D, r->color);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, (GLsizei)r->width,
		     (GLsizei)r->height, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);

	glGenFramebuffers(1, &r->fbo);
	glBindFramebuffer(GL_FRAMEBUFFER, r->fbo);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
			       GL_TEXTURE_2D, r->color, 0);
	status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	if (status != GL_FRAMEBUFFER_COMPLETE) {
		fprintf(stderr, "mobile renderer: FBO incomplete (0x%x)\n",
			status);
		return false;
	}
	return true;
}

static void destroy_textures(mobile_renderer_t *r)
{
	if (r->fbo)
		glDeleteFramebuffers(1, &r->fbo);
	if (r->color)
		glDeleteTextures(1, &r->color);
	if (r->tex_y)
		glDeleteTextures(1, &r->tex_y);
	if (r->tex_uv)
		glDeleteTextures(1, &r->tex_uv);
	r->fbo = r->color = r->tex_y = r->tex_uv = 0;
}

static void apply_color_space(mobile_renderer_t *r)
{
	float offset[3], scale[3], coeff[4];

	color_space_params(r->color_space, offset, scale, coeff);
	glUseProgram(r->program);
	glUniform3fv(r->loc_offset, 1, offset);
	glUniform3fv(r->loc_scale, 1, scale);
	glUniform4fv(r->loc_coeff, 1, coeff);
}

static void allocate_rgba(mobile_renderer_t *r)
{
	free(r->rgba);
	r->rgba = malloc((size_t)r->width * r->height * 4);
}

bool mobile_renderer_create(const struct mobile_renderer_desc *desc,
			    mobile_renderer_t **out)
{
	mobile_renderer_t *r;

	if (!desc || !out || desc->width < 2 || desc->height < 2)
		return false;

	r = calloc(1, sizeof(*r));
	if (!r)
		return false;

	r->width = desc->width & ~1u;
	r->height = desc->height & ~1u;
	r->color_space = desc->color_space;

	r->program = build_program();
	if (!r->program) {
		free(r);
		return false;
	}

	glGenVertexArrays(1, &r->vao);
	glBindVertexArray(r->vao);
	glGenBuffers(1, &r->vbo);
	glBindBuffer(GL_ARRAY_BUFFER, r->vbo);
	glBufferData(GL_ARRAY_BUFFER, sizeof(QUAD), QUAD, GL_STATIC_DRAW);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float),
			      (void *)0);
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float),
			      (void *)(2 * sizeof(float)));

	if (!create_textures(r)) {
		mobile_renderer_destroy(r);
		return false;
	}

	r->loc_y = glGetUniformLocation(r->program, "u_tex_y");
	r->loc_uv = glGetUniformLocation(r->program, "u_tex_uv");
	r->loc_offset = glGetUniformLocation(r->program, "u_yuv_offset");
	r->loc_scale = glGetUniformLocation(r->program, "u_yuv_scale");
	r->loc_coeff = glGetUniformLocation(r->program, "u_yuv_coeff");
	r->loc_uv_scale = glGetUniformLocation(r->program, "u_uv_scale");
	r->loc_uv_bias = glGetUniformLocation(r->program, "u_uv_bias");

	glUseProgram(r->program);
	glUniform1i(r->loc_y, 0);
	glUniform1i(r->loc_uv, 1);
	apply_color_space(r);

	allocate_rgba(r);
	if (!r->rgba) {
		mobile_renderer_destroy(r);
		return false;
	}

	*out = r;
	return true;
}

void mobile_renderer_destroy(mobile_renderer_t *r)
{
	if (!r)
		return;
	destroy_textures(r);
	if (r->vbo)
		glDeleteBuffers(1, &r->vbo);
	if (r->vao)
		glDeleteVertexArrays(1, &r->vao);
	if (r->program)
		glDeleteProgram(r->program);
	free(r->rgba);
	free(r);
}

bool mobile_renderer_resize(mobile_renderer_t *r, uint32_t width,
			    uint32_t height)
{
	uint32_t w = width & ~1u;
	uint32_t h = height & ~1u;

	if (!r || w < 2 || h < 2)
		return false;
	if (w == r->width && h == r->height)
		return true;

	r->width = w;
	r->height = h;
	destroy_textures(r);
	if (!create_textures(r))
		return false;
	allocate_rgba(r);
	return r->rgba != NULL;
}

bool mobile_renderer_set_color_space(mobile_renderer_t *r,
				     enum mobile_color_space color_space)
{
	if (!r)
		return false;
	r->color_space = color_space;
	apply_color_space(r);
	return true;
}

bool mobile_renderer_upload_nv12(mobile_renderer_t *r, const uint8_t *y,
				 size_t y_stride, const uint8_t *uv,
				 size_t uv_stride, uint32_t width,
				 uint32_t height)
{
	if (!r || !y || !uv)
		return false;
	if (width != r->width || height != r->height)
		return false;

	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, r->tex_y);
	glPixelStorei(GL_UNPACK_ROW_LENGTH, (GLint)y_stride);
	glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, (GLsizei)width,
			(GLsizei)height, GL_RED, GL_UNSIGNED_BYTE, y);

	glActiveTexture(GL_TEXTURE1);
	glBindTexture(GL_TEXTURE_2D, r->tex_uv);
	/* RG8: one texel is two bytes, so row length is in texels. */
	glPixelStorei(GL_UNPACK_ROW_LENGTH, (GLint)(uv_stride / 2));
	glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, (GLsizei)(width / 2),
			(GLsizei)(height / 2), GL_RG, GL_UNSIGNED_BYTE, uv);

	glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
	glBindTexture(GL_TEXTURE_2D, 0);
	return glGetError() == GL_NO_ERROR;
}

static void draw(mobile_renderer_t *r, uint32_t view_width,
		 uint32_t view_height, bool flip)
{
	glUseProgram(r->program);
	glUniform2f(r->loc_uv_scale, 1.0f, flip ? -1.0f : 1.0f);
	glUniform2f(r->loc_uv_bias, 0.0f, flip ? 1.0f : 0.0f);

	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, r->tex_y);
	glActiveTexture(GL_TEXTURE1);
	glBindTexture(GL_TEXTURE_2D, r->tex_uv);

	glViewport(0, 0, (GLsizei)view_width, (GLsizei)view_height);
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT);
	glBindVertexArray(r->vao);
	glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}

bool mobile_renderer_present_offscreen(mobile_renderer_t *r)
{
	if (!r)
		return false;
	glBindFramebuffer(GL_FRAMEBUFFER, r->fbo);
	draw(r, r->width, r->height, false);
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	return glGetError() == GL_NO_ERROR;
}

bool mobile_renderer_present_surface(mobile_renderer_t *r,
				     uint32_t surface_width,
				     uint32_t surface_height)
{
	if (!r || surface_width == 0 || surface_height == 0)
		return false;
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	draw(r, surface_width, surface_height, true);
	return glGetError() == GL_NO_ERROR;
}

bool mobile_renderer_read_rgba(mobile_renderer_t *r, uint8_t *dst)
{
	if (!r || !dst)
		return false;
	glBindFramebuffer(GL_FRAMEBUFFER, r->fbo);
	glPixelStorei(GL_PACK_ALIGNMENT, 1);
	glReadPixels(0, 0, (GLsizei)r->width, (GLsizei)r->height, GL_RGBA,
		     GL_UNSIGNED_BYTE, dst);
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	return glGetError() == GL_NO_ERROR;
}

static uint32_t fnv1a(const uint8_t *data, size_t size)
{
	uint32_t h = 2166136261u;
	size_t i;

	for (i = 0; i < size; i++) {
		h ^= data[i];
		h *= 16777619u;
	}
	return h;
}

uint32_t mobile_renderer_hash(mobile_renderer_t *r)
{
	if (!r || !r->rgba)
		return 0;
	if (!mobile_renderer_read_rgba(r, r->rgba))
		return 0;
	return fnv1a(r->rgba, (size_t)r->width * r->height * 4);
}

uint32_t mobile_renderer_width(const mobile_renderer_t *r)
{
	return r ? r->width : 0;
}

uint32_t mobile_renderer_height(const mobile_renderer_t *r)
{
	return r ? r->height : 0;
}

enum mobile_color_space
mobile_renderer_color_space(const mobile_renderer_t *r)
{
	return r ? r->color_space : MOBILE_CS_709_LIMITED;
}
