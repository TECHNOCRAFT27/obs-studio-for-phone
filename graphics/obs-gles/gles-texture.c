/*
 * libobs-gles textures, stage surfaces, samplers, buffers and zstencils.
 *
 * Everything here is the GLES3 translation of the gs_* contract. Two deliberate
 * limitations for this slice:
 *   - BGRA/BGRX are stored as RGBA8. GLES3 has no BGRA upload format, so red
 *     and blue are swapped by the CPU on upload (and swapped back when pixels
 *     are read out through gs_texture_map or a stage surface);
 *   - texture map/unmap uses readback + upload, because GLES has no
 *     glGetTexImage. It is correct, not fast, and only used for dynamic
 *     textures.
 */

#include <string.h>

#include <util/base.h>

#include "gles-device.h"

/* From EXT_texture_norm16, not in the GLES3 core header. */
#ifndef GL_R16
#define GL_R16 0x822A
#endif

GLenum gles_convert_format(enum gs_color_format format)
{
	switch (format) {
	case GS_A8:
	case GS_R8:
	case GS_R16:
		return GL_RED;
	case GS_R8G8:
		return GL_RG;
	case GS_RGBA:
	case GS_BGRX:
	case GS_BGRA:
		return GL_RGBA;
	case GS_RGBA16F:
	case GS_RGBA32F:
		return GL_RGBA;
	case GS_R16F:
	case GS_R32F:
		return GL_RED;
	default:
		return GL_RGBA;
	}
}

GLenum gles_convert_internal_format(enum gs_color_format format)
{
	switch (format) {
	case GS_A8:
	case GS_R8:
		return GL_R8;
	case GS_R16:
		return GL_R16;
	case GS_R8G8:
		return GL_RG8;
	case GS_RGBA:
	case GS_BGRX:
	case GS_BGRA:
		return GL_RGBA8;
	case GS_RGBA16F:
		return GL_RGBA16F;
	case GS_RGBA32F:
		return GL_RGBA32F;
	case GS_R16F:
		return GL_R16F;
	case GS_R32F:
		return GL_R32F;
	default:
		return GL_RGBA8;
	}
}

GLenum gles_convert_type(enum gs_color_format format)
{
	switch (format) {
	case GS_RGBA16F:
	case GS_R16F:
		return GL_HALF_FLOAT;
	case GS_RGBA32F:
	case GS_R32F:
		return GL_FLOAT;
	default:
		return GL_UNSIGNED_BYTE;
	}
}

uint32_t gles_format_bpp(enum gs_color_format format)
{
	switch (format) {
	case GS_A8:
	case GS_R8:
		return 1;
	case GS_R16:
	case GS_R8G8:
		return 2;
	case GS_RGBA:
	case GS_BGRX:
	case GS_BGRA:
		return 4;
	case GS_RGBA16F:
	case GS_R16F:
		return 8;
	case GS_RGBA32F:
	case GS_R32F:
		return 16;
	default:
		return 4;
	}
}

static bool format_is_supported(enum gs_color_format format)
{
	switch (format) {
	case GS_A8:
	case GS_R8:
	case GS_R8G8:
	case GS_RGBA:
	case GS_BGRX:
	case GS_BGRA:
	case GS_RGBA16F:
	case GS_RGBA32F:
		return true;
	default:
		return false;
	}
}

/* GLES3 has no BGRA upload format, so BGRA/BGRX textures are stored as RGBA8
 * and red/blue are exchanged on the way in and out. */
static bool format_is_bgr(enum gs_color_format format)
{
	return format == GS_BGRA || format == GS_BGRX;
}

static void swizzle_rb(uint8_t *data, size_t pixels)
{
	for (size_t i = 0; i < pixels; i++, data += 4) {
		uint8_t b = data[0];
		data[0] = data[2];
		data[2] = b;
	}
}

/* Returns an owned RGBA copy of BGR(A) pixel data. */
static uint8_t *swizzle_copy(const uint8_t *src, size_t pixels)
{
	uint8_t *copy = bmalloc(pixels ? pixels * 4 : 1);

	memcpy(copy, src, pixels * 4);
	swizzle_rb(copy, pixels);
	return copy;
}

