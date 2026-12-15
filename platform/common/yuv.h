#pragma once

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Converts a YUV 4:2:0 frame to NV12 (Y plane + interleaved UV) with explicit
 * strides and pixel strides.
 *
 * This is the exact shape Android hands back from AImageReader:
 *   - Y plane:   pixel_stride 1, row stride >= width;
 *   - UV planes: YUV_420_888 gives three planes, but U and V may alias one
 *     buffer with pixel_stride 2 (semi-planar / NV12 variant) or be separate
 *     planar buffers with pixel_stride 1 (I420). Semi-planar chroma rows are
 *     already NV12 UV pairs and are copied with memcpy; the planar path
 *     interleaves U/V sample by sample.
 *
 * `dst` must have room for `height + height / 2` rows of `dst_stride` bytes
 * (the NV12 Y plane followed by the interleaved chroma plane). Chroma rows are
 * `height / 2`; odd heights are rounded down (NV12 requires even).
 */
void mobile_yuv420_to_nv12(uint8_t *dst, size_t dst_stride, const uint8_t *y,
			   size_t y_stride, size_t y_pixel_stride,
			   const uint8_t *u, size_t u_stride,
			   size_t u_pixel_stride, const uint8_t *v,
			   size_t v_stride, size_t v_pixel_stride,
			   uint32_t width, uint32_t height);

/*
 * Rotates a tight NV12 frame clockwise by `degrees_cw` (any multiple of 90;
 * other values are rounded down to one). Camera2 delivers frames in sensor
 * orientation, so a portrait phone needs a 90-degree turn before libobs sees
 * an upright picture.
 *
 * `src` is `height` luma rows of `src_stride` bytes (stride >= width)
 * followed by the interleaved chroma plane. `dst` must have room for the
 * rotated frame at `dst_stride` bytes per row: for 90/270 the output is
 * `height` pixels wide and `width` tall, otherwise it stays `width`x`height`.
 * Chroma samples (UV pairs) rotate together; even dimensions are required.
 */
void mobile_nv12_rotate(uint8_t *dst, size_t dst_stride, const uint8_t *src,
			size_t src_stride, uint32_t width, uint32_t height,
			uint32_t degrees_cw);

#ifdef __cplusplus
}
#endif
