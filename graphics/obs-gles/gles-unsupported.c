/*
 * libobs-gles: the parts of the gs_* contract this slice does not implement.
 *
 * libobs resolves every import in graphics/graphics-imports.c with dlsym and
 * refuses to load the module if one is missing, so the sane stub exports the
 * symbol and then fails in a way that names what is unavailable. Each of these
 * returns NULL / zero / does nothing; libobs treats that as "unsupported" and
 * the caller (effect parser, timer, capture path) gets a normal failure path
 * instead of a missing symbol at load time.
 *
 * Not implemented yet: cube and volume textures, shaders and effects, GPU
 * timers, dmabuf/DRM import, sync objects and X11 pixmaps.
 */

#include <string.h>

#include <util/base.h>

#include "gles-device.h"

/* ------------------------------------------------------------------------- */
/* Cube and volume textures                                                  */

gs_texture_t *device_cubetexture_create(gs_device_t *device, uint32_t size,
					enum gs_color_format color_format,
					uint32_t levels, const uint8_t **data,
					uint32_t flags)
{
	UNUSED_PARAMETER(device);
	UNUSED_PARAMETER(size);
	UNUSED_PARAMETER(color_format);
	UNUSED_PARAMETER(levels);
	UNUSED_PARAMETER(data);
	UNUSED_PARAMETER(flags);
	blog(LOG_ERROR, "libobs-gles: cube textures are not implemented");
	return NULL;
}

void gs_cubetexture_destroy(gs_texture_t *cubetex)
{
	UNUSED_PARAMETER(cubetex);
}

uint32_t gs_cubetexture_get_size(const gs_texture_t *cubetex)
{
	UNUSED_PARAMETER(cubetex);
	return 0;
}

enum gs_color_format gs_cubetexture_get_color_format(const gs_texture_t *cubetex)
{
	UNUSED_PARAMETER(cubetex);
	return GS_UNKNOWN;
}

gs_texture_t *device_voltexture_create(gs_device_t *device, uint32_t width,
				       uint32_t height, uint32_t depth,
				       enum gs_color_format color_format,
				       uint32_t levels,
				       const uint8_t *const *data, uint32_t flags)
{
	UNUSED_PARAMETER(device);
	UNUSED_PARAMETER(width);
	UNUSED_PARAMETER(height);
	UNUSED_PARAMETER(depth);
	UNUSED_PARAMETER(color_format);
	UNUSED_PARAMETER(levels);
	UNUSED_PARAMETER(data);
	UNUSED_PARAMETER(flags);
	blog(LOG_ERROR, "libobs-gles: volume textures are not implemented");
	return NULL;
}

void gs_voltexture_destroy(gs_texture_t *voltex)
{
	UNUSED_PARAMETER(voltex);
}

uint32_t gs_voltexture_get_width(const gs_texture_t *voltex)
{
	UNUSED_PARAMETER(voltex);
	return 0;
}

uint32_t gs_voltexture_get_height(const gs_texture_t *voltex)
{
	UNUSED_PARAMETER(voltex);
	return 0;
}

uint32_t gs_voltexture_get_depth(const gs_texture_t *voltex)
{
	UNUSED_PARAMETER(voltex);
	return 0;
}

enum gs_color_format gs_voltexture_get_color_format(const gs_texture_t *voltex)
{
	UNUSED_PARAMETER(voltex);
	return GS_UNKNOWN;
}

/* ------------------------------------------------------------------------- */
/* Shaders and effects                                                       */

static gs_shader_t *gles_shader_not_implemented(const char *file, char **error_string)
{
	if (error_string) {
		struct dstr str = {0};

		dstr_cat(&str, "libobs-gles: shaders are not implemented yet");
		if (file)
			dstr_catf(&str, " (file '%s')", file);
		*error_string = str.array;
	}
	return NULL;
}

gs_shader_t *device_vertexshader_create(gs_device_t *device, const char *shader,
					const char *file, char **error_string)
{
	UNUSED_PARAMETER(device);
	UNUSED_PARAMETER(shader);
	return gles_shader_not_implemented(file, error_string);
}

gs_shader_t *device_pixelshader_create(gs_device_t *device, const char *shader,
				       const char *file, char **error_string)
{
	UNUSED_PARAMETER(device);
	UNUSED_PARAMETER(shader);
	return gles_shader_not_implemented(file, error_string);
}

void gs_shader_destroy(gs_shader_t *shader)
{
	UNUSED_PARAMETER(shader);
}