gs_texture_t *gles_texture_create_2d(gs_device_t *device, uint32_t width,
				     uint32_t height,
				     enum gs_color_format color_format,
				     uint32_t levels, const uint8_t **data,
				     uint32_t flags)
{
	struct gles_texture *tex;
	GLint prev = 0;
	bool swizzle;

	UNUSED_PARAMETER(device);

	if (width == 0 || height == 0)
		return NULL;
	if (!format_is_supported(color_format)) {
		blog(LOG_ERROR,
		     "libobs-gles: texture format %d is not implemented yet",
		     (int)color_format);
		return NULL;
	}

	swizzle = format_is_bgr(color_format);

	tex = bzalloc(sizeof(*tex));
	tex->width = width;
	tex->height = height;
	tex->format = color_format;
	tex->gl_format = gles_convert_format(color_format);
	tex->gl_internal_format = gles_convert_internal_format(color_format);
	tex->gl_type = gles_convert_type(color_format);
	tex->levels = levels ? levels : 1;
	tex->is_dynamic = (flags & GS_DYNAMIC) != 0;

	glGetIntegerv(GL_TEXTURE_BINDING_2D, &prev);
	glGenTextures(1, &tex->tex);
	glBindTexture(GL_TEXTURE_2D, tex->tex);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

	if (tex->levels > 1) {
		glTexStorage2D(GL_TEXTURE_2D, (GLsizei)tex->levels,
			       tex->gl_internal_format, (GLsizei)width,
			       (GLsizei)height);
	} else if (data && swizzle) {
		uint8_t *tmp = swizzle_copy(data[0], (size_t)width * height);

		glTexImage2D(GL_TEXTURE_2D, 0, (GLint)tex->gl_internal_format,
			     (GLsizei)width, (GLsizei)height, 0,
			     tex->gl_format, tex->gl_type, tmp);
		bfree(tmp);
	} else {
		glTexImage2D(GL_TEXTURE_2D, 0, (GLint)tex->gl_internal_format,
			     (GLsizei)width, (GLsizei)height, 0,
			     tex->gl_format, tex->gl_type,
			     data ? data[0] : NULL);
	}

	if (glGetError() != GL_NO_ERROR) {
		glBindTexture(GL_TEXTURE_2D, (GLuint)prev);
		glDeleteTextures(1, &tex->tex);
		bfree(tex);
		blog(LOG_ERROR, "libobs-gles: texture upload failed");
		return NULL;
	}

	if (data && tex->levels > 1) {
		for (uint32_t i = 0; i < tex->levels && data[i]; i++) {
			uint32_t w = width >> i;
			uint32_t h = height >> i;
			uint8_t *tmp = NULL;
			const uint8_t *src = data[i];

			if (swizzle) {
				tmp = swizzle_copy(src, (size_t)w * h);
				src = tmp;
			}

			glTexSubImage2D(GL_TEXTURE_2D, (GLint)i, 0, 0,
					(GLsizei)w, (GLsizei)h, tex->gl_format,
					tex->gl_type, src);
			bfree(tmp);
		}
	}

	glBindTexture(GL_TEXTURE_2D, (GLuint)prev);
	return (gs_texture_t *)tex;
}

gs_texture_t *device_texture_create(gs_device_t *device, uint32_t width,
				    uint32_t height,
				    enum gs_color_format color_format,
				    uint32_t levels, const uint8_t **data,
				    uint32_t flags)
{
	return gles_texture_create_2d(device, width, height, color_format, levels,
				      data, flags);
}

void gles_texture_destroy(gs_texture_t *texture)
{
	struct gles_texture *tex = (struct gles_texture *)texture;

	if (!tex)
		return;

	if (tex->fbo)
		glDeleteFramebuffers(1, &tex->fbo);
	if (tex->tex)
		glDeleteTextures(1, &tex->tex);
	bfree(tex->map_buffer);
	bfree(tex);
}

void gs_texture_destroy(gs_texture_t *texture)
{
	gles_texture_destroy(texture);
}

uint32_t gs_texture_get_width(const gs_texture_t *texture)
{
	return texture ? ((const struct gles_texture *)texture)->width : 0;
}

uint32_t gs_texture_get_height(const gs_texture_t *texture)
{
	return texture ? ((const struct gles_texture *)texture)->height : 0;
}

enum gs_color_format gs_texture_get_color_format(const gs_texture_t *texture)
{
	return texture ? ((const struct gles_texture *)texture)->format
		       : GS_UNKNOWN;
}

bool gs_texture_is_rect(const gs_texture_t *texture)
{
	UNUSED_PARAMETER(texture);
	return false;
}

