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
 * targets, stage surfaces for readback, vertex/index buffers, samplers, draw
 * state, shaders and effects. Cube/volume textures, GPU timers and dmabuf/pixmap
 * import are refused with a clear error instead of pretending.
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
#include <util/darray.h>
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

enum gles_attrib_type {
	GLES_ATTRIB_POSITION,
	GLES_ATTRIB_NORMAL,
	GLES_ATTRIB_TANGENT,
	GLES_ATTRIB_COLOR,
	GLES_ATTRIB_TEXCOORD,
	GLES_ATTRIB_TARGET
};

struct gs_shader;

struct gles_shader_attrib {
	char *name;
	size_t index;
	enum gles_attrib_type type;
};

struct gs_shader_param {
	enum gs_shader_param_type type;

	char *name;
	struct gs_shader *shader;
	gs_samplerstate_t *next_sampler;
	GLint texture_id;
	size_t sampler_id;
	int array_count;

	struct gles_texture *texture;
	bool srgb;

	DARRAY(uint8_t) cur_value;
	DARRAY(uint8_t) def_value;
	bool changed;
};

struct gs_shader {
	struct gles_device *device;
	enum gs_shader_type type;
	GLuint obj;

	gs_sparam_t *viewproj;
	gs_sparam_t *world;

	DARRAY(struct gles_shader_attrib) attribs;
	DARRAY(struct gs_shader_param) params;
	DARRAY(gs_samplerstate_t *) samplers;
};

struct gles_program_param {
	GLint obj;
	struct gs_shader_param *param;
};

struct gles_program {
	struct gles_device *device;
	GLuint obj;
	struct gs_shader *vertex_shader;
	struct gs_shader *pixel_shader;

	DARRAY(struct gles_program_param) params;
	DARRAY(GLint) attribs;

	struct gles_program *next;
	struct gles_program **prev_next;
};

struct gles_swapchain {
	EGLSurface surface;
	uint32_t width;
	uint32_t height;
	/* True when surface came from an ANativeWindow and must be swapped;
	 * false for the offscreen pbuffer used by tests. */
	bool is_window;
};

struct gles_device {
	EGLDisplay display;
	EGLConfig config;
	EGLContext context;
	EGLSurface surface;
	/* The swapchain currently bound by obs_display; present() swaps it when
	 * it belongs to an Android window. Not owned here. */
	struct gles_swapchain *cur_swapchain;
	uint32_t width;
	uint32_t height;

	enum gs_color_space color_space;
	struct matrix4 proj;
	struct matrix4 proj_stack[8];
	size_t proj_stack_len;
	struct matrix4 cur_view;
	struct matrix4 cur_viewproj;

	struct gs_rect viewport;
	struct gs_rect scissor;
	bool scissor_enabled;
	bool scissor_valid;

	gs_texture_t *cur_render_target;
	gs_zstencil_t *cur_zstencil;
	gs_vertbuffer_t *cur_vertbuffer;
	gs_indexbuffer_t *cur_indexbuffer;
	gs_shader_t *cur_vertex_shader;
	gs_shader_t *cur_pixel_shader;
	struct gles_program *first_program;
	struct gles_program *cur_program;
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
	GLint max_attribs;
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
gs_samplerstate_t *device_samplerstate_create(gs_device_t *device,
					      const struct gs_sampler_info *info);
void gs_samplerstate_destroy(gs_samplerstate_t *samplerstate);
void device_load_texture(gs_device_t *device, gs_texture_t *tex, int unit);
void device_load_texture_srgb(gs_device_t *device, gs_texture_t *tex, int unit);

/* unsupported.c */
gs_texture_t *gles_cubetexture_create(gs_device_t *device, uint32_t size,
				      enum gs_color_format color_format, uint32_t levels,
				      const uint8_t **data, uint32_t flags);
gs_texture_t *gles_voltexture_create(gs_device_t *device, uint32_t width, uint32_t height, uint32_t depth,
				     enum gs_color_format color_format, uint32_t levels,
				     const uint8_t *const *data, uint32_t flags);
gs_timer_t *gles_timer_create(gs_device_t *device);
gs_timer_range_t *gles_timer_range_create(gs_device_t *device);

/* shader.c */
struct gles_program *gs_program_create(struct gles_device *device);
void gs_program_destroy(struct gles_program *program);
void program_update_params(struct gles_program *program);
