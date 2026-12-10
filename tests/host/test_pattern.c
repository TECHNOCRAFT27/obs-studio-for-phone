#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "test-pattern.h"

/* Golden hash for frame 0 at 320x180. Update only with a deliberate pattern
 * change, and note it in CHANGELOG.md. */
#define EXPECTED_FRAME0_HASH 0xb44acef2u

static int check_range(const uint8_t *data, size_t size, uint8_t min,
		       uint8_t max, const char *plane)
{
	size_t i;

	for (i = 0; i < size; i++) {
		if (data[i] < min || data[i] > max) {
			fprintf(stderr,
				"%s[%zu] = %u outside limited range [%u,%u]\n",
				plane, i, data[i], min, max);
			return 1;
		}
	}
	return 0;
}

int main(void)
{
	const uint32_t width = 320;
	const uint32_t height = 180;
	const size_t y_stride = width + 32;
	const size_t uv_stride = (width / 2 + 16) * 2;
	const size_t y_size = y_stride * height;
	const size_t uv_size = uv_stride * (height / 2);
	uint8_t *frame0;
	uint8_t *frame1;
	uint32_t hash0, hash1;
	int failed = 0;

	frame0 = malloc(y_size + uv_size);
	frame1 = malloc(y_size + uv_size);
	if (!frame0 || !frame1) {
		fprintf(stderr, "out of memory\n");
		free(frame0);
		free(frame1);
		return 1;
	}

	/* Poison padding so accidental reads of it show up in the hash. */
	memset(frame0, 0xAA, y_size + uv_size);
	memset(frame1, 0xAA, y_size + uv_size);

	mobile_test_pattern_nv12(frame0, y_stride, frame0 + y_size, uv_stride,
				 width, height, 0);
	mobile_test_pattern_nv12(frame1, y_stride, frame1 + y_size, uv_stride,
				 width, height, 1);

	hash0 = mobile_test_pattern_hash(frame0, y_size + uv_size);
	hash1 = mobile_test_pattern_hash(frame1, y_size + uv_size);

	printf("frame0 hash = 0x%08x\n", hash0);
	printf("frame1 hash = 0x%08x\n", hash1);
	printf("expected    = 0x%08x\n", (uint32_t)EXPECTED_FRAME0_HASH);

	if (check_range(frame0, y_stride * height, 16, 235, "Y"))
		failed = 1;
	if (check_range(frame0 + y_size, uv_stride * (height / 2), 16, 240,
			"UV"))
		failed = 1;

	if (hash0 == hash1) {
		fprintf(stderr,
			"animation broken: frame 0 and frame 1 are identical\n");
		failed = 1;
	}

	if (hash0 != (uint32_t)EXPECTED_FRAME0_HASH) {
		fprintf(stderr,
			"golden hash mismatch: got 0x%08x, expected 0x%08x\n",
			hash0, (uint32_t)EXPECTED_FRAME0_HASH);
		failed = 1;
	}

	free(frame0);
	free(frame1);
	return failed ? 1 : 0;
}
