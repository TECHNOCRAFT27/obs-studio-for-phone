#define EGL_EGLEXT_PROTOTYPES 1

#include "egl-context.h"

#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES3/gl3.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef EGL_PLATFORM_SURFACELESS_MESA
#define EGL_PLATFORM_SURFACELESS_MESA 0x31DD
#endif
#ifndef EGL_PLATFORM_ANDROID_KHR
#define EGL_PLATFORM_ANDROID_KHR 0x3141
#endif
#ifndef EGL_OPENGL_ES3_BIT
#define EGL_OPENGL_ES3_BIT EGL_OPENGL_ES3_BIT_KHR
#endif

struct mobile_egl {
	EGLDisplay display;
	EGLConfig config;
	EGLContext context;
	EGLSurface surface;
	uint32_t width;
	uint32_t height;
	bool surfaceless;
	bool has_window;
	bool quiet;
	char renderer[128];
	char version[64];
};

static void egl_log(const mobile_egl_t *egl, const char *msg, EGLint error)
{
	if (egl && egl->quiet)
		return;
	fprintf(stderr, "egl: %s (0x%x)\n", msg, (unsigned)error);
}

static bool choose_config(mobile_egl_t *egl, EGLint surface_type)
{
	EGLint attribs[] = {
		EGL_SURFACE_TYPE, surface_type,
		EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
		EGL_RED_SIZE, 8,
		EGL_GREEN_SIZE, 8,
		EGL_BLUE_SIZE, 8,
		EGL_ALPHA_SIZE, 8,
		EGL_NONE,
	};
	EGLint num_configs = 0;

	if (!eglChooseConfig(egl->display, attribs, &egl->config, 1,
			     &num_configs) ||
	    num_configs < 1) {
		egl_log(egl, "no ES3 config", eglGetError());
		return false;
	}
	return true;
}

static bool create_context(mobile_egl_t *egl)
{
	EGLint ctx_attribs[] = {EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE};

	egl->context = eglCreateContext(egl->display, egl->config,
					EGL_NO_CONTEXT, ctx_attribs);
	if (egl->context == EGL_NO_CONTEXT) {
		egl_log(egl, "eglCreateContext failed", eglGetError());
		return false;
	}
	return true;
}

static bool bind_api(mobile_egl_t *egl, EGLint *major, EGLint *minor)
{
	if (!eglInitialize(egl->display, major, minor)) {
		egl_log(egl, "eglInitialize failed", eglGetError());
		return false;
	}
	if (!eglBindAPI(EGL_OPENGL_ES_API)) {
		egl_log(egl, "eglBindAPI(ES) failed", eglGetError());
		return false;
	}
	return true;
}

static bool create_pbuffer(mobile_egl_t *egl)
{
	EGLint attribs[] = {
		EGL_WIDTH, (EGLint)egl->width,
		EGL_HEIGHT, (EGLint)egl->height,
		EGL_NONE,
	};

	egl->surface = eglCreatePbufferSurface(egl->display, egl->config,
					       attribs);
	if (egl->surface == EGL_NO_SURFACE) {
		egl_log(egl, "eglCreatePbufferSurface failed", eglGetError());
		return false;
	}
	return true;
}

static bool create_window_surface(mobile_egl_t *egl, void *native_window)
{
	if (!native_window) {
		egl_log(egl, "window surface without a native window", 0);
		return false;
	}

	egl->surface = eglCreateWindowSurface(egl->display, egl->config,
					      (EGLNativeWindowType)native_window,
					      NULL);
	if (egl->surface == EGL_NO_SURFACE) {
		egl_log(egl, "eglCreateWindowSurface failed", eglGetError());
		return false;
	}
	return true;
}

static bool make_current(mobile_egl_t *egl)
{
	if (egl->surfaceless) {
		if (!eglMakeCurrent(egl->display, EGL_NO_SURFACE,
				    EGL_NO_SURFACE, egl->context)) {
			egl_log(egl, "surfaceless make-current failed",
				eglGetError());
			return false;
		}
	} else if (!eglMakeCurrent(egl->display, egl->surface, egl->surface,
				   egl->context)) {
		egl_log(egl, "make-current failed", eglGetError());
		return false;
	}
	return true;
}

