#pragma once

/*
 * libobs-gles: a gs_device_t implementation on EGL + OpenGL ES 3.
 *
 * libobs loads graphics backends as shared modules and resolves every export in
 * graphics/device-exports.h through os_dlopen, so this library is not linked
 * against libobs: it only uses its public headers and exports the C symbols the
 * loader looks for.
 *
 * Phase 2 scope so far: offscreen (pbuffer) surfaces, 2D textures with render
 * targets, stage surfaces for readback, vertex/index buffers, samplers and draw
 * state. Shaders and effects are the next slice; the device loads and can
 * clear/stage today, and refuses shader creation with a clear error instead of
 * pretending.
 *
 * The opaque gs_* types are aliases of the structs below; libobs never looks
 * inside them, it only passes the pointers back to these functions.
 */

#include <stdbool.h>
#include <stdint.h>

#include <EGL/egl.h>
#include <GLES3/gl3.h>

#include <graphics/graphics.h>
#include <graphics/matrix4.h>
#include <util/bmem.h>
#include <util/dstr.h>

struct gles_texture {
	uint32_t width;
	uint32_t height;
	uint32_t depth;
	enum gs_color_format format;
	GLenum gl_format;
	GLenum gl_internal_format;
	GLenum gl_type;
	GLuint tex;
	GLuint fbo;
	uint32_t levels;
	bool is_render_target;
	bool is_dynamic;
	/* gs_texture_map: CPU mirror, only alive between map and unmap. */
	uint8_t *map_buffer;
	uint32_t map_linesize;
};

struct gles_stagesurf {
	uint32_t width;
	uint32_t height;
	enum gs_color_format format;
	uint32_t bytes_per_pixel;
	GLuint pack_buffer;
	uint8_t *map_buffer;
	uint32_t map_linesize;
};

struct gles_vertbuffer {
	struct gs_vb_data *data;
	GLuint buffer;
	size_t size;
	uint32_t flags;
};

struct gles_indexbuffer {
	enum gs_index_type type;
	GLuint buffer;
	void *indices;
	size_t num;
	uint32_t flags;
};

struct gles_sampler {
	GLuint sampler;
};

struct gles_zstencil {
	GLuint renderbuffer;
	enum gs_zstencil_format format;
	uint32_t width;
	uint32_t height;
};

struct gles_swapchain {
	EGLSurface surface;
	uint32_t width;
	uint32_t height;
};

struct gles_device {
	EGLDisplay display;
	EGLConfig config;
	EGLContext context;
	EGLSurface surface;
	uint32_t width;
	uint32_t height;

	enum gs_color_space color_space;
	struct matrix4 proj;
	struct matrix4 proj_stack[8];
	size_t proj_stack_len;

	struct gs_rect viewport;
	struct gs_rect scissor;
	bool scissor_enabled;
	bool scissor_valid;

	gs_texture_t *cur_render_target;
	gs_zstencil_t *cur_zstencil;
	gs_vertbuffer_t *cur_vertbuffer;
	gs_indexbuffer_t *cur_indexbuffer;
	gs_shader_t *cur_vertshader;
	gs_shader_t *cur_pixelshader;
	gs_texture_t *cur_textures[GS_MAX_TEXTURES];
	gs_samplerstate_t *cur_samplers[GS_MAX_TEXTURES];

	enum gs_cull_mode cull_mode;
	enum gs_blend_type blend_src_c;
	enum gs_blend_type blend_dest_c;
	enum gs_blend_type blend_src_a;
	enum gs_blend_type blend_dest_a;
	enum gs_blend_op_type blend_op;

	bool blending_enabled;
	bool depth_test_enabled;
	bool depth_write_enabled;
	bool stencil_test_enabled;
	bool stencil_write_enabled;
	bool srgb_enabled;
	bool color_mask[4];
	bool draw_warned;
};

/* device.c */
struct gles_device *gles_device_from(gs_device_t *device);
void gles_log_gl(const char *what);
void gles_log_egl(const char *what);
GLenum gles_convert_format(enum gs_color_format format);
GLenum gles_convert_internal_format(enum gs_color_format format);
GLenum gles_convert_type(enum gs_color_format format);
uint32_t gles_format_bpp(enum gs_color_format format);

/* texture.c */
gs_texture_t *gles_texture_create_2d(gs_device_t *device, uint32_t width, uint32_t height,
				     enum gs_color_format color_format, uint32_t levels,
				     const uint8_t **data, uint32_t flags);
void gles_texture_destroy(gs_texture_t *tex);
bool gles_texture_bind_fbo(struct gles_texture *tex);

/* unsupported.c */
gs_texture_t *gles_cubetexture_create(gs_device_t *device, uint32_t size,
				      enum gs_color_format color_format, uint32_t levels,
				      const uint8_t **data, uint32_t flags);
gs_texture_t *gles_voltexture_create(gs_device_t *device, uint32_t width, uint32_t height, uint32_t depth,
				     enum gs_color_format color_format, uint32_t levels,
				     const uint8_t *const *data, uint32_t flags);
gs_shader_t *gles_vertexshader_create(gs_device_t *device, const char *shader, const char *file,
				      char **error_string);
gs_shader_t *gles_pixelshader_create(gs_device_t *device, const char *shader, const char *file,
				     char **error_string);
gs_timer_t *gles_timer_create(gs_device_t *device);
gs_timer_range_t *gles_timer_range_create(gs_device_t *device);
