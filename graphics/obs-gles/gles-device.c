/*
 * libobs-gles device: EGL context, draw state, buffers and stagesurfaces.
 *
 * This module is loaded by libobs with os_dlopen(), so it must export every
 * symbol declared in <graphics/device-exports.h>. The device it creates is
 * offscreen for now: a pbuffer the size of the video canvas. Android will hand
 * in an ANativeWindow later (see gles_set_native_window).
 */

#include <stdlib.h>
#include <string.h>

#include <util/base.h>

#include "gles-device.h"

/* Not in every EGL header, but stable values from the Khronos registry. */
#ifndef EGL_PLATFORM_SURFACELESS_MESA
#define EGL_PLATFORM_SURFACELESS_MESA 0x31DD
#endif
#ifndef EGL_PLATFORM_ANDROID_KHR
#define EGL_PLATFORM_ANDROID_KHR 0x3141
#endif

/* eglGetPlatformDisplayEXT is an extension, so its typedef may be missing. */
typedef EGLDisplay (*gles_get_platform_display_fn)(EGLenum platform,
						   void *native_display,
						   const EGLint *attrib_list);

static struct gles_device *g_device;
static char g_renderer[128] = "unknown";
static char g_version[128] = "unknown";

struct gles_device *gles_device_from(gs_device_t *device)
{
	return (struct gles_device *)device;
}

void gles_log_gl(const char *what)
{
	GLenum err = glGetError();

	if (err != GL_NO_ERROR)
		blog(LOG_ERROR, "libobs-gles: %s failed (0x%04x)", what,
		     (unsigned)err);
}

void gles_log_egl(const char *what)
{
	EGLint err = eglGetError();

	blog(LOG_ERROR, "libobs-gles: %s failed (0x%04x)", what, (unsigned)err);
}

/* ------------------------------------------------------------------------- */
/* EGL bring-up                                                              */

static bool egl_init_display(struct gles_device *dev)
{
	gles_get_platform_display_fn get_platform_display =
		(gles_get_platform_display_fn)eglGetProcAddress(
			"eglGetPlatformDisplayEXT");
	EGLint major = 0, minor = 0;

	/* The default display is what a phone and a desktop both offer; the
	 * surfaceless platform is the fallback for a headless build machine. */
	dev->display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
	if (dev->display != EGL_NO_DISPLAY &&
	    eglInitialize(dev->display, &major, &minor))
		goto initialized;

	if (dev->display != EGL_NO_DISPLAY)
		eglTerminate(dev->display);

	dev->display = EGL_NO_DISPLAY;

	if (get_platform_display) {
		dev->display = get_platform_display(EGL_PLATFORM_SURFACELESS_MESA,
						    EGL_DEFAULT_DISPLAY, NULL);
		if (dev->display != EGL_NO_DISPLAY &&
		    eglInitialize(dev->display, &major, &minor))
			goto initialized;
	}

	gles_log_egl("eglInitialize");
	return false;

initialized:
	if (!eglBindAPI(EGL_OPENGL_ES_API)) {
		gles_log_egl("eglBindAPI(ES)");
		return false;
	}
	blog(LOG_INFO, "libobs-gles: EGL %d.%d", (int)major, (int)minor);
	return true;
}

static bool egl_init_config(struct gles_device *dev)
{
	const EGLint attribs[] = {
		EGL_SURFACE_TYPE, EGL_PBUFFER_BIT,
		EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
		EGL_RED_SIZE, 8,
		EGL_GREEN_SIZE, 8,
		EGL_BLUE_SIZE, 8,
		EGL_ALPHA_SIZE, 8,
		EGL_NONE,
	};
	EGLint count = 0;

#if defined(__ANDROID__)
	/* The app renders into an ANativeWindow, so the config must accept a
	 * window surface. Prefer one that also supports a pbuffer: libobs
	 * creates its graphics device and compiles its effects before the
	 * Android surface exists, and that needs a current draw surface. */
	const EGLint window_and_pbuffer[] = {
		EGL_SURFACE_TYPE, EGL_WINDOW_BIT | EGL_PBUFFER_BIT,
		EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
		EGL_RED_SIZE, 8,
		EGL_GREEN_SIZE, 8,
		EGL_BLUE_SIZE, 8,
		EGL_ALPHA_SIZE, 8,
		EGL_NONE,
	};

	if (eglChooseConfig(dev->display, window_and_pbuffer, &dev->config, 1,
			    &count) &&
	    count >= 1)
		return true;

	const EGLint window_only[] = {
		EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
		EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
		EGL_RED_SIZE, 8,
		EGL_GREEN_SIZE, 8,
		EGL_BLUE_SIZE, 8,
		EGL_ALPHA_SIZE, 8,
		EGL_NONE,
	};

	if (eglChooseConfig(dev->display, window_only, &dev->config, 1,
			    &count) &&
	    count >= 1)
		return true;
#endif

	if (eglChooseConfig(dev->display, attribs, &dev->config, 1, &count) &&
	    count >= 1)
		return true;

	/* Some drivers refuse an alpha channel for an offscreen surface. */
	const EGLint relaxed[] = {
		EGL_SURFACE_TYPE, EGL_PBUFFER_BIT,
		EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
		EGL_RED_SIZE, 8,
		EGL_GREEN_SIZE, 8,
		EGL_BLUE_SIZE, 8,
		EGL_NONE,
	};

	if (eglChooseConfig(dev->display, relaxed, &dev->config, 1, &count) &&
	    count >= 1)
		return true;

	/* A surfaceless display exposes configs without any surface type. */
	const EGLint surfaceless[] = {
		EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
		EGL_RED_SIZE, 8,
		EGL_GREEN_SIZE, 8,
		EGL_BLUE_SIZE, 8,
		EGL_NONE,
	};

	if (eglChooseConfig(dev->display, surfaceless, &dev->config, 1, &count) &&
	    count >= 1)
		return true;

	gles_log_egl("eglChooseConfig");
	return false;
}

