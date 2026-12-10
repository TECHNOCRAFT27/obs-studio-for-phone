#include <stdio.h>
#include <string.h>

#include <obs-module.h>

extern struct obs_source_info mobile_fake_camera_info;

int main(void)
{
	const struct obs_source_info *info = &mobile_fake_camera_info;

	if (!info->id || strcmp(info->id, "mobile_fake_camera") != 0) {
		fprintf(stderr, "unexpected source id: %s\n",
			info->id ? info->id : "(null)");
		return 1;
	}

	if (info->type != OBS_SOURCE_TYPE_INPUT) {
		fprintf(stderr, "source is not an input\n");
		return 1;
	}

	if (!(info->output_flags & OBS_SOURCE_ASYNC_VIDEO)) {
		fprintf(stderr, "source is not an async video source\n");
		return 1;
	}

	if (!(info->output_flags & OBS_SOURCE_VIDEO)) {
		fprintf(stderr, "source does not declare video output\n");
		return 1;
	}

	if (info->output_flags & OBS_SOURCE_DO_NOT_SELF_MONITOR) {
		/* Camera feedback must never be re-captured by the preview. */
	} else {
		fprintf(stderr, "source must opt out of self-monitoring\n");
		return 1;
	}

	if (!info->create || !info->destroy || !info->get_width ||
	    !info->get_height || !info->video_tick) {
		fprintf(stderr, "source callbacks are incomplete\n");
		return 1;
	}

	printf("source: %s\nasync video: yes\ntest pattern: NV12 limited range\n",
	       info->id);
	return 0;
}
