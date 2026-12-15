#include "obs-mobile.h"

#include <stdarg.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include <obs-module.h>
#include <util/dstr.h>
#include <util/platform.h>

#if defined(__ANDROID__)
#include "android-camera.h"
/* capture-video.c's latest-instance frames accessor. It is not declared
 * in android-camera.h yet (that header is another owner's file); this
 * local declaration matches its definition exactly. */
extern uint64_t mobile_android_video_frames(void);
#endif

#define MOBILE_VERSION "0.4.2"

struct mobile_ctx {
	char *graphics_module;
	char *data_path;
	bool video_configured;
	bool audio_configured;
	uint32_t fps_num;
	uint32_t fps_den;
	obs_display_t *display;
	/* The source the display draw callback renders right now. Points at
	 * fake_source (test pattern) or camera_source while capture runs. */
	obs_source_t *display_source;
	obs_source_t *fake_source;
	obs_source_t *camera_source;
	obs_source_t *screen_source;
	obs_source_t *image_source;
	obs_source_t *video_source;
	obs_source_t *mic_source;
	/* Main-canvas scene holding display_source, so recording/streaming
	 * encode the picture the preview shows. */
	obs_scene_t *scene;
	obs_sceneitem_t *scene_item;
	obs_encoder_t *video_encoder;
	obs_encoder_t *audio_encoder;
	obs_output_t *recording_output;
	obs_output_t *streaming_output;
	obs_service_t *stream_service;
	uint32_t output_width;
	uint32_t output_height;
	uint32_t audio_sample_rate;
	uint32_t video_bitrate;
	uint32_t audio_bitrate;
	char *video_codec;
	int64_t created_ns;
	int64_t rec_start_ns;
	int64_t stream_start_ns;
	char stats_label[160];
	uint32_t cam_width;
	uint32_t cam_height;
	uint32_t cam_fps;
	uint32_t cam_rotation;
	uint32_t scr_width;
	uint32_t img_width;
	uint32_t img_height;
	uint32_t img_fps;
	char *img_path;
	char *img_mode;
	char *vid_path;
	bool vid_loop;
	uint32_t scr_height;
	uint32_t scr_fps;
	uint32_t fake_width;
	uint32_t fake_height;
	bool mic_active;
	char gpu_info[256];
	char source_label[128];
};

const char *mobile_version(void)
{
	return MOBILE_VERSION;
}

static bool configure_video(mobile_ctx_t *ctx, uint32_t base_width,
			    uint32_t base_height, uint32_t output_width,
			    uint32_t output_height, uint32_t fps_num,
			    uint32_t fps_den, enum video_format format)
{
	struct obs_video_info ovi;

	if (!ctx || !ctx->graphics_module || fps_num == 0 || fps_den == 0)
		return false;

	memset(&ovi, 0, sizeof(ovi));
	ovi.graphics_module = ctx->graphics_module;
	ovi.fps_num = fps_num;
	ovi.fps_den = fps_den;
	ovi.base_width = base_width;
	ovi.base_height = base_height;
	ovi.output_width = output_width;
	ovi.output_height = output_height;
	ovi.output_format = format;
	ovi.adapter = 0;
	ovi.gpu_conversion = true;
	ovi.colorspace = VIDEO_CS_709;
	ovi.range = VIDEO_RANGE_PARTIAL;
	ovi.scale_type = OBS_SCALE_BICUBIC;

	/* obs_reset_video() returns OBS_VIDEO_SUCCESS (0), not a bool: testing
	 * it as `!result` treats success as failure and startup always bails
	 * after a good video reset. */
	if (obs_reset_video(&ovi) != OBS_VIDEO_SUCCESS)
		return false;

	ctx->video_configured = true;
	return true;
}

static bool configure_audio(mobile_ctx_t *ctx, uint32_t sample_rate,
			    enum speaker_layout speakers)
{
	struct obs_audio_info2 oai;

	if (!ctx || sample_rate == 0)
		return false;

	memset(&oai, 0, sizeof(oai));
	oai.samples_per_sec = sample_rate;
	oai.speakers = speakers;
	oai.max_buffering_ms = 0;
	oai.fixed_buffering = false;

	if (!obs_reset_audio2(&oai))
		return false;

	ctx->audio_configured = true;
	return true;
}

bool mobile_video_configure(mobile_ctx_t *ctx, uint32_t base_width,
			    uint32_t base_height, uint32_t output_width,
			    uint32_t output_height, uint32_t fps_num,
			    uint32_t fps_den, enum video_format format)
{
	return configure_video(ctx, base_width, base_height, output_width,
			       output_height, fps_num, fps_den, format);
}

bool mobile_audio_configure(mobile_ctx_t *ctx, uint32_t sample_rate,
			    enum speaker_layout speakers)
{
	return configure_audio(ctx, sample_rate, speakers);
}

