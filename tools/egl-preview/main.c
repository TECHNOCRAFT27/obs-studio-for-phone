/*
 * mobile-egl-preview — offscreen render of the NV12 test pattern through the
 * gfx library (EGL context + GLES renderer + colour-space conversion).
 *
 * This is the Phase 0/1 proof of the mobile renderer path:
 *   CPU NV12 frame (padded strides) -> GLES textures -> BT.709 YUV->RGB shader
 *   -> FBO -> readback -> hash / PPM.
 *
 * It runs without a window server on Mesa (surfaceless EGL) and falls back to
 * a pbuffer. Exit code 77 means "EGL unavailable", which CTest treats as skip.
 */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "mobile-display.h"
#include "test-pattern.h"

struct options {
	uint32_t width;
	uint32_t height;
	uint32_t frames;
	const char *out;
	int quiet;
};

static void usage(const char *argv0)
{
	fprintf(stderr,
		"usage: %s [--width N] [--height N] [--frames N] "
		"[--out frame.ppm] [--quiet]\n",
		argv0);
}

static int parse_args(int argc, char **argv, struct options *opts)
{
	int i;

	opts->width = 640;
	opts->height = 360;
	opts->frames = 1;
	opts->out = NULL;
	opts->quiet = 0;

	for (i = 1; i < argc; i++) {
		if (strcmp(argv[i], "--width") == 0 && i + 1 < argc) {
			opts->width = (uint32_t)strtoul(argv[++i], NULL, 10);
		} else if (strcmp(argv[i], "--height") == 0 && i + 1 < argc) {
			opts->height = (uint32_t)strtoul(argv[++i], NULL, 10);
		} else if (strcmp(argv[i], "--frames") == 0 && i + 1 < argc) {
			opts->frames = (uint32_t)strtoul(argv[++i], NULL, 10);
		} else if (strcmp(argv[i], "--out") == 0 && i + 1 < argc) {
			opts->out = argv[++i];
		} else if (strcmp(argv[i], "--quiet") == 0) {
			opts->quiet = 1;
		} else if (strcmp(argv[i], "--help") == 0) {
			usage(argv[0]);
			exit(0);
		} else {
			usage(argv[0]);
			return 1;
		}
	}

	if (opts->width < 16 || opts->height < 16 || opts->frames == 0) {
		fprintf(stderr, "invalid dimensions or frame count\n");
		return 1;
	}
	return 0;
}

static int write_ppm(const char *path, uint32_t width, uint32_t height,
		     const uint8_t *rgba)
{
	FILE *f = fopen(path, "wb");
	uint32_t row;

	if (!f) {
		perror(path);
		return 1;
	}

	/* read_rgba returns GL rows bottom-up; PPM wants top-down. */
	fprintf(f, "P6\n%u %u\n255\n", width, height);
	for (row = height; row-- > 0;) {
		const uint8_t *p = rgba + (size_t)row * width * 4;
		uint32_t x;
		for (x = 0; x < width; x++)
			fwrite(p + x * 4, 1, 3, f);
	}
	fclose(f);
	return 0;
}

int main(int argc, char **argv)
{
	struct options opts;
	struct mobile_display_desc desc;
	struct mobile_display *display = NULL;
	uint8_t *y = NULL, *uv = NULL, *rgba = NULL;
	size_t y_stride, uv_stride;
	uint32_t i;
	int rc = 0;

	if (parse_args(argc, argv, &opts) != 0)
		return 2;

	memset(&desc, 0, sizeof(desc));
	desc.width = opts.width;
	desc.height = opts.height;
	desc.offscreen = true;
	desc.quiet = opts.quiet;
	desc.color_space = MOBILE_CS_709_LIMITED;

	{
		int egl_rc = mobile_display_create(&desc, &display);

		/*
		 * 77 means "no EGL display" (for example a bare CI container):
		 * the renderer is not testable there, which is a skip, not a
		 * failure. Other EGL errors are real failures.
		 */
		if (egl_rc != 0)
			return egl_rc;
	}

	if (!opts.quiet) {
		printf("egl: %s, %s\n", mobile_display_egl_renderer(display),
		       mobile_display_egl_version(display));
	}

	y_stride = (size_t)opts.width + 32;
	uv_stride = ((size_t)opts.width / 2 + 16) * 2;
	y = malloc(y_stride * opts.height);
	uv = malloc(uv_stride * (opts.height / 2));
	rgba = malloc((size_t)opts.width * opts.height * 4);
	if (!y || !uv || !rgba) {
		fprintf(stderr, "out of memory\n");
		rc = 1;
		goto done;
	}

	for (i = 0; i < opts.frames; i++) {
		mobile_test_pattern_nv12(y, y_stride, uv, uv_stride,
					 opts.width, opts.height, i);
		if (!mobile_display_submit_nv12(display, y, y_stride, uv,
						uv_stride, opts.width,
						opts.height) ||
		    !mobile_display_present(display)) {
			fprintf(stderr, "render failed on frame %u\n", i);
			rc = 1;
			break;
		}
		if (!opts.quiet)
			printf("frame %u hash 0x%08x\n", i,
			       mobile_display_hash(display));
	}

	if (rc == 0 && opts.out &&
	    (!mobile_display_read_rgba(display, rgba) ||
	     write_ppm(opts.out, opts.width, opts.height, rgba) != 0))
		rc = 1;

	if (rc == 0 && opts.out && !opts.quiet)
		printf("wrote %s (%ux%u)\n", opts.out, opts.width, opts.height);

done:
	free(y);
	free(uv);
	free(rgba);
	mobile_display_destroy(display);
	return rc;
}