void *gs_texture_get_obj(gs_texture_t *texture)
{
	struct gles_texture *tex = (struct gles_texture *)texture;

	return tex ? (void *)(uintptr_t)tex->tex : NULL;
}

enum gs_texture_type device_get_texture_type(const gs_texture_t *texture)
{
	UNUSED_PARAMETER(texture);
	return GS_TEXTURE_2D;
}

bool gles_texture_bind_fbo(struct gles_texture *tex)
{
	GLint prev = 0;

	if (!tex)
		return false;

	if (!tex->fbo) {
		glGenFramebuffers(1, &tex->fbo);
		glBindFramebuffer(GL_FRAMEBUFFER, tex->fbo);
		glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
				       GL_TEXTURE_2D, tex->tex, 0);
	} else {
		glBindFramebuffer(GL_FRAMEBUFFER, tex->fbo);
	}

	if (glCheckFramebufferStatus(GL_FRAMEBUFFER) !=
	    GL_FRAMEBUFFER_COMPLETE) {
		blog(LOG_ERROR, "libobs-gles: incomplete framebuffer for %ux%u",
		     tex->width, tex->height);
		glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)prev);
		return false;
	}

	tex->is_render_target = true;
	return true;
}

bool gs_texture_map(gs_texture_t *texture, uint8_t **ptr, uint32_t *linesize)
{
	struct gles_texture *tex = (struct gles_texture *)texture;
	uint32_t bpp;
	GLint prev_fbo = 0;

	if (!tex || !ptr)
		return false;

	bpp = gles_format_bpp(tex->format);
	tex->map_linesize = tex->width * bpp;
	tex->map_buffer = bmalloc((size_t)tex->map_linesize * tex->height);

	glGetIntegerv(GL_FRAMEBUFFER_BINDING, &prev_fbo);
	if (!gles_texture_bind_fbo(tex)) {
		bfree(tex->map_buffer);
		tex->map_buffer = NULL;
		return false;
	}

	glPixelStorei(GL_PACK_ALIGNMENT, 1);
	glReadPixels(0, 0, (GLsizei)tex->width, (GLsizei)tex->height,
		     tex->gl_format, tex->gl_type, tex->map_buffer);
	glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)prev_fbo);

	/* Pixels live on the GPU as RGBA8; hand BGRA back to the caller. */
	if (format_is_bgr(tex->format))
		swizzle_rb(tex->map_buffer, (size_t)tex->width * tex->height);

	*ptr = tex->map_buffer;
	if (linesize)
		*linesize = tex->map_linesize;
	return true;
}

void gs_texture_unmap(gs_texture_t *texture)
{
	struct gles_texture *tex = (struct gles_texture *)texture;
	GLint prev = 0;

	if (!tex || !tex->map_buffer)
		return;

	glGetIntegerv(GL_TEXTURE_BINDING_2D, &prev);
	glBindTexture(GL_TEXTURE_2D, tex->tex);
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
	/* map handed out BGRA, upload wants the stored RGBA order. */
	if (format_is_bgr(tex->format))
		swizzle_rb(tex->map_buffer, (size_t)tex->width * tex->height);
	glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, (GLsizei)tex->width,
			(GLsizei)tex->height, tex->gl_format, tex->gl_type,
			tex->map_buffer);
	glBindTexture(GL_TEXTURE_2D, (GLuint)prev);

	bfree(tex->map_buffer);
	tex->map_buffer = NULL;
	tex->map_linesize = 0;
}

/* ------------------------------------------------------------------------- */
/* Stage surfaces                                                            */

gs_stagesurf_t *device_stagesurface_create(gs_device_t *device, uint32_t width,
					   uint32_t height,
					   enum gs_color_format color_format)
{
	struct gles_stagesurf *stage;
	GLsizeiptr size;

	UNUSED_PARAMETER(device);

	if (width == 0 || height == 0)
		return NULL;

	stage = bzalloc(sizeof(*stage));
	stage->width = width;
	stage->height = height;
	stage->format = color_format;
	stage->bytes_per_pixel = gles_format_bpp(color_format);
	stage->map_linesize = width * stage->bytes_per_pixel;

