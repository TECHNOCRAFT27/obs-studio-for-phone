#include <obs-module.h>
#include <util/bmem.h>
#include <util/platform.h>

#include "test-pattern.h"

struct mobile_fake_camera {
	obs_source_t *source;
	uint32_t width;
	uint32_t height;
	uint32_t fps;
	uint32_t frame_index;
	uint8_t *y;
	uint8_t *uv;
	size_t y_stride;
	size_t uv_stride;
};

static const char *fake_camera_get_name(void *unused)
{
	(void)unused;
	return "Mobile Fake Camera (test pattern)";
}

static void fake_camera_get_defaults(obs_data_t *settings)
{
	obs_data_set_default_int(settings, "width", 640);
	obs_data_set_default_int(settings, "height", 360);
	obs_data_set_default_int(settings, "fps", 30);
}

static void fake_camera_apply_settings(struct mobile_fake_camera *cam,
				       obs_data_t *settings)
{
	int width = (int)obs_data_get_int(settings, "width");
	int height = (int)obs_data_get_int(settings, "height");
	int fps = (int)obs_data_get_int(settings, "fps");

	if (width < 16)
		width = 640;
	if (height < 16)
		height = 360;
	if (fps < 1)
		fps = 30;

	cam->width = (uint32_t)width;
	cam->height = (uint32_t)height;
	cam->fps = (uint32_t)fps;

	/* Deliberately padded rows: capture sources must never assume a tight
	 * stride, and the renderer test exercises the same path. */
	cam->y_stride = (size_t)cam->width + 32;
	cam->uv_stride = ((size_t)cam->width / 2 + 16) * 2;

	bfree(cam->y);
	bfree(cam->uv);
	cam->y = bzalloc(cam->y_stride * cam->height);
	cam->uv = bzalloc(cam->uv_stride * (cam->height / 2));
}

static void *fake_camera_create(obs_data_t *settings, obs_source_t *source)
{
	struct mobile_fake_camera *cam = bzalloc(sizeof(*cam));

	cam->source = source;
	fake_camera_apply_settings(cam, settings);
	return cam;
}

static void fake_camera_destroy(void *data)
{
	struct mobile_fake_camera *cam = data;

	if (!cam)
		return;

	bfree(cam->y);
	bfree(cam->uv);
	bfree(cam);
}

static void fake_camera_update(void *data, obs_data_t *settings)
{
	struct mobile_fake_camera *cam = data;

	fake_camera_apply_settings(cam, settings);
}

static uint32_t fake_camera_width(void *data)
{
	return ((struct mobile_fake_camera *)data)->width;
}

static uint32_t fake_camera_height(void *data)
{
	return ((struct mobile_fake_camera *)data)->height;
}

static void fake_camera_tick(void *data, float seconds)
{
	struct mobile_fake_camera *cam = data;
	struct obs_source_frame2 frame;

	(void)seconds;

	if (!cam || !cam->y || !cam->uv)
		return;

	mobile_test_pattern_nv12(cam->y, cam->y_stride, cam->uv,
				 cam->uv_stride, cam->width, cam->height,
				 cam->frame_index++);

	memset(&frame, 0, sizeof(frame));
	frame.data[0] = cam->y;
	frame.data[1] = cam->uv;
	frame.linesize[0] = (uint32_t)cam->y_stride;
	frame.linesize[1] = (uint32_t)cam->uv_stride;
	frame.width = cam->width;
	frame.height = cam->height;
	frame.timestamp = os_gettime_ns();
	frame.format = VIDEO_FORMAT_NV12;
	frame.range = VIDEO_RANGE_PARTIAL;

	obs_source_output_video2(cam->source, &frame);
}

static obs_properties_t *fake_camera_properties(void *data)
{
	obs_properties_t *props = obs_properties_create();

	(void)data;

	obs_properties_add_int(props, "width", "Width", 16, 4096, 1);
	obs_properties_add_int(props, "height", "Height", 16, 4096, 1);
	obs_properties_add_int(props, "fps", "Frames per second", 1, 120, 1);
	return props;
}

struct obs_source_info mobile_fake_camera_info = {
	.id = "mobile_fake_camera",
	.type = OBS_SOURCE_TYPE_INPUT,
	.output_flags = OBS_SOURCE_VIDEO | OBS_SOURCE_ASYNC_VIDEO |
			OBS_SOURCE_DO_NOT_SELF_MONITOR,
	.get_name = fake_camera_get_name,
	.create = fake_camera_create,
	.destroy = fake_camera_destroy,
	.get_width = fake_camera_width,
	.get_height = fake_camera_height,
	.get_defaults = fake_camera_get_defaults,
	.get_properties = fake_camera_properties,
	.update = fake_camera_update,
	.video_tick = fake_camera_tick,
};