bool mobile_startup(const struct mobile_config *config, mobile_ctx_t **out)
{
	mobile_ctx_t *ctx;

	if (!config || !out || !config->graphics_module)
		return false;

	ctx = calloc(1, sizeof(*ctx));
	if (!ctx)
		return false;
	ctx->created_ns = os_gettime_ns();

	ctx->graphics_module = strdup(config->graphics_module);
	if (config->data_path)
		ctx->data_path = strdup(config->data_path);
	ctx->fps_num = config->fps_num;
	ctx->fps_den = config->fps_den;
	ctx->output_width = config->output_width;
	ctx->output_height = config->output_height;
	ctx->audio_sample_rate = config->audio_sample_rate;
	ctx->video_bitrate = config->video_bitrate;
	ctx->audio_bitrate = config->audio_bitrate;
	ctx->video_codec = strdup(config->video_codec ? config->video_codec
						      : "h264");

	if (!ctx->graphics_module) {
		free(ctx);
		return false;
	}

	if (!obs_startup(config->locale, config->config_path, NULL)) {
		free(ctx->graphics_module);
		free(ctx->data_path);
		free(ctx);
		return false;
	}

	/* The effects (default.effect, format_conversion.effect, ...) are loaded
	 * during obs_reset_video, so the data directory must be known by then.
	 * On Android the JNI side extracts libobs/data from the APK assets.
	 *
	 * obs_find_data_file() concatenates the registered path with the bare
	 * file name, so the path must end in a separator.
	 *
	 * obs_add_data_path() is marked deprecated in this libobs version but has
	 * no public replacement yet, and it is the only way to register a core
	 * data directory. */
	if (ctx->data_path) {
		struct dstr data_path = {0};

		dstr_copy(&data_path, ctx->data_path);
		if (data_path.len && data_path.array[data_path.len - 1] != '/')
			dstr_cat_ch(&data_path, '/');

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
		obs_add_data_path(data_path.array);
#pragma GCC diagnostic pop

		dstr_free(&data_path);
	}

	obs_mobile_register_modules();

	if (!configure_video(ctx, config->base_width, config->base_height,
			     config->output_width, config->output_height,
			     config->fps_num, config->fps_den,
			     VIDEO_FORMAT_NV12) ||
	    !configure_audio(ctx, config->audio_sample_rate,
			     config->audio_speakers)) {
		obs_shutdown();
		free(ctx->graphics_module);
		free(ctx->data_path);
		free(ctx);
		return false;
	}

	/* Cache the driver string while the graphics context is current; the UI
	 * asks for it later from the same engine thread. */
	obs_enter_graphics();
	snprintf(ctx->gpu_info, sizeof(ctx->gpu_info), "%s | %s",
		 gs_get_renderer(), gs_get_driver_version());
	obs_leave_graphics();

	*out = ctx;
	return true;
}

static void update_source_label(mobile_ctx_t *ctx)
{
	const char *what = "test pattern";
	uint32_t w = ctx->fake_width, h = ctx->fake_height;
	uint32_t fps = ctx->fps_den ? ctx->fps_num / ctx->fps_den : 30;

	if (ctx->screen_source) {
		what = "screen";
		w = ctx->scr_width;
		h = ctx->scr_height;
		fps = ctx->scr_fps;
	} else if (ctx->camera_source) {
		what = "camera";
		w = ctx->cam_width;
		h = ctx->cam_height;
		fps = ctx->cam_fps;
		if (ctx->cam_rotation == 90 || ctx->cam_rotation == 270) {
			uint32_t tmp = w;

			w = h;
			h = tmp;
		}
	} else if (ctx->image_source) {
		what = "image";
		w = ctx->img_width;
		h = ctx->img_height;
		fps = ctx->img_fps;
	} else if (ctx->video_source) {
		/* Size comes from the file probe, not from settings. */
		what = "video";
		w = obs_source_get_width(ctx->video_source);
		h = obs_source_get_height(ctx->video_source);
	}

	snprintf(ctx->source_label, sizeof(ctx->source_label),
		 "%s %ux%u@%u%s", what, w, h, fps,
		 ctx->mic_active ? " + mic" : "");
}

static uint32_t normalize_cw(uint32_t degrees)
{
	uint32_t angle = degrees % 360;

	return angle - angle % 90;
}

static obs_source_t *create_fake_source(mobile_ctx_t *ctx, uint32_t width,
					uint32_t height)
{
	obs_data_t *settings;
	obs_source_t *source;

	if (ctx->fake_source)
		return ctx->fake_source;

	settings = obs_data_create();
	obs_data_set_int(settings, "width", width);
	obs_data_set_int(settings, "height", height);
	obs_data_set_int(settings, "fps",
			 ctx->fps_den ? (int)(ctx->fps_num / ctx->fps_den)
				      : 30);

	source = obs_source_create("mobile_fake_camera", "engine-test-pattern",
				   settings, NULL);
	obs_data_release(settings);
	if (!source)
		return NULL;

	ctx->fake_source = source;
	ctx->fake_width = width;
	ctx->fake_height = height;
	return source;
}

/*
 * Puts display_source into the main-canvas scene (stretching it to the
 * canvas size, like the preview) so encoders see the same picture. Called
 * every time display_source changes; a no-op until the first source exists.
 */
static void sync_scene_to_display(mobile_ctx_t *ctx)
{
	if (!ctx->display_source)
		return;

	if (!ctx->scene) {
		ctx->scene = obs_scene_create("main");
		if (!ctx->scene)
			return;
#if LIBOBS_API_MAJOR_VER >= 32
		{
			obs_canvas_t *canvas = obs_get_main_canvas();

			if (canvas) {
				obs_canvas_set_channel(
					canvas, 0,
					obs_scene_get_source(ctx->scene));
				obs_canvas_release(canvas);
			}
		}
#endif
		/* libobs < 32 (CI's system package) has no canvas API: the
		 * scene still exists, it just cannot be put on the main
		 * canvas, so recording/streaming stay unavailable there. */
	}

	if (ctx->scene_item) {
		obs_sceneitem_remove(ctx->scene_item);
		ctx->scene_item = NULL;
	}

	ctx->scene_item = obs_scene_add(ctx->scene, ctx->display_source);
	if (ctx->scene_item && ctx->output_width && ctx->output_height) {
		uint32_t sw = obs_source_get_width(ctx->display_source);
		uint32_t sh = obs_source_get_height(ctx->display_source);

		if (sw && sh) {
			struct vec2 scale;

			scale.x = (float)ctx->output_width / (float)sw;
			scale.y = (float)ctx->output_height / (float)sh;
			obs_sceneitem_set_scale(ctx->scene_item, &scale);
		}
	}
}

/* Display priority: screen > camera > image > video > test pattern. */
static void refresh_display_source(mobile_ctx_t *ctx)
{
	ctx->display_source = ctx->screen_source ? ctx->screen_source
				    : ctx->camera_source ? ctx->camera_source
				    : ctx->image_source  ? ctx->image_source
				    : ctx->video_source  ? ctx->video_source
							 : ctx->fake_source;
	update_source_label(ctx);
	sync_scene_to_display(ctx);
}