static bool egl_create_pbuffer(struct gles_device *dev, uint32_t width,
			       uint32_t height)
{
	const EGLint attribs[] = {
		EGL_WIDTH, (EGLint)width,
		EGL_HEIGHT, (EGLint)height,
		EGL_NONE,
	};

	dev->surface =
		eglCreatePbufferSurface(dev->display, dev->config, attribs);
	if (dev->surface == EGL_NO_SURFACE) {
		gles_log_egl("eglCreatePbufferSurface");
		return false;
	}
	dev->width = width;
	dev->height = height;
	return true;
}

static bool egl_create_context(struct gles_device *dev)
{
	const EGLint attribs[] = {
		EGL_CONTEXT_CLIENT_VERSION, 3,
		EGL_NONE,
	};

	dev->context = eglCreateContext(dev->display, dev->config,
					EGL_NO_CONTEXT, attribs);
	if (dev->context == EGL_NO_CONTEXT) {
		gles_log_egl("eglCreateContext(ES3)");
		return false;
	}
	return true;
}

static bool egl_make_current(struct gles_device *dev)
{
	if (!eglMakeCurrent(dev->display, dev->surface, dev->surface,
			    dev->context)) {
		gles_log_egl("eglMakeCurrent");
		return false;
	}
	return true;
}

static void capture_strings(void)
{
	const char *renderer = (const char *)glGetString(GL_RENDERER);
	const char *version = (const char *)glGetString(GL_VERSION);

	snprintf(g_renderer, sizeof(g_renderer), "%s",
		 renderer ? renderer : "unknown");
	snprintf(g_version, sizeof(g_version), "%s",
		 version ? version : "unknown");
}

/* ------------------------------------------------------------------------- */
/* Device lifecycle                                                          */

const char *device_get_name(void)
{
	return "OpenGL ES";
}

const char *gpu_get_driver_version(void)
{
	return g_version;
}

const char *gpu_get_renderer(void)
{
	return g_renderer;
}

uint64_t gpu_get_dmem(void)
{
	return 0;
}

uint64_t gpu_get_smem(void)
{
	return 0;
}

int device_get_type(void)
{
	return GS_DEVICE_OPENGL;
}

bool device_enum_adapters(gs_device_t *device, bool (*callback)(void *, const char *, uint32_t),
			  void *param)
{
	UNUSED_PARAMETER(device);
	return callback(param, "OpenGL ES", 0);
}

const char *device_preprocessor_name(void)
{
	return "GLES";
}

int device_create(gs_device_t **out, uint32_t adapter)
{
	struct gles_device *dev = bzalloc(sizeof(*dev));
	int ret = GS_ERROR_FAIL;

	UNUSED_PARAMETER(adapter);

	dev->color_space = GS_CS_SRGB;
	dev->cull_mode = GS_BACK;
	dev->blend_src_c = GS_BLEND_SRCALPHA;
	dev->blend_dest_c = GS_BLEND_INVSRCALPHA;
	dev->blend_src_a = GS_BLEND_ONE;
	dev->blend_dest_a = GS_BLEND_INVSRCALPHA;
	dev->blend_op = GS_BLEND_OP_ADD;
	dev->blending_enabled = true;
	dev->color_mask[0] = dev->color_mask[1] = true;
	dev->color_mask[2] = dev->color_mask[3] = true;
	matrix4_identity(&dev->proj);

	if (!egl_init_display(dev))
		goto fail;
	if (!egl_init_config(dev))
		goto fail;
	if (!egl_create_context(dev))
		goto fail;
	/* A pbuffer is convenient for window-less present, but a surfaceless
	 * EGL context has no pbuffer support. Rendering into textures and FBOs
	 * works either way, which is what the host test needs. */
	if (!egl_create_pbuffer(dev, 1280, 720))
		blog(LOG_INFO, "libobs-gles: no pbuffer, rendering to FBOs only");
	if (!egl_make_current(dev))
		goto fail;

	capture_strings();
	blog(LOG_INFO, "libobs-gles: %s | %s", g_version, g_renderer);

	dev->viewport.x = 0;
	dev->viewport.y = 0;
	dev->viewport.cx = (int)dev->width;
	dev->viewport.cy = (int)dev->height;
	glViewport(0, 0, (GLsizei)dev->width, (GLsizei)dev->height);
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_CULL_FACE);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glGetIntegerv(GL_MAX_VERTEX_ATTRIBS, &dev->max_attribs);

	g_device = dev;
	*out = (gs_device_t *)dev;
	return GS_SUCCESS;

fail:
	if (dev->context != EGL_NO_CONTEXT)
		eglDestroyContext(dev->display, dev->context);
	if (dev->surface != EGL_NO_SURFACE)
		eglDestroySurface(dev->display, dev->surface);
	if (dev->display != EGL_NO_DISPLAY)
		eglTerminate(dev->display);
	bfree(dev);
	*out = NULL;
	return ret;
}

void device_destroy(gs_device_t *device)
{
	struct gles_device *dev = gles_device_from(device);

	if (!dev)
		return;

	if (dev->display != EGL_NO_DISPLAY) {
		eglMakeCurrent(dev->display, EGL_NO_SURFACE, EGL_NO_SURFACE,
			       EGL_NO_CONTEXT);
		if (dev->context != EGL_NO_CONTEXT)
			eglDestroyContext(dev->display, dev->context);
		if (dev->surface != EGL_NO_SURFACE)
			eglDestroySurface(dev->display, dev->surface);
		eglTerminate(dev->display);
	}

	if (g_device == dev)
		g_device = NULL;

	bfree(dev);
}