int gs_shader_get_num_params(const gs_shader_t *shader)
{
	UNUSED_PARAMETER(shader);
	return 0;
}

gs_sparam_t *gs_shader_get_param_by_idx(gs_shader_t *shader, uint32_t param)
{
	UNUSED_PARAMETER(shader);
	UNUSED_PARAMETER(param);
	return NULL;
}

gs_sparam_t *gs_shader_get_param_by_name(gs_shader_t *shader, const char *name)
{
	UNUSED_PARAMETER(shader);
	UNUSED_PARAMETER(name);
	return NULL;
}

gs_sparam_t *gs_shader_get_viewproj_matrix(const gs_shader_t *shader)
{
	UNUSED_PARAMETER(shader);
	return NULL;
}

gs_sparam_t *gs_shader_get_world_matrix(const gs_shader_t *shader)
{
	UNUSED_PARAMETER(shader);
	return NULL;
}

void gs_shader_get_param_info(const gs_sparam_t *param, struct gs_shader_param_info *info)
{
	UNUSED_PARAMETER(param);
	if (info)
		memset(info, 0, sizeof(*info));
}

void gs_shader_set_bool(gs_sparam_t *param, bool val)
{
	UNUSED_PARAMETER(param);
	UNUSED_PARAMETER(val);
}

void gs_shader_set_float(gs_sparam_t *param, float val)
{
	UNUSED_PARAMETER(param);
	UNUSED_PARAMETER(val);
}

void gs_shader_set_int(gs_sparam_t *param, int val)
{
	UNUSED_PARAMETER(param);
	UNUSED_PARAMETER(val);
}

void gs_shader_set_matrix3(gs_sparam_t *param, const struct matrix3 *val)
{
	UNUSED_PARAMETER(param);
	UNUSED_PARAMETER(val);
}

void gs_shader_set_matrix4(gs_sparam_t *param, const struct matrix4 *val)
{
	UNUSED_PARAMETER(param);
	UNUSED_PARAMETER(val);
}

void gs_shader_set_vec2(gs_sparam_t *param, const struct vec2 *val)
{
	UNUSED_PARAMETER(param);
	UNUSED_PARAMETER(val);
}

void gs_shader_set_vec3(gs_sparam_t *param, const struct vec3 *val)
{
	UNUSED_PARAMETER(param);
	UNUSED_PARAMETER(val);
}

void gs_shader_set_vec4(gs_sparam_t *param, const struct vec4 *val)
{
	UNUSED_PARAMETER(param);
	UNUSED_PARAMETER(val);
}

void gs_shader_set_texture(gs_sparam_t *param, gs_texture_t *val)
{
	UNUSED_PARAMETER(param);
	UNUSED_PARAMETER(val);
}

void gs_shader_set_val(gs_sparam_t *param, const void *val, size_t size)
{
	UNUSED_PARAMETER(param);
	UNUSED_PARAMETER(val);
	UNUSED_PARAMETER(size);
}

void gs_shader_set_default(gs_sparam_t *param)
{
	UNUSED_PARAMETER(param);
}

void gs_shader_set_next_sampler(gs_sparam_t *param, gs_samplerstate_t *sampler)
{
	UNUSED_PARAMETER(param);
	UNUSED_PARAMETER(sampler);
}

/* ------------------------------------------------------------------------- */
/* GPU timers                                                                */

gs_timer_t *device_timer_create(gs_device_t *device)
{
	UNUSED_PARAMETER(device);
	return NULL;
}

gs_timer_range_t *device_timer_range_create(gs_device_t *device)
{
	UNUSED_PARAMETER(device);
	return NULL;
}

void gs_timer_destroy(gs_timer_t *timer)
{
	UNUSED_PARAMETER(timer);
}

void gs_timer_begin(gs_timer_t *timer)
{
	UNUSED_PARAMETER(timer);
}

void gs_timer_end(gs_timer_t *timer)
{
	UNUSED_PARAMETER(timer);
}

bool gs_timer_get_data(gs_timer_t *timer, uint64_t *ticks)
{
	UNUSED_PARAMETER(timer);
	if (ticks)
		*ticks = 0;
	return false;
}

void gs_timer_range_destroy(gs_timer_range_t *timer)
{
	UNUSED_PARAMETER(timer);
}

void gs_timer_range_begin(gs_timer_range_t *range)
{
	UNUSED_PARAMETER(range);
}

void gs_timer_range_end(gs_timer_range_t *range)
{
	UNUSED_PARAMETER(range);
}