static void render_engine_display(void *param, uint32_t cx, uint32_t cy)
{
	/* The callback parameter is the context, so starting/stopping the
	 * camera swaps what is drawn without touching the display. */
	mobile_ctx_t *ctx = param;
	obs_source_t *source = ctx ? ctx->display_source : NULL;
	uint32_t sw = 0;
	uint32_t sh = 0;

	(void)cx;
	(void)cy;

	if (!source)
		return;

#if defined(__ANDROID__)
	/* Never show black-by-design: until the camera has delivered its
	 * first real frame, the preview stays on the test pattern. */
	if (source == ctx->camera_source && ctx->fake_source &&
	    mobile_android_camera_frames() == 0)
		source = ctx->fake_source;
	if (source == ctx->screen_source && ctx->fake_source &&
	    mobile_android_screen_frames() == 0)
		source = ctx->fake_source;
	if (source == ctx->image_source && ctx->fake_source &&
	    mobile_android_image_frames() == 0)
		source = ctx->fake_source;
	if (source == ctx->video_source && ctx->fake_source &&
	    mobile_android_video_frames() == 0)
		source = ctx->fake_source;
#endif

	/* The source was created at the size of the surface it was first
	 * attached to. After a rotation the display is a different shape, so
	 * stretch the source's own ortho box over the whole display, the same way
	 * the Phase 1 renderer stretched NV12 across the viewport. Without this
	 * the frame would be cropped to the old aspect. */
	sw = obs_source_get_width(source);
	sh = obs_source_get_height(source);
	if (sw && sh) {
		gs_ortho(0.0f, (float)sw, 0.0f, (float)sh, -100.0f, 100.0f);
		gs_set_viewport(0, 0, cx, cy);
	}

	obs_source_video_render(source);
}

bool mobile_engine_attach_display(mobile_ctx_t *ctx, void *native_window,
				  uint32_t width, uint32_t height)
{
	struct gs_init_data info;

	if (!ctx || !native_window || width == 0 || height == 0)
		return false;

	if (ctx->display)
		mobile_engine_detach_display(ctx);

	if (!create_fake_source(ctx, width, height)) {
		blog(LOG_ERROR, "mobile: failed to create the display source");
		return false;
	}

	/* A camera/screen started before the surface existed wins. */
	refresh_display_source(ctx);

	memset(&info, 0, sizeof(info));
#if defined(__ANDROID__)
	/* libobs' gs_window has no Android port, and Android also defines
	 * __linux__, so it picks the X11 layout (id + display pointer). Only our
	 * backend reads this field, and it treats `display` as the ANativeWindow
	 * on Android. Reusing it keeps the pinned libobs checkout unpatched. */
	info.window.display = native_window;
#else
	/* Host builds have no platform window; the backend then renders the
	 * display into a pbuffer, which is what the offscreen tests use. */
	(void)native_window;
#endif
	info.cx = width;
	info.cy = height;
	info.num_backbuffers = 2;
	info.format = GS_RGBA;
	info.zsformat = GS_ZS_NONE;
	info.adapter = 0;

	ctx->display = obs_display_create(&info, 0xFF000000);
	if (!ctx->display) {
		/* Sources are owned by their ctx fields, not the display. */
		ctx->display_source = NULL;
		return false;
	}

	obs_display_add_draw_callback(ctx->display, render_engine_display, ctx);
	return true;
}

bool mobile_engine_resize_display(mobile_ctx_t *ctx, uint32_t width,
				  uint32_t height)
{
	if (!ctx || !ctx->display || width == 0 || height == 0)
		return false;

	/* The EGL window surface follows the ANativeWindow's buffer size, so
	 * only the render area changes. obs_display_resize() is applied by the
	 * video thread at the start of the next frame. */
	obs_display_resize(ctx->display, width, height);
	return true;
}

void mobile_engine_detach_display(mobile_ctx_t *ctx)
{
	if (!ctx)
		return;

	if (ctx->display) {
		obs_display_remove_draw_callback(ctx->display,
						 render_engine_display, ctx);
		obs_display_destroy(ctx->display);
		ctx->display = NULL;
	}

	/* Sources stay alive across detach (rotation, backgrounding): the
	 * next attach reuses them instead of recreating GPU objects. They are
	 * released in mobile_shutdown(). */
	ctx->display_source = NULL;
}

bool mobile_engine_has_display(const mobile_ctx_t *ctx)
{
	return ctx && ctx->display;
}

const char *mobile_engine_gpu_info(mobile_ctx_t *ctx)
{
	return ctx && ctx->gpu_info[0] ? ctx->gpu_info : "unknown";
}

#if defined(__ANDROID__)
#define MOBILE_CAMERA_SOURCE_ID "android_camera"
#define MOBILE_MIC_SOURCE_ID "android_mic"
#elif defined(__APPLE__)
#define MOBILE_CAMERA_SOURCE_ID "ios_camera"
#define MOBILE_MIC_SOURCE_ID "ios_mic"
#else
/* No camera on the host: the fake pattern source stands in so the host
 * engine test can exercise the same start/swap/stop path. */
#define MOBILE_CAMERA_SOURCE_ID "mobile_fake_camera"
#endif

bool mobile_engine_start_camera(mobile_ctx_t *ctx, uint32_t width,
				uint32_t height, uint32_t fps,
				uint32_t rotation_cw)
{
	obs_data_t *settings;
	obs_source_t *source;

	if (!ctx || width < 16 || height < 16)
		return false;
	if (fps < 1)
		fps = 30;
	rotation_cw = normalize_cw(rotation_cw);
	width &= ~1u;
	height &= ~1u;

	if (ctx->camera_source && ctx->cam_width == width &&
	    ctx->cam_height == height && ctx->cam_fps == fps &&
	    ctx->cam_rotation == rotation_cw) {
		refresh_display_source(ctx);
		return true;
	}

	/* Replacing a running camera: drop back to the pattern first so the
	 * display callback never renders a released source. */
	if (ctx->camera_source) {
		if (ctx->display_source == ctx->camera_source)
			ctx->display_source = ctx->fake_source;
		obs_source_release(ctx->camera_source);
		ctx->camera_source = NULL;
	}

	settings = obs_data_create();
	obs_data_set_int(settings, "width", width);
	obs_data_set_int(settings, "height", height);
	obs_data_set_int(settings, "fps", fps);
	obs_data_set_int(settings, "rotation", rotation_cw);

	source = obs_source_create(MOBILE_CAMERA_SOURCE_ID, "camera", settings,
				   NULL);
	obs_data_release(settings);
	if (!source) {
		blog(LOG_ERROR, "mobile: failed to create camera source %s",
		     MOBILE_CAMERA_SOURCE_ID);
		update_source_label(ctx);
		return false;
	}

	ctx->camera_source = source;
	ctx->cam_width = width;
	ctx->cam_height = height;
	ctx->cam_fps = fps;
	ctx->cam_rotation = rotation_cw;
	refresh_display_source(ctx);
	return true;
}