void device_enter_context(gs_device_t *device)
{
	struct gles_device *dev = gles_device_from(device);

	if (dev)
		egl_make_current(dev);
}

void device_leave_context(gs_device_t *device)
{
	struct gles_device *dev = gles_device_from(device);

	if (!dev || dev->display == EGL_NO_DISPLAY)
		return;

	/* Release against the device's display. Passing EGL_NO_DISPLAY is not
	 * portable: Mesa rejects it with EGL_BAD_DISPLAY and leaves the context
	 * current on this thread, which makes the next gs_enter_context() on the
	 * video thread fail with EGL_BAD_ACCESS. */
	if (!eglMakeCurrent(dev->display, EGL_NO_SURFACE, EGL_NO_SURFACE,
			    EGL_NO_CONTEXT))
		gles_log_egl("eglMakeCurrent(release)");
}

void *device_get_device_obj(gs_device_t *device)
{
	return gles_device_from(device);
}

void device_get_size(const gs_device_t *device, uint32_t *x, uint32_t *y)
{
	const struct gles_device *dev = (const struct gles_device *)device;

	if (x)
		*x = dev ? dev->width : 0;
	if (y)
		*y = dev ? dev->height : 0;
}

uint32_t device_get_width(const gs_device_t *device)
{
	return device ? ((const struct gles_device *)device)->width : 0;
}

uint32_t device_get_height(const gs_device_t *device)
{
	return device ? ((const struct gles_device *)device)->height : 0;
}

enum gs_color_space device_get_color_space(gs_device_t *device)
{
	return gles_device_from(device)->color_space;
}

void device_update_color_space(gs_device_t *device)
{
	UNUSED_PARAMETER(device);
}

void device_resize(gs_device_t *device, uint32_t width, uint32_t height)
{
	struct gles_device *dev = gles_device_from(device);
	EGLSurface surface;

	if (!dev || width == 0 || height == 0)
		return;
	if (width == dev->width && height == dev->height)
		return;

	/* A window swapchain is owned by the platform: the ANativeWindow decides
	 * the buffer size, and the surface must not be destroyed while it is
	 * being displayed. Only the viewport follows libobs' request. */
	if (dev->cur_swapchain && dev->cur_swapchain->is_window) {
		dev->cur_swapchain->width = width;
		dev->cur_swapchain->height = height;
		dev->viewport.cx = (int)width;
		dev->viewport.cy = (int)height;
		glViewport(0, 0, (GLsizei)width, (GLsizei)height);
		return;
	}

	eglMakeCurrent(dev->display, EGL_NO_SURFACE, EGL_NO_SURFACE,
		       EGL_NO_CONTEXT);
	surface = dev->surface;
	dev->surface = EGL_NO_SURFACE;
	eglDestroySurface(dev->display, surface);

	if (!egl_create_pbuffer(dev, width, height))
		return;
	egl_make_current(dev);
	dev->viewport.cx = (int)width;
	dev->viewport.cy = (int)height;
	glViewport(0, 0, (GLsizei)width, (GLsizei)height);
}

/* ------------------------------------------------------------------------- */
/* Swapchain                                                                 */

gs_swapchain_t *device_swapchain_create(gs_device_t *device,
					const struct gs_init_data *data)
{
	struct gles_device *dev = gles_device_from(device);
	struct gles_swapchain *swap = bzalloc(sizeof(*swap));
	const EGLint attribs[] = {
		EGL_WIDTH, (EGLint)data->cx,
		EGL_HEIGHT, (EGLint)data->cy,
		EGL_NONE,
	};

#if defined(__ANDROID__)
	/* obs_display hands over the app's surface in gs_init_data. See
	 * mobile_engine_attach_display(): on Android the window lives in the
	 * Linux gs_window's `display` pointer. Reuse the EGL context and config:
	 * only the surface is new, so a rotation or a pause/resume does not
	 * recompile every effect. */
	if (data->window.display) {
		swap->surface = eglCreateWindowSurface(
			dev->display, dev->config, data->window.display, NULL);
		if (swap->surface == EGL_NO_SURFACE) {
			gles_log_egl("swapchain eglCreateWindowSurface");
			bfree(swap);
			return NULL;
		}
		swap->is_window = true;
		swap->width = data->cx;
		swap->height = data->cy;
		return (gs_swapchain_t *)swap;
	}
#endif

	swap->surface = eglCreatePbufferSurface(dev->display, dev->config,
						attribs);
	if (swap->surface == EGL_NO_SURFACE) {
		gles_log_egl("swapchain eglCreatePbufferSurface");
		bfree(swap);
		return NULL;
	}
	swap->width = data->cx;
	swap->height = data->cy;
	return (gs_swapchain_t *)swap;
}

void gs_swapchain_destroy(gs_swapchain_t *swapchain)
{
	struct gles_swapchain *swap = (struct gles_swapchain *)swapchain;

	if (!swap)
		return;
	if (g_device && g_device->display != EGL_NO_DISPLAY)
		eglDestroySurface(g_device->display, swap->surface);
	if (g_device && g_device->cur_swapchain == swap)
		g_device->cur_swapchain = NULL;
	bfree(swap);
}