static void capture_strings(mobile_egl_t *egl)
{
	const char *renderer = (const char *)glGetString(GL_RENDERER);
	const char *version = (const char *)glGetString(GL_VERSION);

	snprintf(egl->renderer, sizeof(egl->renderer), "%s",
		 renderer ? renderer : "unknown");
	snprintf(egl->version, sizeof(egl->version), "%s",
		 version ? version : "unknown");
}

/*
 * Offscreen: prefer EGL_MESA_platform_surfaceless (no display server needed),
 * fall back to eglGetDisplay(EGL_DEFAULT_DISPLAY) plus a pbuffer.
 */
static int init_offscreen(mobile_egl_t *egl, const struct mobile_egl_desc *desc)
{
	PFNEGLGETPLATFORMDISPLAYEXTPROC get_platform_display =
		(PFNEGLGETPLATFORMDISPLAYEXTPROC)eglGetProcAddress(
			"eglGetPlatformDisplayEXT");
	const char *client_exts = eglQueryString(EGL_NO_DISPLAY, EGL_EXTENSIONS);
	EGLint major = 0, minor = 0;

	(void)desc;

	if (client_exts &&
	    strstr(client_exts, "EGL_MESA_platform_surfaceless") &&
	    get_platform_display) {
		egl->display = get_platform_display(
			EGL_PLATFORM_SURFACELESS_MESA, EGL_DEFAULT_DISPLAY,
			NULL);
		egl->surfaceless = egl->display != EGL_NO_DISPLAY;
	}

	if (egl->display == EGL_NO_DISPLAY)
		egl->display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
	if (egl->display == EGL_NO_DISPLAY) {
		egl_log(egl, "no EGL display", 0);
		return MOBILE_EGL_UNAVAILABLE;
	}

	if (!bind_api(egl, &major, &minor))
		return MOBILE_EGL_UNAVAILABLE;
	if (!choose_config(egl, EGL_PBUFFER_BIT))
		return MOBILE_EGL_ERROR;
	if (!create_context(egl))
		return MOBILE_EGL_ERROR;

	if (!egl->surfaceless && !create_pbuffer(egl))
		return MOBILE_EGL_ERROR;
	if (!make_current(egl))
		return MOBILE_EGL_ERROR;
	return MOBILE_EGL_OK;
}

static int init_window(mobile_egl_t *egl, const struct mobile_egl_desc *desc)
{
	PFNEGLGETPLATFORMDISPLAYEXTPROC get_platform_display =
		(PFNEGLGETPLATFORMDISPLAYEXTPROC)eglGetProcAddress(
			"eglGetPlatformDisplayEXT");
	EGLint major = 0, minor = 0;

	/* Android 10+ always has eglGetPlatformDisplay; the EXT path keeps the
	 * code portable to older loaders and to the host. */
	if (get_platform_display)
		egl->display = get_platform_display(
			EGL_PLATFORM_ANDROID_KHR, EGL_DEFAULT_DISPLAY, NULL);
	if (egl->display == EGL_NO_DISPLAY)
		egl->display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
	if (egl->display == EGL_NO_DISPLAY) {
		egl_log(egl, "no EGL display", 0);
		return MOBILE_EGL_UNAVAILABLE;
	}

	if (!bind_api(egl, &major, &minor))
		return MOBILE_EGL_UNAVAILABLE;
	if (!choose_config(egl, EGL_WINDOW_BIT))
		return MOBILE_EGL_ERROR;
	if (!create_context(egl))
		return MOBILE_EGL_ERROR;
	if (!create_window_surface(egl, desc->native_window))
		return MOBILE_EGL_ERROR;
	if (!make_current(egl))
		return MOBILE_EGL_ERROR;

	/* Present on vsync; a phone preview should never spin the GPU. */
	eglSwapInterval(egl->display, 1);
	egl->has_window = true;
	return MOBILE_EGL_OK;
}

