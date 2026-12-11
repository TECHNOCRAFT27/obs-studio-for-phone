#define EGL_EGLEXT_PROTOTYPES 1

#include "egl-context.h"

#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES3/gl3.h>

#include <stdarg.h>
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

/*
 * The last failure, readable from the Android status line. One display exists at
 * a time in this app, so a file-scope buffer is enough and survives the instance
 * being freed after a failed create.
 */
static char g_last_error[192];

static void clear_error(void)
{
	g_last_error[0] = '\0';
}

static void set_error(const char *fmt, ...)
{
	va_list ap;

	va_start(ap, fmt);
	vsnprintf(g_last_error, sizeof(g_last_error), fmt, ap);
	va_end(ap);
}

static void egl_log(const mobile_egl_t *egl, const char *msg, EGLint error)
{
	if (egl && egl->quiet)
		return;
	fprintf(stderr, "egl: %s (0x%x)\n", msg, (unsigned)error);
}

/*
 * Mobile drivers are fussy about the requested config. Some reject an alpha
 * channel for a window surface, some only advertise ES3 through the KHR bit
 * (same value), so try the strict request first and relax alpha after.
 */
static bool try_config(mobile_egl_t *egl, EGLint surface_type, EGLint alpha,
		       EGLint renderable)
{
	EGLint attribs[] = {
		EGL_SURFACE_TYPE, surface_type,
		EGL_RENDERABLE_TYPE, renderable,
		EGL_RED_SIZE, 8,
		EGL_GREEN_SIZE, 8,
		EGL_BLUE_SIZE, 8,
		EGL_ALPHA_SIZE, alpha,
		EGL_NONE,
	};
	EGLint num_configs = 0;

	if (eglChooseConfig(egl->display, attribs, &egl->config, 1,
			    &num_configs) &&
	    num_configs >= 1)
		return true;

	return false;
}

static bool choose_config(mobile_egl_t *egl, EGLint surface_type)
{
	/* 8-bit alpha is what the desktop/tablet drivers give us; DONT_CARE is
	 * accepted where 8 is not. */
	if (try_config(egl, surface_type, 8, EGL_OPENGL_ES3_BIT))
		return true;
	if (try_config(egl, surface_type, EGL_DONT_CARE, EGL_OPENGL_ES3_BIT))
		return true;

	egl_log(egl, "no ES3 config", eglGetError());
	set_error("no EGL ES3 config for %s (0x%x)",
		  surface_type == EGL_WINDOW_BIT ? "a window surface" : "a pbuffer",
		  (unsigned)eglGetError());
	return false;
}

static bool create_context(mobile_egl_t *egl)
{
	EGLint ctx_attribs[] = {EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE};

	egl->context = eglCreateContext(egl->display, egl->config,
					EGL_NO_CONTEXT, ctx_attribs);
	if (egl->context == EGL_NO_CONTEXT) {
		EGLint err = eglGetError();

		egl_log(egl, "eglCreateContext failed", err);
		set_error("eglCreateContext failed (0x%x)", (unsigned)err);
		return false;
	}
	return true;
}

static bool bind_api(mobile_egl_t *egl, EGLint *major, EGLint *minor)
{
	if (!eglInitialize(egl->display, major, minor)) {
		EGLint err = eglGetError();

		egl_log(egl, "eglInitialize failed", err);
		set_error("eglInitialize failed (0x%x)", (unsigned)err);
		return false;
	}
	if (!eglBindAPI(EGL_OPENGL_ES_API)) {
		EGLint err = eglGetError();

		egl_log(egl, "eglBindAPI(ES) failed", err);
		set_error("eglBindAPI(ES) failed (0x%x)", (unsigned)err);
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
		EGLint err = eglGetError();

		egl_log(egl, "eglCreatePbufferSurface failed", err);
		set_error("eglCreatePbufferSurface failed (0x%x)", (unsigned)err);
		return false;
	}
	return true;
}

static bool create_window_surface(mobile_egl_t *egl, void *native_window)
{
	if (!native_window) {
		egl_log(egl, "window surface without a native window", 0);
		set_error("no native window");
		return false;
	}

	egl->surface = eglCreateWindowSurface(egl->display, egl->config,
					      (EGLNativeWindowType)native_window,
					      NULL);
	if (egl->surface == EGL_NO_SURFACE) {
		EGLint err = eglGetError();

		/* 0x3003 EGL_BAD_ALLOC, 0x300B EGL_BAD_NATIVE_WINDOW: usually a
		 * surface that is being destroyed or not yet ready. Retrying on
		 * the next surfaceChanged fixes it. */
		egl_log(egl, "eglCreateWindowSurface failed", err);
		set_error("eglCreateWindowSurface failed (0x%x)", (unsigned)err);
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

/*
 * Initialises one display handle and records why it failed. Android loaders can
 * expose the EXT entry point yet still refuse to initialise the platform display
 * (0x3008 EGL_NOT_INITIALIZED); the caller falls back to the default display.
 */
static bool initialize_display(mobile_egl_t *egl, EGLDisplay display,
			       const char *source, EGLint *major, EGLint *minor)
{
	EGLint err;

	if (display == EGL_NO_DISPLAY)
		return false;

	egl->display = display;
	if (eglInitialize(egl->display, major, minor)) {
		clear_error();
		return true;
	}

	err = eglGetError();
	egl_log(egl, source, err);
	set_error("eglInitialize failed (0x%x) via %s", (unsigned)err, source);
	egl->display = EGL_NO_DISPLAY;
	return false;
}

static int init_window(mobile_egl_t *egl, const struct mobile_egl_desc *desc)
{
	PFNEGLGETPLATFORMDISPLAYEXTPROC get_platform_display =
		(PFNEGLGETPLATFORMDISPLAYEXTPROC)eglGetProcAddress(
			"eglGetPlatformDisplayEXT");
	EGLint major = 0, minor = 0;
	bool ready = false;

	/* Android 10+ always has eglGetPlatformDisplay; the EXT path keeps the
	 * code portable to older loaders and to the host. */
	if (get_platform_display) {
		ready = initialize_display(
			egl,
			get_platform_display(EGL_PLATFORM_ANDROID_KHR,
					     EGL_DEFAULT_DISPLAY, NULL),
			"eglGetPlatformDisplayEXT(EGL_PLATFORM_ANDROID_KHR)",
			&major, &minor);
	}

	if (!ready) {
		/* Same display on Android, different way in. Some drivers only
		 * initialise through this path. */
		ready = initialize_display(
			egl, eglGetDisplay(EGL_DEFAULT_DISPLAY),
			"eglGetDisplay(EGL_DEFAULT_DISPLAY)", &major, &minor);
	}

	if (!ready) {
		egl_log(egl, "no EGL display", 0);
		if (!g_last_error[0])
			set_error("no EGL display");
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

	clear_error();

	if (!desc || !out || desc->width == 0 || desc->height == 0) {
		set_error("zero-size surface (%ux%u)",
			  desc ? desc->width : 0u, desc ? desc->height : 0u);
		return MOBILE_EGL_ERROR;
	}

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

	clear_error();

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

const char *mobile_egl_last_error(void)
{
	return g_last_error;
}