	size = (GLsizeiptr)stage->map_linesize * height;
	glGenBuffers(1, &stage->pack_buffer);
	glBindBuffer(GL_PIXEL_PACK_BUFFER, stage->pack_buffer);
	glBufferData(GL_PIXEL_PACK_BUFFER, size, NULL, GL_STREAM_READ);
	glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);

	if (glGetError() != GL_NO_ERROR) {
		glDeleteBuffers(1, &stage->pack_buffer);
		bfree(stage);
		blog(LOG_ERROR, "libobs-gles: stage buffer alloc failed");
		return NULL;
	}
	return (gs_stagesurf_t *)stage;
}

void gs_stagesurface_destroy(gs_stagesurf_t *stagesurf)
{
	struct gles_stagesurf *stage = (struct gles_stagesurf *)stagesurf;

	if (!stage)
		return;
	if (stage->pack_buffer)
		glDeleteBuffers(1, &stage->pack_buffer);
	/* map_buffer is a borrowed GL mapping (see gs_stagesurface_map),
	 * never owned storage: nothing to free. Callers unmap before
	 * destroying, per the libobs stagesurface contract. */
	bfree(stage);
}

uint32_t gs_stagesurface_get_width(const gs_stagesurf_t *stagesurf)
{
	return stagesurf ? ((const struct gles_stagesurf *)stagesurf)->width : 0;
}

uint32_t gs_stagesurface_get_height(const gs_stagesurf_t *stagesurf)
{
	return stagesurf ? ((const struct gles_stagesurf *)stagesurf)->height : 0;
}

enum gs_color_format gs_stagesurface_get_color_format(const gs_stagesurf_t *stagesurf)
{
	return stagesurf ? ((const struct gles_stagesurf *)stagesurf)->format
			 : GS_UNKNOWN;
}

bool gs_stagesurface_map(gs_stagesurf_t *stagesurf, uint8_t **data,
			 uint32_t *linesize)
{
	struct gles_stagesurf *stage = (struct gles_stagesurf *)stagesurf;
	uint8_t *ptr;
	size_t size;

	if (!stage || !data)
		return false;

	size = (size_t)stage->map_linesize * stage->height;
	glBindBuffer(GL_PIXEL_PACK_BUFFER, stage->pack_buffer);
	ptr = (uint8_t *)glMapBufferRange(GL_PIXEL_PACK_BUFFER, 0,
					 (GLsizeiptr)size, GL_MAP_READ_BIT);
	glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);

	if (!ptr) {
		blog(LOG_ERROR, "libobs-gles: could not map stage buffer");
		return false;
	}

	/* Hand out the PBO mapping itself (valid until unmap, as in
	 * upstream gl-stagesurf) instead of copying the frame into a CPU
	 * buffer. map_buffer only records the borrowed mapping so unmap
	 * knows one is live; it is never freed. The mapping is per buffer
	 * object, so unbinding the pack target here does not disturb it. */
	stage->map_buffer = ptr;

	/* Staged pixels are the GPU's RGBA8 bytes; BGRA callers expect BGR.
	 * Swizzled in place while mapped; the next stage (glReadPixels)
	 * overwrites the buffer wholesale before any remap. */
	if (format_is_bgr(stage->format))
		swizzle_rb(ptr, (size_t)stage->width * stage->height);

	*data = ptr;
	if (linesize)
		*linesize = stage->map_linesize;
	return true;
}

void gs_stagesurface_unmap(gs_stagesurf_t *stagesurf)
{
	struct gles_stagesurf *stage = (struct gles_stagesurf *)stagesurf;

	if (!stage || !stage->map_buffer)
		return;

	glBindBuffer(GL_PIXEL_PACK_BUFFER, stage->pack_buffer);
	glUnmapBuffer(GL_PIXEL_PACK_BUFFER);
	glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
	stage->map_buffer = NULL;
}

/* ------------------------------------------------------------------------- */
/* Samplers                                                                  */

static GLenum gles_address_mode(enum gs_address_mode mode)
{
	switch (mode) {
	case GS_ADDRESS_CLAMP:
		return GL_CLAMP_TO_EDGE;
	case GS_ADDRESS_WRAP:
		return GL_REPEAT;
	case GS_ADDRESS_MIRROR:
		return GL_MIRRORED_REPEAT;
	case GS_ADDRESS_BORDER:
		/* GLES has no clamped-to-border sampler state. */
		return GL_CLAMP_TO_EDGE;
	default:
		return GL_CLAMP_TO_EDGE;
	}
}

