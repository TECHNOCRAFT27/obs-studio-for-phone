#include <jni.h>

#include <android/log.h>
#include <android/native_window.h>
#include <android/native_window_jni.h>

#include <cstdio>
#include <cstdlib>
#include <mutex>

#ifndef OBS_MOBILE_WITH_LIBOBS
#define OBS_MOBILE_WITH_LIBOBS 1
#endif

#ifndef OBS_PHONE_VERSION
#define OBS_PHONE_VERSION "0.3.0"
#endif

#include "egl-context.h"
#include "mobile-display.h"
#include "test-pattern.h"

#if OBS_MOBILE_WITH_LIBOBS
#include "obs-mobile.h"
#include "android-camera.h"
#endif

/*
 * JNI bridge: com.technocraft27.obsphone.EngineBridge
 *
 * Threading contract: every native* function except nativeVersion runs on the
 * app's engine thread. The Kotlin side owns that thread (a HandlerThread) and
 * marshals calls onto it; the mutex below only protects the handle swap.
 *
 * The JNI layer is deliberately thin: it translates handles and paths and
 * forwards to core/obs-mobile and gfx/mobile-display. No libobs logic lives
 * here.
 *
 * Two build modes:
 *   OBS_MOBILE_WITH_LIBOBS=1  full engine (needs libobs for the NDK ABI);
 *   OBS_MOBILE_WITH_LIBOBS=0  preview-only: attach a surface and render the
 *                             NV12 test pattern through EGL/GLES, so the
 *                             renderer can be checked on a phone before the
 *                             libobs-for-Android build exists.
 */

namespace {

std::mutex g_lock;
mobile_display_t *g_display = nullptr;
ANativeWindow *g_window = nullptr;
uint32_t g_width = 0;
uint32_t g_height = 0;
/* Why the last attach failed, shown verbatim in the app's status line. */
char g_last_error[256];

#if OBS_MOBILE_WITH_LIBOBS
mobile_ctx_t *g_ctx = nullptr;
/* Camera and mic sources are owned by the core context (it swaps them onto
 * the display); this layer only forwards sizes and hands Kotlin the camera
 * surface. */
#endif

void set_error(const char *msg)
{
	snprintf(g_last_error, sizeof(g_last_error), "%s", msg);
	__android_log_print(ANDROID_LOG_ERROR, "obsphone", "%s", msg);
}

void clear_error()
{
	g_last_error[0] = '\0';
}

void release_window_locked()
{
	if (g_window) {
		ANativeWindow_release(g_window);
		g_window = nullptr;
	}
}

/*
 * Takes ownership of the size question: SurfaceView can report 0x0 at
 * surfaceCreated on some devices, and a zero-size request failed permanently
 * before this. Ask the window itself, and only fail when it is really 0.
 */
bool attach_window_locked(ANativeWindow *window, uint32_t width,
			  uint32_t height)
{
	if (width == 0 || height == 0) {
		width = (uint32_t)ANativeWindow_getWidth(window);
		height = (uint32_t)ANativeWindow_getHeight(window);
	}
	if (width == 0 || height == 0) {
		set_error("surface has no size yet");
		return false;
	}

#if OBS_MOBILE_WITH_LIBOBS
	/* Once the engine is running it owns the window: the graphics thread
	 * renders registered sources into it, so the Phase 1 preview display
	 * must step aside. */
	if (g_ctx) {
		if (g_display) {
			mobile_display_destroy(g_display);
			g_display = nullptr;
		}
		if (!mobile_engine_attach_display(g_ctx, window, width, height)) {
			set_error("engine display attach failed");
			return false;
		}
		g_width = width;
		g_height = height;
		return true;
	}
#endif

	if (g_display) {
		if (!mobile_display_recreate_surface(g_display, window, width,
						    height)) {
			const char *why = mobile_egl_last_error();

			set_error(why[0] ? why : "surface re-attach failed");
			return false;
		}
	} else {
		struct mobile_display_desc desc = {};

		desc.native_window = window;
		desc.width = width;
		desc.height = height;
		desc.offscreen = false;
		desc.quiet = false;
		desc.color_space = MOBILE_CS_709_LIMITED;

		if (mobile_display_create(&desc, &g_display) != MOBILE_EGL_OK) {
			/* EGL_NOT_INITIALIZED is often transient straight after a
			 * resume or a display hand-off; one retry clears it. */
			if (mobile_display_create(&desc, &g_display) !=
			    MOBILE_EGL_OK) {
				const char *why = mobile_egl_last_error();

				set_error(why[0] ? why : "display create failed");
				g_display = nullptr;
				return false;
			}
		}
	}

	g_width = width;
	g_height = height;
	return true;
}

bool attach_locked(JNIEnv *env, jobject surface, uint32_t width,
		   uint32_t height)
{
	ANativeWindow *window = ANativeWindow_fromSurface(env, surface);

	if (!window) {
		set_error("ANativeWindow_fromSurface returned null");
		return false;
	}

	if (!attach_window_locked(window, width, height)) {
		ANativeWindow_release(window);
		return false;
	}

	release_window_locked();
	g_window = window;
	clear_error();
	return true;
}

} // namespace