void device_load_swapchain(gs_device_t *device, gs_swapchain_t *swapchain)
{
	struct gles_device *dev = gles_device_from(device);
	struct gles_swapchain *swap = (struct gles_swapchain *)swapchain;

	if (!dev || !swap)
		return;
	eglMakeCurrent(dev->display, swap->surface, swap->surface, dev->context);
	dev->cur_swapchain = swap;
	dev->viewport.cx = (int)swap->width;
	dev->viewport.cy = (int)swap->height;
	glViewport(0, 0, (GLsizei)swap->width, (GLsizei)swap->height);
}

bool device_is_present_ready(gs_device_t *device)
{
	UNUSED_PARAMETER(device);
	return true;
}

void device_present(gs_device_t *device)
{
	struct gles_device *dev = gles_device_from(device);

	if (!dev)
		return;

	/* Swap only when libobs is drawing into an app surface; the pbuffer
	 * used for tests and pre-attach startup has nothing to present. */
	if (dev->cur_swapchain && dev->cur_swapchain->is_window &&
	    dev->cur_swapchain->surface != EGL_NO_SURFACE) {
		if (!eglSwapBuffers(dev->display, dev->cur_swapchain->surface))
			gles_log_egl("eglSwapBuffers");
		return;
	}

	glFinish();
}

void device_flush(gs_device_t *device)
{
	UNUSED_PARAMETER(device);
	glFlush();
}

/* ------------------------------------------------------------------------- */
/* Draw state                                                                */

void device_begin_frame(gs_device_t *device)
{
	UNUSED_PARAMETER(device);
}

void device_begin_scene(gs_device_t *device)
{
	UNUSED_PARAMETER(device);
}

void device_end_scene(gs_device_t *device)
{
	UNUSED_PARAMETER(device);
}

void device_clear(gs_device_t *device, uint32_t clear_flags,
		  const struct vec4 *color, float depth, uint8_t stencil)
{
	struct gles_device *dev = gles_device_from(device);
	GLbitfield bits = 0;

	if (!dev)
		return;

	if ((clear_flags & GS_CLEAR_COLOR) && color) {
		glClearColor(color->x, color->y, color->z, color->w);
		bits |= GL_COLOR_BUFFER_BIT;
	}
	if (clear_flags & GS_CLEAR_DEPTH) {
		glClearDepthf(depth);
		bits |= GL_DEPTH_BUFFER_BIT;
	}
	if (clear_flags & GS_CLEAR_STENCIL) {
		glClearStencil(stencil);
		bits |= GL_STENCIL_BUFFER_BIT;
	}

	glClear(bits);
	gles_log_gl("glClear");
}

static GLenum gles_draw_topology(enum gs_draw_mode mode)
{
	switch (mode) {
	case GS_POINTS:
		return GL_POINTS;
	case GS_LINES:
		return GL_LINES;
	case GS_LINESTRIP:
		return GL_LINE_STRIP;
	case GS_TRISTRIP:
		return GL_TRIANGLE_STRIP;
	case GS_TRIS:
	default:
		return GL_TRIANGLES;
	}
}

/*
 * Finds one attribute inside the interleaved vertex buffer. gles-texture.c
 * packs vertices in a fixed order (position, normal, tangent, colour, then
 * each texcoord set), so the offset follows from which arrays exist.
 */
static bool gles_vb_attrib_layout(const struct gles_vertbuffer *vb,
				  const struct gles_shader_attrib *attrib,
				  GLint *width, GLenum *type, size_t *offset)
{
	const struct gs_vb_data *data = vb->data;
	size_t pos;

	if (!data || !data->num)
		return false;

	pos = 0;
	if (attrib->type != GLES_ATTRIB_POSITION) {
		pos += sizeof(struct vec3);
		if (data->normals) {
			if (attrib->type == GLES_ATTRIB_NORMAL) {
				*width = 3;
				*type = GL_FLOAT;
				*offset = pos;
				return true;
			}
			pos += sizeof(struct vec3);
		}
		if (data->tangents) {
			if (attrib->type == GLES_ATTRIB_TANGENT) {
				*width = 3;
				*type = GL_FLOAT;
				*offset = pos;
				return true;
			}
			pos += sizeof(struct vec3);
		}
		if (data->colors) {
			if (attrib->type == GLES_ATTRIB_COLOR) {
				*width = 4;
				*type = GL_UNSIGNED_BYTE;
				*offset = pos;
				return true;
			}
			pos += sizeof(uint32_t);
		}
		for (size_t i = 0; i < data->num_tex; i++) {
			if (attrib->type == GLES_ATTRIB_TEXCOORD &&
			    attrib->index == i) {
				*width = (GLint)data->tvarray[i].width;
				*type = GL_FLOAT;
				*offset = pos;
				return true;
			}
			pos += sizeof(float) * data->tvarray[i].width;
		}
		return false;
	}

	*width = 3;
	*type = GL_FLOAT;
	*offset = 0;
	return true;
}

static void gles_clear_vertex_attribs(struct gles_device *dev)
{
	/* The previous draw may have left attribute arrays enabled; GLES
	 * tracks their state globally (there is no core-profile VAO
	 * requirement), so clear them before setting up this draw. */
	for (GLint i = 0; i < dev->max_attribs; i++)
		glDisableVertexAttribArray((GLuint)i);
}

static bool gles_bind_vertex_attribs(struct gles_program *program,
				     struct gles_vertbuffer *vb)
{
	struct gs_shader *shader = program->vertex_shader;
	size_t stride = vb->data->num ? vb->size / vb->data->num : 0;

	glBindBuffer(GL_ARRAY_BUFFER, vb->buffer);

	gles_clear_vertex_attribs(program->device);