static GLenum gles_filter(enum gs_sample_filter filter, bool mip)
{
	switch (filter) {
	case GS_FILTER_POINT:
		return mip ? GL_NEAREST_MIPMAP_NEAREST : GL_NEAREST;
	case GS_FILTER_LINEAR:
		return mip ? GL_LINEAR_MIPMAP_NEAREST : GL_LINEAR;
	case GS_FILTER_ANISOTROPIC:
	case GS_FILTER_MIN_MAG_POINT_MIP_LINEAR:
	case GS_FILTER_MIN_POINT_MAG_LINEAR_MIP_POINT:
	case GS_FILTER_MIN_POINT_MAG_MIP_LINEAR:
	case GS_FILTER_MIN_LINEAR_MAG_MIP_POINT:
	case GS_FILTER_MIN_LINEAR_MAG_POINT_MIP_LINEAR:
	case GS_FILTER_MIN_MAG_LINEAR_MIP_POINT:
		return mip ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR;
	default:
		return mip ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR;
	}
}

gs_samplerstate_t *device_samplerstate_create(gs_device_t *device,
					      const struct gs_sampler_info *info)
{
	struct gles_sampler *sampler;

	UNUSED_PARAMETER(device);

	if (!info)
		return NULL;

	sampler = bzalloc(sizeof(*sampler));
	glGenSamplers(1, &sampler->sampler);
	glSamplerParameteri(sampler->sampler, GL_TEXTURE_WRAP_S,
			    (GLint)gles_address_mode(info->address_u));
	glSamplerParameteri(sampler->sampler, GL_TEXTURE_WRAP_T,
			    (GLint)gles_address_mode(info->address_v));
	glSamplerParameteri(sampler->sampler, GL_TEXTURE_MIN_FILTER,
			    (GLint)gles_filter(info->filter, true));
	glSamplerParameteri(sampler->sampler, GL_TEXTURE_MAG_FILTER,
			    (GLint)gles_filter(info->filter, false));

	if (glGetError() != GL_NO_ERROR) {
		glDeleteSamplers(1, &sampler->sampler);
		bfree(sampler);
		return NULL;
	}
	return (gs_samplerstate_t *)sampler;
}

void gs_samplerstate_destroy(gs_samplerstate_t *samplerstate)
{
	struct gles_sampler *sampler = (struct gles_sampler *)samplerstate;

	if (!sampler)
		return;
	glDeleteSamplers(1, &sampler->sampler);
	bfree(sampler);
}

/* ------------------------------------------------------------------------- */
/* Z-stencils                                                                */

gs_zstencil_t *device_zstencil_create(gs_device_t *device, uint32_t width,
				      uint32_t height,
				      enum gs_zstencil_format format)
{
	struct gles_zstencil *zs;

	UNUSED_PARAMETER(device);

	zs = bzalloc(sizeof(*zs));
	zs->format = format;
	zs->width = width;
	zs->height = height;

	glGenRenderbuffers(1, &zs->renderbuffer);
	glBindRenderbuffer(GL_RENDERBUFFER, zs->renderbuffer);
	glRenderbufferStorage(GL_RENDERBUFFER,
			      format == GS_ZS_NONE ? GL_DEPTH_COMPONENT16
						    : GL_DEPTH24_STENCIL8,
			      (GLsizei)width, (GLsizei)height);
	glBindRenderbuffer(GL_RENDERBUFFER, 0);

	if (glGetError() != GL_NO_ERROR) {
		glDeleteRenderbuffers(1, &zs->renderbuffer);
		bfree(zs);
		return NULL;
	}
	return (gs_zstencil_t *)zs;
}

void gs_zstencil_destroy(gs_zstencil_t *zstencil)
{
	struct gles_zstencil *zs = (struct gles_zstencil *)zstencil;

	if (!zs)
		return;
	glDeleteRenderbuffers(1, &zs->renderbuffer);
	bfree(zs);
}

/* ------------------------------------------------------------------------- */
/* Vertex and index buffers                                                  */

static struct gs_vb_data *vbdata_copy(const struct gs_vb_data *src)
{
	struct gs_vb_data *dst = gs_vbdata_create();

	if (!src)
		return dst;

	dst->num = src->num;
	dst->num_tex = src->num_tex;

