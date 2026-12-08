/* SPDX-License-Identifier: Apache-2.0 */
#include "../design.h"
#include <string.h>
#include <zephyr/sys/util.h>
#include "custom.h"

BUILD_ASSERT(ARRAY_SIZE(design_frames) > 0, "At least one custom frame is required");
BUILD_ASSERT(ARRAY_SIZE(design_frames) == ARRAY_SIZE(design_frame_duration_ms),
             "One duration per frame is required");
BUILD_ASSERT(ARRAY_SIZE(design_frames[0]) == MATRIX_PIXELS, "Invalid frame size");

uint32_t design_render(struct led_rgb p[MATRIX_ROWS][MATRIX_COLS])
{
	static size_t index;
	memcpy(p, design_frames[index], sizeof(design_frames[0]));
	uint32_t duration = design_frame_duration_ms[index];
	index = (index + 1) % ARRAY_SIZE(design_frames);
	return duration;
}