	for (size_t i = 0; i < shader->attribs.num; i++) {
		struct gles_shader_attrib *attrib = shader->attribs.array + i;
		GLint width;
		GLenum type;
		size_t offset;

		if (!gles_vb_attrib_layout(vb, attrib, &width, &type, &offset)) {
			blog(LOG_ERROR,
			     "libobs-gles: vertex buffer is missing attribute "
			     "type %d index %u",
			     (int)attrib->type, (unsigned)attrib->index);
			return false;
		}

		glVertexAttribPointer(program->attribs.array[i], width, type,
				      GL_TRUE, (GLsizei)stride,
				      (const void *)offset);
		glEnableVertexAttribArray(program->attribs.array[i]);
	}

	return true;
}

static void gles_update_viewproj(struct gles_device *dev)
{
	struct gs_shader *vs =
		(struct gs_shader *)dev->cur_vertex_shader;
	struct matrix4 cur_proj;

	if (!vs)
		return;

	gs_matrix_get(&dev->cur_view);
	matrix4_copy(&cur_proj, &dev->proj);

	if (dev->cur_render_target) {
		cur_proj.x.y = -cur_proj.x.y;
		cur_proj.y.y = -cur_proj.y.y;
		cur_proj.z.y = -cur_proj.z.y;
		cur_proj.t.y = -cur_proj.t.y;
		glFrontFace(GL_CW);
	} else {
		glFrontFace(GL_CCW);
	}

	matrix4_mul(&dev->cur_viewproj, &dev->cur_view, &cur_proj);
	matrix4_transpose(&dev->cur_viewproj, &dev->cur_viewproj);

	if (vs->viewproj)
		gs_shader_set_matrix4(vs->viewproj, &dev->cur_viewproj);
}

static struct gles_program *gles_find_program(struct gles_device *dev)
{
	struct gles_program *program = dev->first_program;

	while (program) {
		if (program->vertex_shader ==
			    (struct gs_shader *)dev->cur_vertex_shader &&
		    program->pixel_shader ==
			    (struct gs_shader *)dev->cur_pixel_shader)
			return program;
		program = program->next;
	}
	return NULL;
}

void device_draw(gs_device_t *device, enum gs_draw_mode draw_mode,
		 uint32_t start_vert, uint32_t num_verts)
{
	struct gles_device *dev = gles_device_from(device);
	struct gles_vertbuffer *vb = (struct gles_vertbuffer *)dev->cur_vertbuffer;
	struct gles_indexbuffer *ib =
		(struct gles_indexbuffer *)dev->cur_indexbuffer;
	gs_effect_t *effect = gs_get_effect();
	struct gles_program *program;

	if (!dev->cur_vertex_shader || !dev->cur_pixel_shader) {
		blog(LOG_ERROR, "libobs-gles: draw without a vertex and pixel "
			       "shader");
		return;
	}
	if (!vb && !ib && num_verts == 0) {
		blog(LOG_ERROR, "libobs-gles: draw without geometry");
		return;
	}
	if (num_verts == 0) {
		num_verts = ib ? (uint32_t)ib->num
			       : (uint32_t)(vb ? vb->data->num : 0);
	}

	/* Parameters changed after gs_technique_begin_pass() (exactly how
	 * libobs sets the conversion matrices) only reach the shader params
	 * here, matching the GL backend. */
	if (effect)
		gs_effect_update_params(effect);

	program = gles_find_program(dev);
	if (!program)
		program = gs_program_create(dev);
	if (!program)
		return;

	if (program != dev->cur_program) {
		if (dev->cur_program) {
			glUseProgram(0);
			gles_log_gl("glUseProgram(0)");
		}
		dev->cur_program = program;
		glUseProgram(program->obj);
		gles_log_gl("glUseProgram");
	}

	gles_update_viewproj(dev);
	program_update_params(program);

	if (vb) {
		if (!gles_bind_vertex_attribs(program, vb)) {
			gles_log_gl("glVertexAttribPointer");
			return;
		}
	} else {
		/* OBS's conversion shaders build the fullscreen triangle from
		 * gl_VertexID, so a draw can legitimately have no vertex
		 * buffer. Leave no stale arrays enabled for it. */
		gles_clear_vertex_attribs(dev);
	}

	if (ib) {
		GLenum index_type = ib->type == GS_UNSIGNED_SHORT
					    ? GL_UNSIGNED_SHORT
					    : GL_UNSIGNED_INT;
		size_t index_size = ib->type == GS_UNSIGNED_SHORT ? 2 : 4;

		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ib->buffer);
		glDrawElements(gles_draw_topology(draw_mode), (GLsizei)num_verts,
			       index_type,
			       (const void *)(start_vert * index_size));
		gles_log_gl("glDrawElements");
	} else {
		glDrawArrays(gles_draw_topology(draw_mode), (GLint)start_vert,
			     (GLsizei)num_verts);
		gles_log_gl("glDrawArrays");
	}
}


void device_set_cull_mode(gs_device_t *device, enum gs_cull_mode mode)
{
	struct gles_device *dev = gles_device_from(device);

	dev->cull_mode = mode;
	if (mode == GS_NEITHER) {
		glDisable(GL_CULL_FACE);
		return;
	}

	glEnable(GL_CULL_FACE);
	glCullFace(mode == GS_BACK ? GL_BACK : GL_FRONT);
}

enum gs_cull_mode device_get_cull_mode(const gs_device_t *device)
{
	return ((const struct gles_device *)device)->cull_mode;
}

void device_enable_blending(gs_device_t *device, bool enable)
{
	struct gles_device *dev = gles_device_from(device);

	dev->blending_enabled = enable;
	if (enable)
		glEnable(GL_BLEND);
	else
		glDisable(GL_BLEND);
}