	if (src->num) {
		dst->points = bmalloc(sizeof(struct vec3) * src->num);
		memcpy(dst->points, src->points, sizeof(struct vec3) * src->num);
	}
	if (src->normals) {
		dst->normals = bmalloc(sizeof(struct vec3) * src->num);
		memcpy(dst->normals, src->normals,
		       sizeof(struct vec3) * src->num);
	}
	if (src->tangents) {
		dst->tangents = bmalloc(sizeof(struct vec3) * src->num);
		memcpy(dst->tangents, src->tangents,
		       sizeof(struct vec3) * src->num);
	}
	if (src->colors) {
		dst->colors = bmalloc(sizeof(uint32_t) * src->num);
		memcpy(dst->colors, src->colors,
		       sizeof(uint32_t) * src->num);
	}
	if (src->num_tex) {
		dst->tvarray = bzalloc(sizeof(struct gs_tvertarray) *
				       src->num_tex);
		for (size_t i = 0; i < src->num_tex; i++) {
			dst->tvarray[i].width = src->tvarray[i].width;
			if (src->tvarray[i].array && src->num &&
			    src->tvarray[i].width) {
				size_t bytes = sizeof(float) *
					       src->tvarray[i].width * src->num;
				dst->tvarray[i].array = bmalloc(bytes);
				memcpy(dst->tvarray[i].array,
				       src->tvarray[i].array, bytes);
			}
		}
	}
	return dst;
}

static size_t vbdata_size(const struct gs_vb_data *data)
{
	size_t stride = sizeof(struct vec3);
	size_t size;

	if (!data)
		return 0;

	if (data->normals)
		stride += sizeof(struct vec3);
	if (data->tangents)
		stride += sizeof(struct vec3);
	if (data->colors)
		stride += sizeof(uint32_t);
	for (size_t i = 0; i < data->num_tex; i++)
		stride += sizeof(float) * data->tvarray[i].width;

	size = stride * data->num;
	return size;
}

/* Interleaved copy of the vertex data, in the attribute order above. */
static bool vbdata_pack(const struct gs_vb_data *data, uint8_t *out)
{
	uint8_t *p = out;

	for (size_t i = 0; i < data->num; i++) {
		memcpy(p, &data->points[i], sizeof(struct vec3));
		p += sizeof(struct vec3);
		if (data->normals) {
			memcpy(p, &data->normals[i], sizeof(struct vec3));
			p += sizeof(struct vec3);
		}
		if (data->tangents) {
			memcpy(p, &data->tangents[i], sizeof(struct vec3));
			p += sizeof(struct vec3);
		}
		if (data->colors) {
			memcpy(p, &data->colors[i], sizeof(uint32_t));
			p += sizeof(uint32_t);
		}
		for (size_t t = 0; t < data->num_tex; t++) {
			uint32_t width = data->tvarray[t].width;
			float *uv = (float *)data->tvarray[t].array +
				    (i * width);
			memcpy(p, uv, sizeof(float) * width);
			p += sizeof(float) * width;
		}
	}
	return true;
}

gs_vertbuffer_t *device_vertexbuffer_create(gs_device_t *device,
					    struct gs_vb_data *data,
					    uint32_t flags)
{
	struct gles_vertbuffer *vb;

	UNUSED_PARAMETER(device);

	vb = bzalloc(sizeof(*vb));
	vb->data = vbdata_copy(data);
	vb->size = vbdata_size(vb->data);
	vb->flags = flags;

	glGenBuffers(1, &vb->buffer);
	glBindBuffer(GL_ARRAY_BUFFER, vb->buffer);
	glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)vb->size, NULL,
		     flags & GS_DYNAMIC ? GL_DYNAMIC_DRAW : GL_STATIC_DRAW);

	if (vb->size) {
		uint8_t *packed = bmalloc(vb->size);
		vbdata_pack(vb->data, packed);
		glBufferSubData(GL_ARRAY_BUFFER, 0, (GLsizeiptr)vb->size,
				packed);
		bfree(packed);
	}
	glBindBuffer(GL_ARRAY_BUFFER, 0);

	if (glGetError() != GL_NO_ERROR) {
		glDeleteBuffers(1, &vb->buffer);
		gs_vbdata_destroy(vb->data);
		bfree(vb);
		return NULL;
	}
	return (gs_vertbuffer_t *)vb;
}

void gs_vertexbuffer_destroy(gs_vertbuffer_t *vertbuffer)
{
	struct gles_vertbuffer *vb = (struct gles_vertbuffer *)vertbuffer;

	if (!vb)
		return;
	if (vb->buffer)
		glDeleteBuffers(1, &vb->buffer);
	gs_vbdata_destroy(vb->data);
	bfree(vb);
}

