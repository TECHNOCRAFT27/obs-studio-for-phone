#include <jni.h>

#include <android/native_window.h>
#include <android/native_window_jni.h>

#include <cstdlib>
#include <mutex>

#include "android-camera.h"
#include "mobile-display.h"
#include "obs-mobile.h"
#include "test-pattern.h"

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
 */

namespace {

std::mutex g_lock;
mobile_ctx_t *g_ctx = nullptr;
mobile_display_t *g_display = nullptr;
obs_source_t *g_camera_source = nullptr;
ANativeWindow *g_window = nullptr;
uint32_t g_width = 0;
uint32_t g_height = 0;

void release_window_locked()
{
	if (g_window) {
		ANativeWindow_release(g_window);
		g_window = nullptr;
	}
}

bool attach_locked(JNIEnv *env, jobject surface, uint32_t width,
		   uint32_t height)
{
	ANativeWindow *window = ANativeWindow_fromSurface(env, surface);

	if (!window)
		return false;

	if (g_display) {
		bool ok = mobile_display_recreate_surface(g_display, window,
							  width, height);
		if (!ok) {
			ANativeWindow_release(window);
			return false;
		}
		release_window_locked();
		g_window = window;
	} else {
		struct mobile_display_desc desc = {};

		desc.native_window = window;
		desc.width = width;
		desc.height = height;
		desc.offscreen = false;
		desc.quiet = false;
		desc.color_space = MOBILE_CS_709_LIMITED;

		int rc = mobile_display_create(&desc, &g_display);
		if (rc != MOBILE_EGL_OK) {
			ANativeWindow_release(window);
			g_display = nullptr;
			return false;
		}
		g_window = window;
	}

	g_width = width;
	g_height = height;
	return true;
}

} // namespace

extern "C" {

JNIEXPORT jstring JNICALL
Java_com_technocraft27_obsphone_EngineBridge_nativeVersion(JNIEnv *env,
							   jobject)
{
	return env->NewStringUTF(mobile_version());
}

JNIEXPORT jboolean JNICALL
Java_com_technocraft27_obsphone_EngineBridge_nativeStart(
	JNIEnv *env, jobject, jstring config_path, jstring data_path, jint width,
	jint height, jint fps)
{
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
	config.base_width = (uint32_t)width;
	config.base_height = (uint32_t)height;
	config.output_width = (uint32_t)width;
	config.output_height = (uint32_t)height;
	config.fps_num = (uint32_t)(fps > 0 ? fps : 30);
	config.fps_den = 1;
	config.audio_sample_rate = 48000;
	config.audio_speakers = SPEAKERS_STEREO;

	ok = g_ctx ? true : mobile_startup(&config, &g_ctx);

	env->ReleaseStringUTFChars(config_path, config_utf);
	env->ReleaseStringUTFChars(data_path, data_utf);
	return ok ? JNI_TRUE : JNI_FALSE;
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
	if (g_camera_source) {
		obs_source_release(g_camera_source);
		g_camera_source = nullptr;
	}
	if (g_ctx) {
		mobile_shutdown(g_ctx);
		g_ctx = nullptr;
	}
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

	if (!g_display || width <= 0 || height <= 0)
		return JNI_FALSE;
	g_width = (uint32_t)width;
	g_height = (uint32_t)height;
	return mobile_display_resize(g_display, g_width, g_height) ? JNI_TRUE
								   : JNI_FALSE;
}

JNIEXPORT void JNICALL
Java_com_technocraft27_obsphone_EngineBridge_nativeDetachSurface(JNIEnv *,
								jobject)
{
	std::lock_guard<std::mutex> lock(g_lock);

	/* Keep the GL objects; only the platform window goes away. */
	if (g_display)
		mobile_display_detach(g_display);
	release_window_locked();
}

JNIEXPORT jobject JNICALL
Java_com_technocraft27_obsphone_EngineBridge_nativeCameraSurface(JNIEnv *env,
								 jobject)
{
	std::lock_guard<std::mutex> lock(g_lock);
	ANativeWindow *window;

	if (!g_ctx)
		return nullptr;

	if (!g_camera_source) {
		g_camera_source = obs_source_create("android_camera", "camera",
						    nullptr, nullptr);
		if (!g_camera_source)
			return nullptr;
	}

	window = mobile_android_camera_window();
	if (!window)
		return nullptr;
	return ANativeWindow_toSurface(env, window);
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