void device_enable_depth_test(gs_device_t *device, bool enable)
{
	struct gles_device *dev = gles_device_from(device);

	dev->depth_test_enabled = enable;
	if (enable)
		glEnable(GL_DEPTH_TEST);
	else
		glDisable(GL_DEPTH_TEST);
}

void device_enable_stencil_test(gs_device_t *device, bool enable)
{
	struct gles_device *dev = gles_device_from(device);

	dev->stencil_test_enabled = enable;
	if (enable)
		glEnable(GL_STENCIL_TEST);
	else
		glDisable(GL_STENCIL_TEST);
}

void device_enable_stencil_write(gs_device_t *device, bool enable)
{
	struct gles_device *dev = gles_device_from(device);

	dev->stencil_write_enabled = enable;
}

void device_enable_color(gs_device_t *device, bool red, bool green, bool blue,
			 bool alpha)
{
	struct gles_device *dev = gles_device_from(device);

	dev->color_mask[0] = red;
	dev->color_mask[1] = green;
	dev->color_mask[2] = blue;
	dev->color_mask[3] = alpha;
	glColorMask(red, green, blue, alpha);
}

static GLenum gles_blend_type(enum gs_blend_type type)
{
	switch (type) {
	case GS_BLEND_ZERO:
		return GL_ZERO;
	case GS_BLEND_ONE:
		return GL_ONE;
	case GS_BLEND_SRCCOLOR:
		return GL_SRC_COLOR;
	case GS_BLEND_INVSRCCOLOR:
		return GL_ONE_MINUS_SRC_COLOR;
	case GS_BLEND_SRCALPHA:
		return GL_SRC_ALPHA;
	case GS_BLEND_INVSRCALPHA:
		return GL_ONE_MINUS_SRC_ALPHA;
	case GS_BLEND_DSTCOLOR:
		return GL_DST_COLOR;
	case GS_BLEND_INVDSTCOLOR:
		return GL_ONE_MINUS_DST_COLOR;
	case GS_BLEND_DSTALPHA:
		return GL_DST_ALPHA;
	case GS_BLEND_INVDSTALPHA:
		return GL_ONE_MINUS_DST_ALPHA;
	default:
		return GL_ONE;
	}
}

void device_blend_function_separate(gs_device_t *device,
				    enum gs_blend_type src_c,
				    enum gs_blend_type dest_c,
				    enum gs_blend_type src_a,
				    enum gs_blend_type dest_a);

void device_blend_function(gs_device_t *device, enum gs_blend_type src,
			   enum gs_blend_type dest)
{
	device_blend_function_separate(device, src, dest, src, dest);
}

void device_blend_function_separate(gs_device_t *device, enum gs_blend_type src_c,
				    enum gs_blend_type dest_c, enum gs_blend_type src_a,
				    enum gs_blend_type dest_a)
{
	struct gles_device *dev = gles_device_from(device);

	dev->blend_src_c = src_c;
	dev->blend_dest_c = dest_c;
	dev->blend_src_a = src_a;
	dev->blend_dest_a = dest_a;
	glBlendFuncSeparate(gles_blend_type(src_c), gles_blend_type(dest_c),
			    gles_blend_type(src_a), gles_blend_type(dest_a));
}

void device_blend_op(gs_device_t *device, enum gs_blend_op_type op)
{
	struct gles_device *dev = gles_device_from(device);

	dev->blend_op = op;
	glBlendEquation(op == GS_BLEND_OP_ADD        ? GL_FUNC_ADD
			: op == GS_BLEND_OP_SUBTRACT ? GL_FUNC_SUBTRACT
			: op == GS_BLEND_OP_REVERSE_SUBTRACT
				? GL_FUNC_REVERSE_SUBTRACT
				: GL_FUNC_ADD);
}

static GLenum gles_depth_test(enum gs_depth_test test)
{
	switch (test) {
	case GS_NEVER:
		return GL_NEVER;
	case GS_LESS:
		return GL_LESS;
	case GS_LEQUAL:
		return GL_LEQUAL;
	case GS_EQUAL:
		return GL_EQUAL;
	case GS_GEQUAL:
		return GL_GEQUAL;
	case GS_GREATER:
		return GL_GREATER;
	case GS_NOTEQUAL:
		return GL_NOTEQUAL;
	case GS_ALWAYS:
		return GL_ALWAYS;
	default:
		return GL_ALWAYS;
	}
}

void device_depth_function(gs_device_t *device, enum gs_depth_test test)
{
	UNUSED_PARAMETER(device);
	glDepthFunc(gles_depth_test(test));
}

void device_stencil_function(gs_device_t *device, enum gs_stencil_side side,
			     enum gs_depth_test test)
{
	UNUSED_PARAMETER(device);
	glStencilFuncSeparate(side == GS_STENCIL_FRONT ? GL_FRONT
						       : side == GS_STENCIL_BACK ? GL_BACK
										 : GL_FRONT_AND_BACK,
			      gles_depth_test(test), 0xFF, 0xFF);
}

void device_stencil_op(gs_device_t *device, enum gs_stencil_side side,
		       enum gs_stencil_op_type fail, enum gs_stencil_op_type zfail,
		       enum gs_stencil_op_type zpass)
{
	UNUSED_PARAMETER(device);
	UNUSED_PARAMETER(side);
	UNUSED_PARAMETER(fail);
	UNUSED_PARAMETER(zfail);
	UNUSED_PARAMETER(zpass);
}

void device_set_viewport(gs_device_t *device, int x, int y, int width, int height)
{
	struct gles_device *dev = gles_device_from(device);

	dev->viewport.x = x;
	dev->viewport.y = y;
	dev->viewport.cx = width;
	dev->viewport.cy = height;
	glViewport(x, y, width, height);
}