bool gs_timer_range_get_data(gs_timer_range_t *range, bool *disjoint,
			     uint64_t *frequency)
{
	UNUSED_PARAMETER(range);
	if (disjoint)
		*disjoint = true;
	if (frequency)
		*frequency = 0;
	return false;
}

/* ------------------------------------------------------------------------- */
/* Linux dmabuf, pixmap and sync imports                                     */

gs_texture_t *device_texture_create_from_dmabuf(gs_device_t *device,
						unsigned int width,
						unsigned int height,
						uint32_t drm_format,
						enum gs_color_format color_format,
						uint32_t n_planes, const int *fds,
						const uint32_t *strides,
						const uint32_t *offsets,
						const uint64_t *modifiers)
{
	UNUSED_PARAMETER(device);
	UNUSED_PARAMETER(width);
	UNUSED_PARAMETER(height);
	UNUSED_PARAMETER(drm_format);
	UNUSED_PARAMETER(color_format);
	UNUSED_PARAMETER(n_planes);
	UNUSED_PARAMETER(fds);
	UNUSED_PARAMETER(strides);
	UNUSED_PARAMETER(offsets);
	UNUSED_PARAMETER(modifiers);
	blog(LOG_ERROR, "libobs-gles: dmabuf import is not implemented");
	return NULL;
}

bool device_query_dmabuf_capabilities(gs_device_t *device,
				      enum gs_dmabuf_flags *gs_dmabuf_flags,
				      uint32_t **drm_formats, size_t *n_formats)
{
	UNUSED_PARAMETER(device);
	if (gs_dmabuf_flags)
		*gs_dmabuf_flags = GS_DMABUF_FLAG_NONE;
	if (drm_formats)
		*drm_formats = NULL;
	if (n_formats)
		*n_formats = 0;
	return false;
}

bool device_query_dmabuf_modifiers_for_format(gs_device_t *device,
					     uint32_t drm_format,
					     uint64_t **modifiers,
					     size_t *n_modifiers)
{
	UNUSED_PARAMETER(device);
	UNUSED_PARAMETER(drm_format);
	if (modifiers)
		*modifiers = NULL;
	if (n_modifiers)
		*n_modifiers = 0;
	return false;
}

gs_texture_t *device_texture_create_from_pixmap(gs_device_t *device,
						uint32_t width,
						uint32_t height,
						enum gs_color_format color_format,
						uint32_t target, void *pixmap)
{
	UNUSED_PARAMETER(device);
	UNUSED_PARAMETER(width);
	UNUSED_PARAMETER(height);
	UNUSED_PARAMETER(color_format);
	UNUSED_PARAMETER(target);
	UNUSED_PARAMETER(pixmap);
	blog(LOG_ERROR, "libobs-gles: X11 pixmap import is not implemented");
	return NULL;
}

bool device_query_sync_capabilities(gs_device_t *device)
{
	UNUSED_PARAMETER(device);
	return false;
}

gs_sync_t *device_sync_create(gs_device_t *device)
{
	UNUSED_PARAMETER(device);
	return NULL;
}

gs_sync_t *device_sync_create_from_syncobj_timeline_point(gs_device_t *device,
							  int syncobj_fd,
							  uint64_t timeline_point)
{
	UNUSED_PARAMETER(device);
	UNUSED_PARAMETER(syncobj_fd);
	UNUSED_PARAMETER(timeline_point);
	return NULL;
}

void device_sync_destroy(gs_device_t *device, gs_sync_t *sync)
{
	UNUSED_PARAMETER(device);
	UNUSED_PARAMETER(sync);
}

bool device_sync_export_syncobj_timeline_point(gs_device_t *device,
					       gs_sync_t *sync,
					       int syncobj_fd,
					       uint64_t timeline_point)
{
	UNUSED_PARAMETER(device);
	UNUSED_PARAMETER(sync);
	UNUSED_PARAMETER(syncobj_fd);
	UNUSED_PARAMETER(timeline_point);
	return false;
}

bool device_sync_signal_syncobj_timeline_point(gs_device_t *device,
					       int syncobj_fd,
					       uint64_t timeline_point)
{
	UNUSED_PARAMETER(device);
	UNUSED_PARAMETER(syncobj_fd);
	UNUSED_PARAMETER(timeline_point);
	return false;
}

bool device_sync_wait(gs_device_t *device, gs_sync_t *sync)
{
	UNUSED_PARAMETER(device);
	UNUSED_PARAMETER(sync);
	return false;
}