void gs_vertexbuffer_flush(gs_vertbuffer_t *vertbuffer)
{
	struct gles_vertbuffer *vb = (struct gles_vertbuffer *)vertbuffer;
	uint8_t *packed;

	if (!vb || !vb->size)
		return;

	packed = bmalloc(vb->size);
	vbdata_pack(vb->data, packed);
	glBindBuffer(GL_ARRAY_BUFFER, vb->buffer);
	glBufferSubData(GL_ARRAY_BUFFER, 0, (GLsizeiptr)vb->size, packed);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	bfree(packed);
}

void gs_vertexbuffer_flush_direct(gs_vertbuffer_t *vertbuffer,
				  const struct gs_vb_data *data)
{
	struct gles_vertbuffer *vb = (struct gles_vertbuffer *)vertbuffer;

	if (!vb || !data)
		return;
	gs_vbdata_destroy(vb->data);
	vb->data = vbdata_copy(data);
	vb->size = vbdata_size(vb->data);
	gs_vertexbuffer_flush(vertbuffer);
}

struct gs_vb_data *gs_vertexbuffer_get_data(const gs_vertbuffer_t *vertbuffer)
{
	return vertbuffer ? ((const struct gles_vertbuffer *)vertbuffer)->data
			  : NULL;
}

gs_indexbuffer_t *device_indexbuffer_create(gs_device_t *device,
					    enum gs_index_type type,
					    void *indices, size_t num,
					    uint32_t flags)
{
	struct gles_indexbuffer *ib;
	size_t index_size = type == GS_UNSIGNED_SHORT ? 2 : 4;

	UNUSED_PARAMETER(device);

	ib = bzalloc(sizeof(*ib));
	ib->type = type;
	ib->num = num;
	ib->flags = flags;
	if (indices && num) {
		ib->indices = bmalloc(index_size * num);
		memcpy(ib->indices, indices, index_size * num);
	}

	glGenBuffers(1, &ib->buffer);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ib->buffer);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)(index_size * num),
		     indices, flags & GS_DYNAMIC ? GL_DYNAMIC_DRAW
						 : GL_STATIC_DRAW);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

	if (glGetError() != GL_NO_ERROR) {
		glDeleteBuffers(1, &ib->buffer);
		bfree(ib->indices);
		bfree(ib);
		return NULL;
	}
	return (gs_indexbuffer_t *)ib;
}

void gs_indexbuffer_destroy(gs_indexbuffer_t *indexbuffer)
{
	struct gles_indexbuffer *ib = (struct gles_indexbuffer *)indexbuffer;

	if (!ib)
		return;
	if (ib->buffer)
		glDeleteBuffers(1, &ib->buffer);
	bfree(ib->indices);
	bfree(ib);
}

void gs_indexbuffer_flush(gs_indexbuffer_t *indexbuffer)
{
	struct gles_indexbuffer *ib = (struct gles_indexbuffer *)indexbuffer;

	if (!ib || !ib->indices)
		return;
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ib->buffer);
	glBufferSubData(GL_ELEMENT_ARRAY_BUFFER, 0,
			(GLsizeiptr)((ib->type == GS_UNSIGNED_SHORT ? 2 : 4) *
				     ib->num),
			ib->indices);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
}

void gs_indexbuffer_flush_direct(gs_indexbuffer_t *indexbuffer,
				 const void *data)
{
	struct gles_indexbuffer *ib = (struct gles_indexbuffer *)indexbuffer;

	if (!ib || !data)
		return;
	memcpy(ib->indices, data,
	       (ib->type == GS_UNSIGNED_SHORT ? 2 : 4) * ib->num);
	gs_indexbuffer_flush(indexbuffer);
}

void *gs_indexbuffer_get_data(const gs_indexbuffer_t *indexbuffer)
{
	return indexbuffer ? ((const struct gles_indexbuffer *)indexbuffer)->indices
			   : NULL;
}

size_t gs_indexbuffer_get_num_indices(const gs_indexbuffer_t *indexbuffer)
{
	return indexbuffer ? ((const struct gles_indexbuffer *)indexbuffer)->num
			   : 0;
}

enum gs_index_type gs_indexbuffer_get_type(const gs_indexbuffer_t *indexbuffer)
{
	return indexbuffer ? ((const struct gles_indexbuffer *)indexbuffer)->type
			   : GS_UNSIGNED_SHORT;
}