bool mobile_engine_start_mic(mobile_ctx_t *ctx, uint32_t sample_rate,
			     uint32_t channels)
{
#if defined(__ANDROID__) || defined(__APPLE__)
	obs_data_t *settings;
	obs_source_t *source;

	if (!ctx)
		return false;
	if (ctx->mic_source) {
		ctx->mic_active = true;
		update_source_label(ctx);
		return true;
	}
	if (sample_rate < 8000)
		sample_rate = 48000;
	if (channels < 1)
		channels = 1;
	if (channels > 2)
		channels = 2;

	settings = obs_data_create();
	obs_data_set_int(settings, "sample_rate", sample_rate);
	obs_data_set_int(settings, "channels", channels);

	source = obs_source_create(MOBILE_MIC_SOURCE_ID, "microphone", settings,
				 NULL);
	obs_data_release(settings);
	if (!source) {
		blog(LOG_ERROR, "mobile: failed to create mic source");
		return false;
	}

	ctx->mic_source = source;
	ctx->mic_active = true;
	update_source_label(ctx);
	return true;
#else
	(void)ctx;
	(void)sample_rate;
	(void)channels;
	/* No microphone on the host build. */
	return false;
#endif
}

void mobile_engine_set_camera_rotation(mobile_ctx_t *ctx,
				       uint32_t rotation_cw)
{
	obs_data_t *settings;

	if (!ctx || !ctx->camera_source)
		return;

	rotation_cw = normalize_cw(rotation_cw);
	if (rotation_cw == ctx->cam_rotation)
		return;
	ctx->cam_rotation = rotation_cw;

	settings = obs_data_create();
	obs_data_set_int(settings, "width", ctx->cam_width);
	obs_data_set_int(settings, "height", ctx->cam_height);
	obs_data_set_int(settings, "fps", ctx->cam_fps);
	obs_data_set_int(settings, "rotation", rotation_cw);
	obs_source_update(ctx->camera_source, settings);
	obs_data_release(settings);

	/* Rotated dims changed: resync the scene item scale, or recordings
	 * come out stretched while the preview (which re-stretches) looks fine. */
	refresh_display_source(ctx);
}

void mobile_engine_stop_capture(mobile_ctx_t *ctx)
{
	if (!ctx)
		return;

	if (ctx->mic_source) {
		obs_source_release(ctx->mic_source);
		ctx->mic_source = NULL;
	}
	ctx->mic_active = false;

	if (ctx->camera_source) {
		obs_source_t *camera = ctx->camera_source;

		ctx->camera_source = NULL;
		if (!ctx->fake_source)
			create_fake_source(ctx, ctx->fake_width ? ctx->fake_width
								 : 640,
					   ctx->fake_height ? ctx->fake_height
							     : 360);
		/* Re-point display/scene before releasing the camera. */
		refresh_display_source(ctx);
		obs_source_release(camera);
	}

	update_source_label(ctx);
}

bool mobile_engine_camera_active(const mobile_ctx_t *ctx)
{
	return ctx && ctx->camera_source;
}

void *mobile_engine_camera_window(mobile_ctx_t *ctx)
{
#if defined(__ANDROID__)
	if (!ctx || !ctx->camera_source)
		return NULL;
	return mobile_android_camera_window();
#else
	(void)ctx;
	return NULL;
#endif
}

bool mobile_engine_start_screen(mobile_ctx_t *ctx, uint32_t width,
				uint32_t height, uint32_t fps)
{
	obs_data_t *settings;
	obs_source_t *source;
	const char *type_id;
	size_t i;
	bool registered = false;

	if (!ctx || width < 16 || height < 16)
		return false;
	for (i = 0; obs_enum_source_types(i, &type_id); i++) {
		if (type_id && strcmp(type_id, "android_screen") == 0)
			registered = true;
	}
	if (!registered)
		return false;
	if (fps < 1)
		fps = 30;
	width &= ~1u;
	height &= ~1u;

	if (ctx->screen_source && ctx->scr_width == width &&
	    ctx->scr_height == height && ctx->scr_fps == fps) {
		refresh_display_source(ctx);
		return true;
	}

	if (ctx->screen_source) {
		obs_source_t *old = ctx->screen_source;

		ctx->screen_source = NULL;
		refresh_display_source(ctx);
		obs_source_release(old);
	}

	settings = obs_data_create();
	obs_data_set_int(settings, "width", width);
	obs_data_set_int(settings, "height", height);
	obs_data_set_int(settings, "fps", fps);

	source = obs_source_create("android_screen", "screen", settings, NULL);
	obs_data_release(settings);
	if (!source) {
		blog(LOG_ERROR, "mobile: failed to create screen source");
		update_source_label(ctx);
		return false;
	}

	ctx->screen_source = source;
	ctx->scr_width = width;
	ctx->scr_height = height;
	ctx->scr_fps = fps;
	refresh_display_source(ctx);
	return true;
}

void mobile_engine_stop_screen(mobile_ctx_t *ctx)
{
	obs_source_t *old;

	if (!ctx || !ctx->screen_source)
		return;
	old = ctx->screen_source;
	ctx->screen_source = NULL;
	if (!ctx->fake_source)
		create_fake_source(ctx, ctx->fake_width ? ctx->fake_width : 640,
				   ctx->fake_height ? ctx->fake_height : 360);
	refresh_display_source(ctx);
	obs_source_release(old);
}

bool mobile_engine_screen_active(const mobile_ctx_t *ctx)
{
	return ctx && ctx->screen_source;
}