int mobile_egl_create(const struct mobile_egl_desc *desc, mobile_egl_t **out)
{
	mobile_egl_t *egl;
	int rc;

	if (!desc || !out || desc->width == 0 || desc->height == 0)
		return MOBILE_EGL_ERROR;

	egl = calloc(1, sizeof(*egl));
	if (!egl)
		return MOBILE_EGL_ERROR;

	egl->display = EGL_NO_DISPLAY;
	egl->context = EGL_NO_CONTEXT;
	egl->surface = EGL_NO_SURFACE;
	egl->width = desc->width;
	egl->height = desc->height;
	egl->quiet = desc->quiet;

	if (desc->offscreen || !desc->native_window)
		rc = init_offscreen(egl, desc);
	else
		rc = init_window(egl, desc);

	if (rc != MOBILE_EGL_OK) {
		mobile_egl_destroy(egl);
		return rc;
	}

	capture_strings(egl);
	*out = egl;
	return MOBILE_EGL_OK;
}

void mobile_egl_destroy(mobile_egl_t *egl)
{
	if (!egl)
		return;

	if (egl->display != EGL_NO_DISPLAY) {
		eglMakeCurrent(egl->display, EGL_NO_SURFACE, EGL_NO_SURFACE,
			       EGL_NO_CONTEXT);
		if (egl->surface != EGL_NO_SURFACE)
			eglDestroySurface(egl->display, egl->surface);
		if (egl->context != EGL_NO_CONTEXT)
			eglDestroyContext(egl->display, egl->context);
		eglTerminate(egl->display);
	}
	free(egl);
}

bool mobile_egl_make_current(mobile_egl_t *egl)
{
	return egl ? make_current(egl) : false;
}

bool mobile_egl_swap(mobile_egl_t *egl)
{
	if (!egl || egl->surfaceless || egl->surface == EGL_NO_SURFACE)
		return true;

	if (!eglSwapBuffers(egl->display, egl->surface)) {
		egl_log(egl, "eglSwapBuffers failed", eglGetError());
		return false;
	}
	return true;
}

bool mobile_egl_resize(mobile_egl_t *egl, uint32_t width, uint32_t height)
{
	if (!egl || width == 0 || height == 0)
		return false;

	egl->width = width;
	egl->height = height;

	/* Window surfaces follow the native buffer; only the pbuffer has a
	 * size we own. */
	if (egl->surfaceless || egl->has_window)
		return true;

	eglMakeCurrent(egl->display, EGL_NO_SURFACE, EGL_NO_SURFACE,
		       EGL_NO_CONTEXT);
	if (egl->surface != EGL_NO_SURFACE) {
		eglDestroySurface(egl->display, egl->surface);
		egl->surface = EGL_NO_SURFACE;
	}
	return create_pbuffer(egl) && make_current(egl);
}

bool mobile_egl_recreate_surface(mobile_egl_t *egl, void *native_window,
				 uint32_t width, uint32_t height)
{
	if (!egl || egl->surfaceless || !native_window || width == 0 ||
	    height == 0)
		return false;

	eglMakeCurrent(egl->display, EGL_NO_SURFACE, EGL_NO_SURFACE,
		       EGL_NO_CONTEXT);
	if (egl->surface != EGL_NO_SURFACE) {
		eglDestroySurface(egl->display, egl->surface);
		egl->surface = EGL_NO_SURFACE;
	}

	egl->width = width;
	egl->height = height;
	if (!create_window_surface(egl, native_window))
		return false;
	if (!make_current(egl))
		return false;
	egl->has_window = true;
	return true;
}

void mobile_egl_detach_surface(mobile_egl_t *egl)
{
	if (!egl || egl->display == EGL_NO_DISPLAY)
		return;

	eglMakeCurrent(egl->display, EGL_NO_SURFACE, EGL_NO_SURFACE,
		       EGL_NO_CONTEXT);
	if (egl->surface != EGL_NO_SURFACE) {
		eglDestroySurface(egl->display, egl->surface);
		egl->surface = EGL_NO_SURFACE;
	}
	/* The native window is gone; keep the context and its GL objects. */
	egl->has_window = false;
}

bool mobile_egl_has_window(const mobile_egl_t *egl)
{
	return egl && egl->has_window;
}

const char *mobile_egl_renderer(const mobile_egl_t *egl)
{
	return egl ? egl->renderer : "";
}

const char *mobile_egl_version(const mobile_egl_t *egl)
{
	return egl ? egl->version : "";
}

uint32_t mobile_egl_width(const mobile_egl_t *egl)
{
	return egl ? egl->width : 0;
}

uint32_t mobile_egl_height(const mobile_egl_t *egl)
{
	return egl ? egl->height : 0;
}