void device_get_viewport(const gs_device_t *device, struct gs_rect *rect)
{
	*rect = ((const struct gles_device *)device)->viewport;
}

void device_set_scissor_rect(gs_device_t *device, const struct gs_rect *rect)
{
	struct gles_device *dev = gles_device_from(device);

	if (!rect) {
		dev->scissor_enabled = false;
		glDisable(GL_SCISSOR_TEST);
		return;
	}

	dev->scissor = *rect;
	dev->scissor_enabled = true;
	dev->scissor_valid = true;
	glEnable(GL_SCISSOR_TEST);
	glScissor(rect->x, rect->y, rect->cx, rect->cy);
}

void device_ortho(gs_device_t *device, float left, float right, float top,
		  float bottom, float near, float far)
{
	struct matrix4 *dst = &gles_device_from(device)->proj;
	float rml = right - left;
	float bmt = bottom - top;
	float fmn = far - near;

	vec4_zero(&dst->x);
	vec4_zero(&dst->y);
	vec4_zero(&dst->z);
	vec4_zero(&dst->t);

	dst->x.x = 2.0f / rml;
	dst->t.x = (left + right) / -rml;
	dst->y.y = 2.0f / -bmt;
	dst->t.y = (bottom + top) / bmt;
	dst->z.z = -2.0f / fmn;
	dst->t.z = (far + near) / -fmn;
	dst->t.w = 1.0f;
}

void device_frustum(gs_device_t *device, float left, float right, float top,
		    float bottom, float near, float far)
{
	struct matrix4 *dst = &gles_device_from(device)->proj;
	float rml = right - left;
	float tmb = top - bottom;
	float nmf = near - far;
	float nearx2 = 2.0f * near;

	vec4_zero(&dst->x);
	vec4_zero(&dst->y);
	vec4_zero(&dst->z);
	vec4_zero(&dst->t);

	dst->x.x = nearx2 / rml;
	dst->z.x = (left + right) / rml;
	dst->y.y = nearx2 / tmb;
	dst->z.y = (bottom + top) / tmb;
	dst->z.z = (far + near) / nmf;
	dst->t.z = 2.0f * (near * far) / nmf;
	dst->z.w = -1.0f;
}

void device_projection_push(gs_device_t *device)
{
	struct gles_device *dev = gles_device_from(device);

	if (dev->proj_stack_len < 8)
		dev->proj_stack[dev->proj_stack_len++] = dev->proj;
}

void device_projection_pop(gs_device_t *device)
{
	struct gles_device *dev = gles_device_from(device);

	if (dev->proj_stack_len)
		dev->proj = dev->proj_stack[--dev->proj_stack_len];
}

void device_debug_marker_begin(gs_device_t *device, const char *markername,
			       const float color[4])
{
	UNUSED_PARAMETER(device);
	UNUSED_PARAMETER(markername);
	UNUSED_PARAMETER(color);
}

void device_debug_marker_end(gs_device_t *device)
{
	UNUSED_PARAMETER(device);
}

/* ------------------------------------------------------------------------- */
/* Texture binding and render targets                                        */

void device_load_texture(gs_device_t *device, gs_texture_t *tex, int unit)
{
	struct gles_device *dev = gles_device_from(device);
	struct gles_texture *texture = (struct gles_texture *)tex;

	if (unit < 0 || unit >= GS_MAX_TEXTURES)
		return;

	dev->cur_textures[unit] = tex;
	glActiveTexture(GL_TEXTURE0 + unit);
	glBindTexture(GL_TEXTURE_2D, texture ? texture->tex : 0);
}

void device_load_texture_srgb(gs_device_t *device, gs_texture_t *tex, int unit)
{
	device_load_texture(device, tex, unit);
}

void device_load_samplerstate(gs_device_t *device, gs_samplerstate_t *samplerstate,
			      int unit)
{
	struct gles_device *dev = gles_device_from(device);
	struct gles_sampler *sampler = (struct gles_sampler *)samplerstate;

	if (unit < 0 || unit >= GS_MAX_TEXTURES)
		return;

	dev->cur_samplers[unit] = samplerstate;
	glBindSampler((GLuint)unit, sampler ? sampler->sampler : 0);
}

void device_load_default_samplerstate(gs_device_t *device, bool b_3d, int unit)
{
	UNUSED_PARAMETER(device);
	UNUSED_PARAMETER(b_3d);
	glBindSampler((GLuint)unit, 0);
}

void device_load_vertexshader(gs_device_t *device, gs_shader_t *vertshader)
{
	gles_device_from(device)->cur_vertex_shader = vertshader;
}

void device_load_pixelshader(gs_device_t *device, gs_shader_t *pixelshader)
{
	gles_device_from(device)->cur_pixel_shader = pixelshader;
}

gs_shader_t *device_get_vertex_shader(const gs_device_t *device)
{
	return ((const struct gles_device *)device)->cur_vertex_shader;
}

gs_shader_t *device_get_pixel_shader(const gs_device_t *device)
{
	return ((const struct gles_device *)device)->cur_pixel_shader;
}

gs_texture_t *device_get_render_target(const gs_device_t *device)
{
	return ((const struct gles_device *)device)->cur_render_target;
}

gs_zstencil_t *device_get_zstencil_target(const gs_device_t *device)
{
	return ((const struct gles_device *)device)->cur_zstencil;
}