void *mobile_engine_screen_window(mobile_ctx_t *ctx)
{
#if defined(__ANDROID__)
	if (!ctx || !ctx->screen_source)
		return NULL;
	return mobile_android_screen_window();
#else
	(void)ctx;
	return NULL;
#endif
}

bool mobile_engine_start_image(mobile_ctx_t *ctx, const char *path,
			       uint32_t width, uint32_t height, uint32_t fps,
			       const char *mode)
{
	obs_data_t *settings;
	obs_source_t *source;
	const char *type_id;
	size_t i;
	bool registered = false;

	if (!ctx || !path || !path[0] || width < 16 || height < 16 ||
	    width > 4096 || height > 4096)
		return false;
	if (!mode || !mode[0])
		mode = "nv12";
	for (i = 0; obs_enum_source_types(i, &type_id); i++) {
		if (type_id && strcmp(type_id, "android_image") == 0)
			registered = true;
	}
	if (!registered)
		return false;
	if (fps < 1)
		fps = 30;
	width &= ~1u;
	height &= ~1u;

	/* Last-picked-wins: a still image and a video clip are mutually
	 * exclusive (display priority would otherwise keep whichever the
	 * other picker started first on screen forever). Releasing the
	 * video first also keeps the frames==0 pattern gate meaningful
	 * for the image that is about to become the display source. */
	mobile_engine_stop_video(ctx);

	if (ctx->image_source && ctx->img_width == width &&
	    ctx->img_height == height && ctx->img_fps == fps &&
	    ctx->img_path && strcmp(ctx->img_path, path) == 0 &&
	    ctx->img_mode && strcmp(ctx->img_mode, mode) == 0) {
		refresh_display_source(ctx);
		return true;
	}
	if (ctx->image_source) {
		obs_source_t *old = ctx->image_source;

		ctx->image_source = NULL;
		free(ctx->img_path);
		ctx->img_path = NULL;
		free(ctx->img_mode);
		ctx->img_mode = NULL;
		refresh_display_source(ctx);
		obs_source_release(old);
	}

	settings = obs_data_create();
	obs_data_set_string(settings, "path", path);
	obs_data_set_string(settings, "input_mode", mode);
	obs_data_set_int(settings, "width", width);
	obs_data_set_int(settings, "height", height);
	obs_data_set_int(settings, "fps", fps);
	source = obs_source_create("android_image", "image", settings, NULL);
	obs_data_release(settings);
	if (!source) {
		blog(LOG_ERROR, "mobile: failed to create image source");
		update_source_label(ctx);
		return false;
	}

	ctx->image_source = source;
	free(ctx->img_path);
	ctx->img_path = strdup(path);
	free(ctx->img_mode);
	ctx->img_mode = strdup(mode);
	ctx->img_width = width;
	ctx->img_height = height;
	ctx->img_fps = fps;
	refresh_display_source(ctx);
	return true;
}

void mobile_engine_stop_image(mobile_ctx_t *ctx)
{
	obs_source_t *old;

	if (!ctx || !ctx->image_source)
		return;
	old = ctx->image_source;
	ctx->image_source = NULL;
	free(ctx->img_path);
	ctx->img_path = NULL;
	free(ctx->img_mode);
	ctx->img_mode = NULL;
	if (!ctx->fake_source)
		create_fake_source(ctx, ctx->fake_width ? ctx->fake_width : 640,
				   ctx->fake_height ? ctx->fake_height : 360);
	refresh_display_source(ctx);
	obs_source_release(old);
}

bool mobile_engine_image_active(const mobile_ctx_t *ctx)
{
	return ctx && ctx->image_source;
}

bool mobile_engine_start_video(mobile_ctx_t *ctx, const char *path, bool loop)
{
	obs_data_t *settings;
	obs_source_t *source;
	const char *type_id;
	size_t i;
	bool registered = false;

	if (!ctx || !path || !path[0])
		return false;
	for (i = 0; obs_enum_source_types(i, &type_id); i++) {
		if (type_id && strcmp(type_id, "android_video") == 0)
			registered = true;
	}
	if (!registered)
		return false;

	/* Last-picked-wins: release the still image before creating the
	 * clip, or display priority (image > video in
	 * refresh_display_source) keeps the image on screen/in the scene
	 * and the clip starves. Its frames==0 gate then applies to the
	 * video only. No-op when no image is active. */
	mobile_engine_stop_image(ctx);

	if (ctx->video_source && ctx->vid_path &&
	    strcmp(ctx->vid_path, path) == 0 && ctx->vid_loop == loop) {
		refresh_display_source(ctx);
		return true;
	}
	if (ctx->video_source) {
		obs_source_t *old = ctx->video_source;

		ctx->video_source = NULL;
		free(ctx->vid_path);
		ctx->vid_path = NULL;
		ctx->vid_loop = false;
		refresh_display_source(ctx);
		obs_source_release(old);
	}

	settings = obs_data_create();
	obs_data_set_string(settings, "path", path);
	obs_data_set_bool(settings, "loop", loop);
	/* fps unset: 0 = the file's own frame rate. */
	source = obs_source_create("android_video", "video", settings, NULL);
	obs_data_release(settings);
	if (!source) {
		blog(LOG_ERROR, "mobile: failed to create video source");
		update_source_label(ctx);
		return false;
	}

	ctx->video_source = source;
	free(ctx->vid_path);
	ctx->vid_path = strdup(path);
	ctx->vid_loop = loop;
	refresh_display_source(ctx);
	return true;
}

void mobile_engine_stop_video(mobile_ctx_t *ctx)
{
	obs_source_t *old;

	if (!ctx || !ctx->video_source)
		return;
	old = ctx->video_source;
	ctx->video_source = NULL;
	free(ctx->vid_path);
	ctx->vid_path = NULL;
	ctx->vid_loop = false;
	if (!ctx->fake_source)
		create_fake_source(ctx, ctx->fake_width ? ctx->fake_width : 640,
				   ctx->fake_height ? ctx->fake_height : 360);
	refresh_display_source(ctx);
	obs_source_release(old);
}

