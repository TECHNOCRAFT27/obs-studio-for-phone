#pragma once

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Deterministic NV12 test pattern used by the fake camera source and the
 * offscreen renderer test. Limited range (BT.709): Y in [16,235], UV in
 * [16,240]. Both planes may have padding, so strides are explicit.
 */
void mobile_test_pattern_nv12(uint8_t *y, size_t y_stride, uint8_t *uv,
			      size_t uv_stride, uint32_t width,
			      uint32_t height, uint32_t frame_index);

/* FNV-1a 32-bit, used for golden frame hashes. */
uint32_t mobile_test_pattern_hash(const uint8_t *data, size_t size);

#ifdef __cplusplus
}
#endif