void device_set_render_target(gs_device_t *device, gs_texture_t *tex,
			      gs_zstencil_t *zstencil)
{
	struct gles_device *dev = gles_device_from(device);

	dev->cur_render_target = tex;
	dev->cur_zstencil = zstencil;

	if (!tex) {
		glBindFramebuffer(GL_FRAMEBUFFER, 0);
		dev->viewport.cx = (int)dev->width;
		dev->viewport.cy = (int)dev->height;
		glViewport(0, 0, (GLsizei)dev->width, (GLsizei)dev->height);
		return;
	}

	if (!gles_texture_bind_fbo((struct gles_texture *)tex))
		return;

	dev->viewport.cx = (int)((struct gles_texture *)tex)->width;
	dev->viewport.cy = (int)((struct gles_texture *)tex)->height;
	glViewport(0, 0, dev->viewport.cx, dev->viewport.cy);
}

void device_set_render_target_with_color_space(gs_device_t *device,
					       gs_texture_t *tex,
					       gs_zstencil_t *zstencil,
					       enum gs_color_space space)
{
	struct gles_device *dev = gles_device_from(device);

	dev->color_space = space;
	device_set_render_target(device, tex, zstencil);
}

void device_set_cube_render_target(gs_device_t *device, gs_texture_t *cubetex,
				   int side, gs_zstencil_t *zstencil)
{
	UNUSED_PARAMETER(device);
	UNUSED_PARAMETER(cubetex);
	UNUSED_PARAMETER(side);
	UNUSED_PARAMETER(zstencil);
	blog(LOG_ERROR, "libobs-gles: cube render targets are not implemented");
}

void device_enable_framebuffer_srgb(gs_device_t *device, bool enable)
{
	gles_device_from(device)->srgb_enabled = enable;
}

bool device_framebuffer_srgb_enabled(gs_device_t *device)
{
	return gles_device_from(device)->srgb_enabled;
}

void device_copy_texture_region(gs_device_t *device, gs_texture_t *dst,
				uint32_t dst_x, uint32_t dst_y, gs_texture_t *src,
				uint32_t src_x, uint32_t src_y, uint32_t src_w,
				uint32_t src_h);

void device_copy_texture(gs_device_t *device, gs_texture_t *dst, gs_texture_t *src)
{
	struct gles_texture *d = (struct gles_texture *)dst;
	struct gles_texture *s = (struct gles_texture *)src;

	UNUSED_PARAMETER(device);

	if (!d || !s)
		return;

	device_copy_texture_region(device, dst, 0, 0, src, 0, 0, s->width,
				   s->height);
}

void device_copy_texture_region(gs_device_t *device, gs_texture_t *dst,
				uint32_t dst_x, uint32_t dst_y, gs_texture_t *src,
				uint32_t src_x, uint32_t src_y, uint32_t src_w,
				uint32_t src_h)
{
	UNUSED_PARAMETER(device);
	UNUSED_PARAMETER(dst);
	UNUSED_PARAMETER(dst_x);
	UNUSED_PARAMETER(dst_y);
	UNUSED_PARAMETER(src);
	UNUSED_PARAMETER(src_x);
	UNUSED_PARAMETER(src_y);
	UNUSED_PARAMETER(src_w);
	UNUSED_PARAMETER(src_h);
}

void device_stage_texture(gs_device_t *device, gs_stagesurf_t *dst,
			  gs_texture_t *src)
{
	struct gles_device *dev = gles_device_from(device);
	struct gles_stagesurf *stage = (struct gles_stagesurf *)dst;
	struct gles_texture *texture = (struct gles_texture *)src;
	GLint prev_fbo = 0;

	if (!stage || !texture)
		return;

	if (texture->format != stage->format) {
		blog(LOG_ERROR, "libobs-gles: stage format mismatch");
		return;
	}
	if (texture->width != stage->width || texture->height != stage->height) {
		blog(LOG_ERROR, "libobs-gles: stage size mismatch");
		return;
	}

	/* Remember the caller's target; staging must not change state. */
	glGetIntegerv(GL_FRAMEBUFFER_BINDING, &prev_fbo);
	if (!gles_texture_bind_fbo(texture))
		return;

	glBindBuffer(GL_PIXEL_PACK_BUFFER, stage->pack_buffer);
	glReadPixels(0, 0, (GLsizei)stage->width, (GLsizei)stage->height,
		     texture->gl_format, texture->gl_type, 0);
	gles_log_gl("glReadPixels(stage)");
	glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);

	glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)prev_fbo);
	UNUSED_PARAMETER(dev);
}

/* ------------------------------------------------------------------------- */
/* Buffers                                                                    */

void device_load_vertexbuffer(gs_device_t *device, gs_vertbuffer_t *vertbuffer)
{
	struct gles_device *dev = gles_device_from(device);
	struct gles_vertbuffer *vb = (struct gles_vertbuffer *)vertbuffer;

	dev->cur_vertbuffer = vertbuffer;
	glBindBuffer(GL_ARRAY_BUFFER, vb ? vb->buffer : 0);
}

void device_load_indexbuffer(gs_device_t *device, gs_indexbuffer_t *indexbuffer)
{
	struct gles_device *dev = gles_device_from(device);
	struct gles_indexbuffer *ib = (struct gles_indexbuffer *)indexbuffer;

	dev->cur_indexbuffer = indexbuffer;
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ib ? ib->buffer : 0);
}

/* ------------------------------------------------------------------------- */
/* Capabilities                                                               */

bool device_nv12_available(gs_device_t *device)
{
	UNUSED_PARAMETER(device);
	return false;
}

bool device_p010_available(gs_device_t *device)
{
	UNUSED_PARAMETER(device);
	return false;
}

bool device_is_monitor_hdr(gs_device_t *device, void *monitor)
{
	UNUSED_PARAMETER(device);
	UNUSED_PARAMETER(monitor);
	return false;
}

bool device_shared_texture_available(void)
{
	return false;
}

uint32_t gs_get_adapter_count(void)
{
	return 1;
}