bool mobile_engine_video_active(const mobile_ctx_t *ctx)
{
	return ctx && ctx->video_source;
}

const char *mobile_engine_source_label(mobile_ctx_t *ctx)
{
	return ctx && ctx->source_label[0] ? ctx->source_label
					   : "test pattern";
}

/* ------------------------------------------------------------------ */
/* Recording / streaming                                              */
/* ------------------------------------------------------------------ */

/*
 * obs_*_create() with an unregistered ID does not reliably return NULL in
 * this libobs version — it can hand back a half-initialized object that
 * crashes later. Check the type registry before creating anything.
 */
static bool type_id_registered(const char *id,
			       bool (*enumerate)(size_t, const char **))
{
	const char *current;
	size_t i;

	for (i = 0; enumerate(i, &current); i++) {
		if (current && strcmp(current, id) == 0)
			return true;
	}
	return false;
}

static bool ensure_encoders(mobile_ctx_t *ctx)
{
	obs_data_t *settings;

	if (ctx->video_encoder && ctx->audio_encoder)
		return true;

	if (!type_id_registered("mobile_mediacodec_aac",
				obs_enum_encoder_types)) {
		blog(LOG_ERROR, "mobile: MediaCodec encoders not registered");
		return false;
	}

	if (!ctx->video_encoder) {
		/* Preferred codec first, H.264 as the universal fallback. */
		const char *ids[2];
		const char *codecs[2];
		bool want_hevc = ctx->video_codec &&
				 strcmp(ctx->video_codec, "hevc") == 0;
		int attempt;

		ids[0] = want_hevc ? "mobile_mediacodec_hevc"
				   : "mobile_mediacodec_h264";
		codecs[0] = want_hevc ? "hevc" : "h264";
		ids[1] = "mobile_mediacodec_h264";
		codecs[1] = "h264";

		for (attempt = 0; attempt < 2 && !ctx->video_encoder;
		     attempt++) {
			if (attempt == 1 &&
			    strcmp(ids[1], ids[0]) == 0)
				break;
			if (!type_id_registered(ids[attempt],
						obs_enum_encoder_types))
				continue;
			settings = obs_data_create();
			obs_data_set_string(settings, "codec", codecs[attempt]);
			if (ctx->video_bitrate)
				obs_data_set_int(settings, "bitrate",
						 ctx->video_bitrate);
			ctx->video_encoder = obs_video_encoder_create(
				ids[attempt], "camera-video", settings, NULL);
			obs_data_release(settings);
			if (ctx->video_encoder &&
			    strcmp(codecs[attempt], "hevc") == 0)
				blog(LOG_INFO, "mobile: using HEVC encoder");
		}
		if (!ctx->video_encoder) {
			blog(LOG_ERROR,
			     "mobile: MediaCodec video encoder unavailable");
			return false;
		}
	}

	if (!ctx->audio_encoder) {
		settings = obs_data_create();
		obs_data_set_int(settings, "sample_rate",
				 ctx->audio_sample_rate ? ctx->audio_sample_rate
							: 48000);
		obs_data_set_int(settings, "channels", 2);
		if (ctx->audio_bitrate)
			obs_data_set_int(settings, "bitrate", ctx->audio_bitrate);
		ctx->audio_encoder = obs_audio_encoder_create(
			"mobile_mediacodec_aac", "camera-audio", settings, 0,
			NULL);
		obs_data_release(settings);
		if (!ctx->audio_encoder) {
			blog(LOG_ERROR,
			     "mobile: MediaCodec audio encoder unavailable");
			return false;
		}
	}

	return true;
}

static void release_encoders_if_idle(mobile_ctx_t *ctx)
{
	if (ctx->recording_output || ctx->streaming_output)
		return;
	if (ctx->video_encoder) {
		obs_encoder_release(ctx->video_encoder);
		ctx->video_encoder = NULL;
	}
	if (ctx->audio_encoder) {
		obs_encoder_release(ctx->audio_encoder);
		ctx->audio_encoder = NULL;
	}
}

static bool ensure_scene_source(mobile_ctx_t *ctx)
{
	if (!ctx->display_source && !ctx->fake_source)
		create_fake_source(ctx, ctx->fake_width ? ctx->fake_width : 640,
				   ctx->fake_height ? ctx->fake_height : 360);
	refresh_display_source(ctx);
	if (!ctx->display_source)
		return false;
	return ctx->scene != NULL;
}

bool mobile_engine_start_recording(mobile_ctx_t *ctx, const char *path)
{
	obs_data_t *settings;
	obs_output_t *output;

	if (!ctx || !path || !path[0])
		return false;
	if (ctx->recording_output)
		return true;
	if (!ensure_encoders(ctx) || !ensure_scene_source(ctx))
		return false;
	if (!type_id_registered("mp4_output", obs_enum_output_types)) {
		blog(LOG_ERROR, "mobile: mp4_output not registered");
		release_encoders_if_idle(ctx);
		return false;
	}

	settings = obs_data_create();
	obs_data_set_string(settings, "path", path);

	output = obs_output_create("mp4_output", "recording", settings, NULL);
	obs_data_release(settings);
	if (!output) {
		blog(LOG_ERROR, "mobile: mp4_output unavailable");
		release_encoders_if_idle(ctx);
		return false;
	}

	obs_output_set_video_encoder(output, ctx->video_encoder);
	obs_output_set_audio_encoder(output, ctx->audio_encoder, 0);

	if (!obs_output_start(output)) {
		blog(LOG_ERROR, "mobile: recording start failed");
		obs_output_release(output);
		release_encoders_if_idle(ctx);
		return false;
	}

	ctx->recording_output = output;
	ctx->rec_start_ns = os_gettime_ns();
	return true;
}

void mobile_engine_stop_recording(mobile_ctx_t *ctx)
{
	if (!ctx || !ctx->recording_output)
		return;
	obs_output_stop(ctx->recording_output);
	obs_output_release(ctx->recording_output);
	ctx->recording_output = NULL;
	ctx->rec_start_ns = 0;
	release_encoders_if_idle(ctx);
}