extern "C" {

JNIEXPORT jstring JNICALL
Java_com_technocraft27_obsphone_EngineBridge_nativeVersion(JNIEnv *env,
							   jobject)
{
#if OBS_MOBILE_WITH_LIBOBS
	return env->NewStringUTF(mobile_version());
#else
	return env->NewStringUTF(OBS_PHONE_VERSION " (preview)");
#endif
}

/*
 * True when this build has no libobs: the app can draw the test pattern but
 * cannot open a camera, so it must not ask for camera/mic permission.
 */
JNIEXPORT jboolean JNICALL
Java_com_technocraft27_obsphone_EngineBridge_nativeIsPreview(JNIEnv *, jobject)
{
#if OBS_MOBILE_WITH_LIBOBS
	return JNI_FALSE;
#else
	return JNI_TRUE;
#endif
}

/*
 * One-line GPU report for the on-device status text: which GL ES driver and
 * version the preview actually got, or why there is no display yet. A black
 * screen with a readable line here is a much better bug report than a black
 * screen alone.
 */
JNIEXPORT jstring JNICALL
Java_com_technocraft27_obsphone_EngineBridge_nativeGlInfo(JNIEnv *env, jobject)
{
	std::lock_guard<std::mutex> lock(g_lock);
	char buf[256];

#if OBS_MOBILE_WITH_LIBOBS
	if (g_ctx) {
		const char *stats = mobile_engine_stats_label(g_ctx);

		if (stats[0]) {
			snprintf(buf, sizeof(buf), "%s | %s | %s",
				 mobile_engine_gpu_info(g_ctx),
				 mobile_engine_source_label(g_ctx), stats);
		} else {
			snprintf(buf, sizeof(buf), "%s | %s",
				 mobile_engine_gpu_info(g_ctx),
				 mobile_engine_source_label(g_ctx));
		}
		/* Never hide the last failure behind a healthy GPU line. */
		if (g_last_error[0]) {
			char with_error[256];

			snprintf(with_error, sizeof(with_error), "%s | ERR: %s",
				 buf, g_last_error);
			snprintf(buf, sizeof(buf), "%s", with_error);
		}
		return env->NewStringUTF(buf);
	}
#endif

	if (!g_display) {
		const char *why = g_last_error[0] ? g_last_error
						  : mobile_egl_last_error();

		snprintf(buf, sizeof(buf), "%s",
			 why[0] ? why : "no display attached");
		return env->NewStringUTF(buf);
	}

	snprintf(buf, sizeof(buf), "%s | %s", mobile_display_egl_version(g_display),
		 mobile_display_egl_renderer(g_display));
	return env->NewStringUTF(buf);
}

JNIEXPORT jboolean JNICALL
Java_com_technocraft27_obsphone_EngineBridge_nativeStart(
	JNIEnv *env, jobject, jstring config_path, jstring data_path, jint width,
	jint height, jint fps)
{
#if OBS_MOBILE_WITH_LIBOBS
	std::lock_guard<std::mutex> lock(g_lock);
	struct mobile_config config = {};
	const char *config_utf = env->GetStringUTFChars(config_path, nullptr);
	const char *data_utf = env->GetStringUTFChars(data_path, nullptr);
	bool ok;

	if (!config_utf || !data_utf) {
		if (config_utf)
			env->ReleaseStringUTFChars(config_path, config_utf);
		if (data_utf)
			env->ReleaseStringUTFChars(data_path, data_utf);
		return JNI_FALSE;
	}

	config.locale = "en-US";
	config.data_path = data_utf;
	config.config_path = config_utf;
	config.graphics_module = "libobs-gles";
	/* Canvas is capped at 1920 on the long edge, independent of the
	 * tablet's raw panel size: hardware encoders reject 2560x1600-class
	 * sizes. The preview still stretches to the real surface. */
	{
		uint32_t cw = (uint32_t)width, ch = (uint32_t)height;
		uint32_t longest = cw > ch ? cw : ch;

		if (longest > 1920) {
			float scale = 1920.0f / (float)longest;

			cw = (uint32_t)(cw * scale) & ~1u;
			ch = (uint32_t)(ch * scale) & ~1u;
		}
		config.base_width = cw;
		config.base_height = ch;
		config.output_width = cw;
		config.output_height = ch;
	}
	config.fps_num = (uint32_t)(fps > 0 ? fps : 30);
	config.fps_den = 1;
	config.audio_sample_rate = 48000;
	config.audio_speakers = SPEAKERS_STEREO;
	config.video_bitrate = 2500000;
	config.audio_bitrate = 128000;

	ok = g_ctx ? true : mobile_startup(&config, &g_ctx);

	env->ReleaseStringUTFChars(config_path, config_utf);
	env->ReleaseStringUTFChars(data_path, data_utf);

	if (ok && g_window) {
		/* A surface can arrive before the engine starts (the app attaches
		 * as soon as the SurfaceView exists). Attach it now that libobs is
		 * running, and retire the preview display. */
		if (g_display) {
			mobile_display_destroy(g_display);
			g_display = nullptr;
		}
		if (!mobile_engine_attach_display(g_ctx, g_window, g_width,
						  g_height)) {
			set_error("engine display attach failed");
			ok = false;
		}
	}

	return ok ? JNI_TRUE : JNI_FALSE;
#else
	(void)env;
	(void)config_path;
	(void)data_path;
	(void)width;
	(void)height;
	(void)fps;
	/* Preview build: libobs for Android is Phase 2 (libobs-gles). */
	return JNI_FALSE;
#endif
}

JNIEXPORT void JNICALL
Java_com_technocraft27_obsphone_EngineBridge_nativeStop(JNIEnv *, jobject)
{
	std::lock_guard<std::mutex> lock(g_lock);

	if (g_display) {
		mobile_display_destroy(g_display);
		g_display = nullptr;
	}
	release_window_locked();

#if OBS_MOBILE_WITH_LIBOBS
	if (g_ctx) {
		/* Releases capture sources before obs_shutdown(). */
		mobile_shutdown(g_ctx);
		g_ctx = nullptr;
	}
#endif
}

JNIEXPORT jboolean JNICALL
Java_com_technocraft27_obsphone_EngineBridge_nativeAttachSurface(
	JNIEnv *env, jobject, jobject surface, jint width, jint height)
{
	std::lock_guard<std::mutex> lock(g_lock);

	if (!surface || width <= 0 || height <= 0)
		return JNI_FALSE;
	return attach_locked(env, surface, (uint32_t)width, (uint32_t)height)
		       ? JNI_TRUE
		       : JNI_FALSE;
}

JNIEXPORT jboolean JNICALL
Java_com_technocraft27_obsphone_EngineBridge_nativeResizeSurface(JNIEnv *,
								 jobject,
								 jint width,
								 jint height)
{
	std::lock_guard<std::mutex> lock(g_lock);

	if (width <= 0 || height <= 0)
		return JNI_FALSE;

	uint32_t previous_width = g_width;
	uint32_t previous_height = g_height;

	g_width = (uint32_t)width;
	g_height = (uint32_t)height;

#if OBS_MOBILE_WITH_LIBOBS
	/* The engine owns the window once it runs; keep its display and only
	 * change the render area instead of rebuilding the EGL surface. */
	if (g_ctx) {
		if (!g_window) {
			set_error("no window to attach");
			return JNI_FALSE;
		}
		/* Orientation swap (critic R1): EGL window geometry never changes
		 * on resize, so a 90-degree turn black-screened forever.
		 * Detach+reattach recreates the swapchain at the new shape. */
		bool orientation_swapped =
			previous_width > 0 && previous_height > 0 &&
			((previous_width > previous_height) !=
			 (g_width > g_height));
		if (orientation_swapped) {
			mobile_engine_detach_display(g_ctx);
			if (!mobile_engine_attach_display(g_ctx, g_window,
							  g_width, g_height)) {
				set_error("engine display re-attach failed");
				return JNI_FALSE;
			}
			return JNI_TRUE;
		}
		return mobile_engine_resize_display(g_ctx, g_width, g_height)
			       ? JNI_TRUE
			       : JNI_FALSE;
	}
#endif

	/* A failed attach used to be permanent: surfaceChanged only resized a
	 * display that did not exist. Retry the attach instead. */
	if (!g_display) {
		if (!g_window) {
			set_error("no window to attach");
			return JNI_FALSE;
		}
		return attach_window_locked(g_window, g_width, g_height)
			       ? JNI_TRUE
			       : JNI_FALSE;
	}

	return mobile_display_resize(g_display, g_width, g_height) ? JNI_TRUE
								   : JNI_FALSE;
}

/*
 * Detaching is surface-aware on purpose: Android can deliver
 * surfaceDestroyed(old) *after* surfaceCreated(new) during a rotation, and the
 * old callback used to tear down the display that the new surface had just
 * attached — leaving a black screen with a live GPU. Only detach the window we
 * are actually drawing into; ignore stale ones.
 */
JNIEXPORT void JNICALL
Java_com_technocraft27_obsphone_EngineBridge_nativeDetachSurface(JNIEnv *env,
								 jobject,
								 jobject surface)
{
	std::lock_guard<std::mutex> lock(g_lock);

	if (surface) {
		ANativeWindow *window = ANativeWindow_fromSurface(env, surface);

		if (window != g_window) {
			if (window)
				ANativeWindow_release(window);
			return;
		}
		/* g_window holds its own reference; this one was only for the
		 * comparison. */
		ANativeWindow_release(window);
	}

	/* Keep the GL objects; only the platform window goes away. */
#if OBS_MOBILE_WITH_LIBOBS
	if (g_ctx)
		mobile_engine_detach_display(g_ctx);
#endif
	if (g_display)
		mobile_display_detach(g_display);
	release_window_locked();
}

/*
 * Starts the real capture sources: the `android_camera` source (which swaps
 * onto the preview display) and the `android_mic` source. The size and
 * rotation come from Camera2 (chosen capture size, sensor-minus-display
 * orientation), so this must run before nativeCameraSurface.
 */
JNIEXPORT jboolean JNICALL
Java_com_technocraft27_obsphone_EngineBridge_nativeStartCapture(
	JNIEnv *, jobject, jint width, jint height, jint fps, jint rotation_cw)
{
#if OBS_MOBILE_WITH_LIBOBS
	std::lock_guard<std::mutex> lock(g_lock);

	if (!g_ctx || width <= 0 || height <= 0)
		return JNI_FALSE;

	if (!mobile_engine_start_camera(g_ctx, (uint32_t)width,
					(uint32_t)height,
					(uint32_t)(fps > 0 ? fps : 30),
					(uint32_t)rotation_cw)) {
		set_error("camera source create failed");
		return JNI_FALSE;
	}

	/* A denied/absent mic must not take the camera down with it. */
	mobile_engine_start_mic(g_ctx, 48000, 1);
	clear_error();
	return JNI_TRUE;
#else
	(void)width;
	(void)height;
	(void)fps;
	(void)rotation_cw;
	return JNI_FALSE;
#endif
}

/* Device rotated: re-aim the running camera without reopening it. */
JNIEXPORT void JNICALL
Java_com_technocraft27_obsphone_EngineBridge_nativeSetCameraRotation(
	JNIEnv *, jobject, jint rotation_cw)
{
#if OBS_MOBILE_WITH_LIBOBS
	std::lock_guard<std::mutex> lock(g_lock);

	if (g_ctx)
		mobile_engine_set_camera_rotation(g_ctx,
						  (uint32_t)rotation_cw);
#else
	(void)rotation_cw;
#endif
}

/* Releases camera + mic (activity backgrounded). The preview keeps showing
 * the test pattern; the camera restarts with the next surface push. */
JNIEXPORT void JNICALL
Java_com_technocraft27_obsphone_EngineBridge_nativeStopCapture(JNIEnv *,
							       jobject)
{
#if OBS_MOBILE_WITH_LIBOBS
	std::lock_guard<std::mutex> lock(g_lock);

	if (g_ctx)
		mobile_engine_stop_capture(g_ctx);
#endif
}

/* Frames handed to libobs by the camera source so far; 0 = no frames yet
 * (also the preview-build answer). Used by the Kotlin stall watchdog. */
JNIEXPORT jlong JNICALL
Java_com_technocraft27_obsphone_EngineBridge_nativeCameraFrames(JNIEnv *,
								 jobject)
{
#if OBS_MOBILE_WITH_LIBOBS
	return (jlong)mobile_android_camera_frames();
#else
	return 0;
#endif
}

JNIEXPORT void JNICALL
Java_com_technocraft27_obsphone_EngineBridge_nativeSetVideoCodec(
	JNIEnv *env, jobject, jstring codec)
{
#if OBS_MOBILE_WITH_LIBOBS
	std::lock_guard<std::mutex> lock(g_lock);
	const char *utf = env->GetStringUTFChars(codec, nullptr);

	if (g_ctx && utf)
		mobile_engine_set_video_codec(g_ctx, utf);
	if (utf)
		env->ReleaseStringUTFChars(codec, utf);
#else
	(void)env;
	(void)codec;
#endif
}

JNIEXPORT void JNICALL
Java_com_technocraft27_obsphone_EngineBridge_nativeSetBitrates(JNIEnv *,
							       jobject,
							       jint video_bps,
							       jint audio_bps)
{
#if OBS_MOBILE_WITH_LIBOBS
	std::lock_guard<std::mutex> lock(g_lock);

	if (g_ctx)
		mobile_engine_set_bitrates(
			g_ctx, video_bps > 0 ? (uint32_t)video_bps : 0,
			audio_bps > 0 ? (uint32_t)audio_bps : 0);
#else
	(void)video_bps;
	(void)audio_bps;
#endif
}

JNIEXPORT jboolean JNICALL
Java_com_technocraft27_obsphone_EngineBridge_nativeStartRecording(
	JNIEnv *env, jobject, jstring path)
{
#if OBS_MOBILE_WITH_LIBOBS
	std::lock_guard<std::mutex> lock(g_lock);
	const char *path_utf = env->GetStringUTFChars(path, nullptr);
	bool ok;

	if (!g_ctx || !path_utf) {
		if (path_utf)
			env->ReleaseStringUTFChars(path, path_utf);
		return JNI_FALSE;
	}

	ok = mobile_engine_start_recording(g_ctx, path_utf);
	env->ReleaseStringUTFChars(path, path_utf);
	if (ok)
		clear_error();
	else
		set_error("recording start failed");
	return ok ? JNI_TRUE : JNI_FALSE;
#else
	(void)env;
	(void)path;
	return JNI_FALSE;
#endif
}

JNIEXPORT void JNICALL
Java_com_technocraft27_obsphone_EngineBridge_nativeStopRecording(JNIEnv *,
								 jobject)
{
#if OBS_MOBILE_WITH_LIBOBS
	std::lock_guard<std::mutex> lock(g_lock);

	if (g_ctx)
		mobile_engine_stop_recording(g_ctx);
#endif
}

JNIEXPORT jboolean JNICALL
Java_com_technocraft27_obsphone_EngineBridge_nativeIsRecording(JNIEnv *,
							       jobject)
{
#if OBS_MOBILE_WITH_LIBOBS
	std::lock_guard<std::mutex> lock(g_lock);

	return g_ctx && mobile_engine_is_recording(g_ctx) ? JNI_TRUE
							   : JNI_FALSE;
#else
	return JNI_FALSE;
#endif
}

JNIEXPORT jboolean JNICALL
Java_com_technocraft27_obsphone_EngineBridge_nativeStartStreaming(
	JNIEnv *env, jobject, jstring server_url, jstring stream_key)
{
#if OBS_MOBILE_WITH_LIBOBS
	std::lock_guard<std::mutex> lock(g_lock);
	const char *url_utf = env->GetStringUTFChars(server_url, nullptr);
	const char *key_utf = env->GetStringUTFChars(stream_key, nullptr);
	bool ok;

	if (!g_ctx || !url_utf || !key_utf) {
		if (url_utf)
			env->ReleaseStringUTFChars(server_url, url_utf);
		if (key_utf)
			env->ReleaseStringUTFChars(stream_key, key_utf);
		return JNI_FALSE;
	}

	ok = mobile_engine_start_streaming(g_ctx, url_utf, key_utf);
	env->ReleaseStringUTFChars(server_url, url_utf);
	env->ReleaseStringUTFChars(stream_key, key_utf);
	if (ok)
		clear_error();
	else
		set_error("streaming start failed");
	return ok ? JNI_TRUE : JNI_FALSE;
#else
	(void)env;
	(void)server_url;
	(void)stream_key;
	return JNI_FALSE;
#endif
}

JNIEXPORT void JNICALL
Java_com_technocraft27_obsphone_EngineBridge_nativeStopStreaming(JNIEnv *,
								 jobject)
{
#if OBS_MOBILE_WITH_LIBOBS
	std::lock_guard<std::mutex> lock(g_lock);

	if (g_ctx)
		mobile_engine_stop_streaming(g_ctx);
#endif
}

JNIEXPORT jboolean JNICALL
Java_com_technocraft27_obsphone_EngineBridge_nativeIsStreaming(JNIEnv *,
							       jobject)
{
#if OBS_MOBILE_WITH_LIBOBS
	std::lock_guard<std::mutex> lock(g_lock);

	return g_ctx && mobile_engine_is_streaming(g_ctx) ? JNI_TRUE
							   : JNI_FALSE;
#else
	return JNI_FALSE;
#endif
}

JNIEXPORT jobject JNICALL
Java_com_technocraft27_obsphone_EngineBridge_nativeCameraSurface(JNIEnv *env,
								 jobject)
{
#if OBS_MOBILE_WITH_LIBOBS
	std::lock_guard<std::mutex> lock(g_lock);
	ANativeWindow *window;

	if (!g_ctx)
		return nullptr;

	window = (ANativeWindow *)mobile_engine_camera_window(g_ctx);
	if (!window)
		return nullptr;
	return ANativeWindow_toSurface(env, window);
#else
	(void)env;
	return nullptr;
#endif
}

JNIEXPORT jboolean JNICALL
Java_com_technocraft27_obsphone_EngineBridge_nativeStartScreen(JNIEnv *,
							       jobject,
							       jint width,
							       jint height,
							       jint fps)
{
#if OBS_MOBILE_WITH_LIBOBS
	std::lock_guard<std::mutex> lock(g_lock);

	if (!g_ctx || width <= 0 || height <= 0)
		return JNI_FALSE;
	if (!mobile_engine_start_screen(g_ctx, (uint32_t)width,
					(uint32_t)height,
					(uint32_t)(fps > 0 ? fps : 30))) {
		set_error("screen source create failed");
		return JNI_FALSE;
	}
	return JNI_TRUE;
#else
	(void)width;
	(void)height;
	(void)fps;
	return JNI_FALSE;
#endif
}

JNIEXPORT jobject JNICALL
Java_com_technocraft27_obsphone_EngineBridge_nativeScreenSurface(JNIEnv *env,
								 jobject)
{
#if OBS_MOBILE_WITH_LIBOBS
	std::lock_guard<std::mutex> lock(g_lock);
	ANativeWindow *window;

	if (!g_ctx)
		return nullptr;
	window = (ANativeWindow *)mobile_engine_screen_window(g_ctx);
	if (!window)
		return nullptr;
	return ANativeWindow_toSurface(env, window);
#else
	(void)env;
	return nullptr;
#endif
}

JNIEXPORT void JNICALL
Java_com_technocraft27_obsphone_EngineBridge_nativeStopScreen(JNIEnv *,
							      jobject)
{
#if OBS_MOBILE_WITH_LIBOBS
	std::lock_guard<std::mutex> lock(g_lock);

	if (g_ctx)
		mobile_engine_stop_screen(g_ctx);
#endif
}

JNIEXPORT jboolean JNICALL
Java_com_technocraft27_obsphone_EngineBridge_nativeStartImage(
	JNIEnv *env, jobject, jstring path, jint width, jint height, jint fps,
	jstring mode)
{
#if OBS_MOBILE_WITH_LIBOBS
	std::lock_guard<std::mutex> lock(g_lock);
	const char *path_utf = env->GetStringUTFChars(path, nullptr);
	const char *mode_utf = mode ? env->GetStringUTFChars(mode, nullptr) : nullptr;
	bool ok;

	if (!g_ctx || !path_utf || width <= 0 || height <= 0) {
		if (path_utf)
			env->ReleaseStringUTFChars(path, path_utf);
		if (mode_utf)
			env->ReleaseStringUTFChars(mode, mode_utf);
		return JNI_FALSE;
	}

	ok = mobile_engine_start_image(g_ctx, path_utf, (uint32_t)width,
				       (uint32_t)height,
				       (uint32_t)(fps > 0 ? fps : 30),
				       mode_utf ? mode_utf : "nv12");
	env->ReleaseStringUTFChars(path, path_utf);
	if (mode_utf)
		env->ReleaseStringUTFChars(mode, mode_utf);
	if (ok)
		clear_error();
	else
		set_error("image source create failed");
	return ok ? JNI_TRUE : JNI_FALSE;
#else
	(void)env;
	(void)path;
	(void)width;
	(void)height;
	(void)fps;
	(void)mode;
	return JNI_FALSE;
#endif
}

JNIEXPORT void JNICALL
Java_com_technocraft27_obsphone_EngineBridge_nativeStopImage(JNIEnv *, jobject)
{
#if OBS_MOBILE_WITH_LIBOBS
	std::lock_guard<std::mutex> lock(g_lock);

	if (g_ctx)
		mobile_engine_stop_image(g_ctx);
#endif
}

JNIEXPORT jboolean JNICALL
Java_com_technocraft27_obsphone_EngineBridge_nativeStartVideo(JNIEnv *env,
							      jobject,
							      jstring path,
							      jboolean loop)
{
#if OBS_MOBILE_WITH_LIBOBS
	std::lock_guard<std::mutex> lock(g_lock);
	const char *path_utf = env->GetStringUTFChars(path, nullptr);
	bool ok;

	if (!g_ctx || !path_utf) {
		if (path_utf)
			env->ReleaseStringUTFChars(path, path_utf);
		return JNI_FALSE;
	}

	ok = mobile_engine_start_video(g_ctx, path_utf, loop == JNI_TRUE);
	env->ReleaseStringUTFChars(path, path_utf);
	if (ok)
		clear_error();
	else
		set_error("video source create failed");
	return ok ? JNI_TRUE : JNI_FALSE;
#else
	(void)env;
	(void)path;
	(void)loop;
	return JNI_FALSE;
#endif
}

JNIEXPORT void JNICALL
Java_com_technocraft27_obsphone_EngineBridge_nativeStopVideo(JNIEnv *, jobject)
{
#if OBS_MOBILE_WITH_LIBOBS
	std::lock_guard<std::mutex> lock(g_lock);

	if (g_ctx)
		mobile_engine_stop_video(g_ctx);
#endif
}

/* Engine snapshot for the diagnostics dump (repo.txt). The latest JNI
 * error string rides along as the core API's caller-supplied field. */
JNIEXPORT jstring JNICALL
Java_com_technocraft27_obsphone_EngineBridge_nativeDiag(JNIEnv *env, jobject)
{
#if OBS_MOBILE_WITH_LIBOBS
	std::lock_guard<std::mutex> lock(g_lock);
	char buf[4096];

	if (!g_ctx) {
		snprintf(buf, sizeof(buf), "engine: not created\nlast_error: %s\n",
			 g_last_error[0] ? g_last_error : "(none)");
		return env->NewStringUTF(buf);
	}
	mobile_engine_diag(g_ctx, buf, sizeof(buf),
			   g_last_error[0] ? g_last_error : nullptr);
	return env->NewStringUTF(buf);
#else
	char buf[256];

	snprintf(buf, sizeof(buf),
		 "engine: not created (preview build)\nlast_error: %s\n",
		 g_last_error[0] ? g_last_error : "(none)");
	return env->NewStringUTF(buf);
#endif
}

/* Frames handed to libobs by the still-image source so far; 0 = no
 * image source live, none output yet, or the preview-build answer. */
JNIEXPORT jlong JNICALL
Java_com_technocraft27_obsphone_EngineBridge_nativeImageFrames(JNIEnv *,
								       jobject)
{
#if OBS_MOBILE_WITH_LIBOBS
	return (jlong)mobile_android_image_frames();
#else
	return 0;
#endif
}

/*
 * On-device smoke test that does not need Camera2 or a stream target: render
 * the deterministic NV12 pattern into the attached surface. Used by the
 * instrumentation test and by the "preview check" button in debug builds.
 */
JNIEXPORT jboolean JNICALL
Java_com_technocraft27_obsphone_EngineBridge_nativeRenderTestPattern(JNIEnv *,
								     jobject,
								     jint frame)
{
	std::lock_guard<std::mutex> lock(g_lock);
	size_t y_stride, uv_stride;
	uint8_t *y, *uv;
	bool ok;

#if OBS_MOBILE_WITH_LIBOBS
	/* The engine renders every vsync once its display is attached; there is
	 * no preview surface to submit a frame to. */
	if (g_ctx)
		return mobile_engine_has_display(g_ctx) ? JNI_TRUE : JNI_FALSE;
#endif

	if (!g_display || g_width == 0 || g_height == 0)
		return JNI_FALSE;

	y_stride = g_width + 32;
	uv_stride = (g_width / 2 + 16) * 2;
	y = (uint8_t *)malloc(y_stride * g_height);
	uv = (uint8_t *)malloc(uv_stride * (g_height / 2));
	if (!y || !uv) {
		free(y);
		free(uv);
		return JNI_FALSE;
	}

	mobile_test_pattern_nv12(y, y_stride, uv, uv_stride, g_width, g_height,
				 (uint32_t)frame);
	ok = mobile_display_submit_nv12(g_display, y, y_stride, uv, uv_stride,
					g_width, g_height) &&
	     mobile_display_present(g_display);

	free(y);
	free(uv);
	return ok ? JNI_TRUE : JNI_FALSE;
}

} // extern "C"