bool mobile_engine_is_recording(const mobile_ctx_t *ctx)
{
	return ctx && ctx->recording_output;
}

bool mobile_engine_start_streaming(mobile_ctx_t *ctx, const char *server_url,
				   const char *stream_key)
{
	obs_data_t *settings;
	obs_output_t *output;
	obs_service_t *service;

	if (!ctx || !server_url || !server_url[0] || !stream_key ||
	    !stream_key[0])
		return false;
	if (ctx->streaming_output)
		return true;
	if (!ensure_encoders(ctx) || !ensure_scene_source(ctx))
		return false;
	if (!type_id_registered("rtmp_output", obs_enum_output_types) ||
	    !type_id_registered("mobile_rtmp_custom", obs_enum_service_types)) {
		blog(LOG_ERROR, "mobile: RTMP output/service not registered");
		release_encoders_if_idle(ctx);
		return false;
	}

	settings = obs_data_create();
	obs_data_set_string(settings, "server", server_url);
	obs_data_set_string(settings, "key", stream_key);
	service = obs_service_create("mobile_rtmp_custom", "stream-service",
				     settings, NULL);
	obs_data_release(settings);
	if (!service) {
		blog(LOG_ERROR, "mobile: RTMP service unavailable");
		release_encoders_if_idle(ctx);
		return false;
	}

	output = obs_output_create("rtmp_output", "streaming", NULL, NULL);
	if (!output) {
		blog(LOG_ERROR, "mobile: rtmp_output unavailable");
		obs_service_release(service);
		release_encoders_if_idle(ctx);
		return false;
	}

	obs_output_set_service(output, service);
	obs_output_set_video_encoder(output, ctx->video_encoder);
	obs_output_set_audio_encoder(output, ctx->audio_encoder, 0);

	if (!obs_output_start(output)) {
		blog(LOG_ERROR, "mobile: streaming start failed");
		obs_output_release(output);
		obs_service_release(service);
		release_encoders_if_idle(ctx);
		return false;
	}

	ctx->stream_service = service;
	ctx->streaming_output = output;
	ctx->stream_start_ns = os_gettime_ns();
	return true;
}

void mobile_engine_stop_streaming(mobile_ctx_t *ctx)
{
	if (!ctx || !ctx->streaming_output)
		return;
	obs_output_stop(ctx->streaming_output);
	obs_output_release(ctx->streaming_output);
	ctx->streaming_output = NULL;
	ctx->stream_start_ns = 0;
	if (ctx->stream_service) {
		obs_service_release(ctx->stream_service);
		ctx->stream_service = NULL;
	}
	release_encoders_if_idle(ctx);
}

bool mobile_engine_is_streaming(const mobile_ctx_t *ctx)
{
	return ctx && ctx->streaming_output;
}

void mobile_engine_set_video_codec(mobile_ctx_t *ctx, const char *codec)
{
	if (!ctx)
		return;
	free(ctx->video_codec);
	ctx->video_codec = strdup(codec && codec[0] ? codec : "h264");
	/* Takes effect at the next encoder creation; drop an idle pair so
	 * the new codec actually gets picked up. */
	release_encoders_if_idle(ctx);
}

void mobile_engine_set_bitrates(mobile_ctx_t *ctx, uint32_t video_bps,
				uint32_t audio_bps)
{
	if (!ctx)
		return;
	if (video_bps > 0)
		ctx->video_bitrate = video_bps;
	if (audio_bps > 0)
		ctx->audio_bitrate = audio_bps;

	if (ctx->video_encoder && video_bps > 0) {
		obs_data_t *settings = obs_data_create();

		obs_data_set_int(settings, "bitrate", video_bps);
		obs_encoder_update(ctx->video_encoder, settings);
		obs_data_release(settings);
	}
}

static void format_elapsed(char *buf, size_t size, int64_t start_ns,
			   int64_t now_ns)
{
	int64_t seconds = (now_ns - start_ns) / 1000000000LL;

	if (seconds < 0)
		seconds = 0;
	snprintf(buf, size, "%lld:%02lld", (long long)(seconds / 60),
		 (long long)(seconds % 60));
}

const char *mobile_engine_stats_label(mobile_ctx_t *ctx)
{
	char elapsed[32];
	size_t len = 0;

	if (!ctx)
		return "";

	ctx->stats_label[0] = '\0';
	if (ctx->recording_output) {
		format_elapsed(elapsed, sizeof(elapsed), ctx->rec_start_ns,
			       os_gettime_ns());
		len += (size_t)snprintf(ctx->stats_label + len,
					sizeof(ctx->stats_label) - len,
					"rec %s %.1fMB", elapsed,
					(double)obs_output_get_total_bytes(
						ctx->recording_output) /
						1048576.0);
	}
	if (ctx->streaming_output) {
		format_elapsed(elapsed, sizeof(elapsed), ctx->stream_start_ns,
			       os_gettime_ns());
		snprintf(ctx->stats_label + len, sizeof(ctx->stats_label) - len,
			 "%slive %s drop %d", len ? " · " : "", elapsed,
			 obs_output_get_frames_dropped(ctx->streaming_output));
	}

	return ctx->stats_label;
}

static void diag_append(char *buf, size_t buf_size, size_t *off,
			const char *fmt, ...)
{
	va_list ap;
	int n;

	if (*off >= buf_size)
		return;
	va_start(ap, fmt);
	n = vsnprintf(buf + *off, buf_size - *off, fmt, ap);
	va_end(ap);
	if (n < 0)
		return;
	*off = ((size_t)n >= buf_size - *off) ? buf_size - 1 : *off + (size_t)n;
}

/* repo.txt is pasted into chat, so it is public by design (ISSUES §6):
 * never let a future error string smuggle a URL or stream key into it.
 * Safe default: any error mentioning a URL ("://") or a "key"
 * (case-insensitive) is hidden whole; short plain errors like
 * "camera busy" still show. */
static bool diag_error_is_sensitive(const char *s)
{
	size_t i;

	if (strstr(s, "://") != NULL)
		return true;
	for (i = 0; s[i] && s[i + 1] && s[i + 2]; i++) {
		char a = s[i], b = s[i + 1], c = s[i + 2];

		if (a >= 'A' && a <= 'Z')
			a = (char)(a - 'A' + 'a');
		if (b >= 'A' && b <= 'Z')
			b = (char)(b - 'A' + 'a');
		if (c >= 'A' && c <= 'Z')
			c = (char)(c - 'A' + 'a');
		if (a == 'k' && b == 'e' && c == 'y')
			return true;
	}
	return false;
}

int mobile_engine_diag(mobile_ctx_t *ctx, char *buf, size_t buf_size,
		       const char *last_error)
{
	size_t off = 0;
	struct obs_video_info ovi;
	bool have_ovi = false;
	const char *display = "none";
	char elapsed[32];
	int64_t now;
	uint64_t cam_frames = 0, scr_frames = 0, img_frames = 0, vid_frames = 0;

	if (!ctx || !buf || !buf_size)
		return -1;
	buf[0] = '\0';
	now = os_gettime_ns();

	if (ctx->video_configured)
		have_ovi = obs_get_video_info(&ovi);

#if defined(__ANDROID__)
	if (ctx->camera_source)
		cam_frames = mobile_android_camera_frames();
	if (ctx->screen_source)
		scr_frames = mobile_android_screen_frames();
	if (ctx->image_source)
		img_frames = mobile_android_image_frames();
	if (ctx->video_source)
		vid_frames = mobile_android_video_frames();
#endif

	if (ctx->display_source == ctx->screen_source && ctx->screen_source)
		display = "screen";
	else if (ctx->display_source == ctx->camera_source && ctx->camera_source)
		display = "camera";
	else if (ctx->display_source == ctx->image_source && ctx->image_source)
		display = "image";
	else if (ctx->display_source == ctx->video_source && ctx->video_source)
		display = "video";
	else if (ctx->display_source == ctx->fake_source && ctx->fake_source)
		display = "pattern";

	diag_append(buf, buf_size, &off, "engine: created\n");
	format_elapsed(elapsed, sizeof(elapsed), ctx->created_ns, now);
	diag_append(buf, buf_size, &off, "uptime: %s\n", elapsed);
	if (have_ovi) {
		diag_append(buf, buf_size, &off,
			    "canvas: base=%ux%u output=%ux%u fps=%u/%u\n",
			    ovi.base_width, ovi.base_height, ovi.output_width,
			    ovi.output_height, ovi.fps_num, ovi.fps_den);
	} else {
		diag_append(buf, buf_size, &off,
			    "canvas: not configured (output=%ux%u)\n",
			    ctx->output_width, ctx->output_height);
	}
	diag_append(buf, buf_size, &off, "display: %s\n", display);
	/* Test pattern frames are not exported by its source; n/a there. */
	diag_append(buf, buf_size, &off, "source pattern: %s frames=n/a\n",
		    ctx->fake_source ? "active" : "inactive");
	diag_append(buf, buf_size, &off, "source camera: %s frames_out=%llu\n",
		    ctx->camera_source ? "active" : "inactive",
		    (unsigned long long)cam_frames);
	diag_append(buf, buf_size, &off, "source screen: %s frames_out=%llu\n",
		    ctx->screen_source ? "active" : "inactive",
		    (unsigned long long)scr_frames);
	diag_append(buf, buf_size, &off, "source image: %s frames_out=%llu\n",
		    ctx->image_source ? "active" : "inactive",
		    (unsigned long long)img_frames);
	diag_append(buf, buf_size, &off, "source video: %s frames_out=%llu\n",
		    ctx->video_source ? "active" : "inactive",
		    (unsigned long long)vid_frames);
	diag_append(buf, buf_size, &off, "source mic: %s\n",
		    ctx->mic_source ? "active" : "inactive");
	if (ctx->recording_output) {
		format_elapsed(elapsed, sizeof(elapsed), ctx->rec_start_ns, now);
		diag_append(buf, buf_size, &off, "recording: on elapsed=%s\n",
			    elapsed);
	} else {
		diag_append(buf, buf_size, &off, "recording: off\n");
	}
	if (ctx->streaming_output) {
		format_elapsed(elapsed, sizeof(elapsed), ctx->stream_start_ns,
			       now);
		diag_append(buf, buf_size, &off,
			    "streaming: on elapsed=%s dropped=%d\n", elapsed,
			    obs_output_get_frames_dropped(ctx->streaming_output));
	} else {
		diag_append(buf, buf_size, &off, "streaming: off\n");
	}
	diag_append(buf, buf_size, &off, "last_error: %s\n",
		    (last_error && last_error[0])
			    ? (diag_error_is_sensitive(last_error) ? "<hidden>"
								   : last_error)
			    : "(none)");
	return (int)off;
}

void mobile_shutdown(mobile_ctx_t *ctx)
{
	if (!ctx)
		return;

	mobile_engine_stop_recording(ctx);
	mobile_engine_stop_streaming(ctx);
	mobile_engine_detach_display(ctx);
	mobile_engine_stop_screen(ctx);
	mobile_engine_stop_image(ctx);
	mobile_engine_stop_video(ctx);
	mobile_engine_stop_capture(ctx);

	if (ctx->scene) {
		/* Drop the canvas channel's reference and the item first,
		 * so no source is freed while the scene still references
		 * it (scene destroys run on libobs' deferred thread). */
#if LIBOBS_API_MAJOR_VER >= 32
		{
			obs_canvas_t *canvas = obs_get_main_canvas();

			if (canvas) {
				obs_canvas_set_channel(canvas, 0, NULL);
				obs_canvas_release(canvas);
			}
		}
#endif
		if (ctx->scene_item) {
			obs_sceneitem_remove(ctx->scene_item);
			ctx->scene_item = NULL;
		}
		obs_scene_release(ctx->scene);
		ctx->scene = NULL;
	}

	if (ctx->fake_source) {
		obs_source_release(ctx->fake_source);
		ctx->fake_source = NULL;
	}

	obs_shutdown();
	free(ctx->vid_path);
	free(ctx->img_path);
	free(ctx->graphics_module);
	free(ctx->data_path);
	free(ctx->video_codec);
	free(ctx);
}
