/* SPDX-License-Identifier: Apache-2.0 */
#include "../design.h"
#include <string.h>
#include <zephyr/sys/util.h>
#include "custom.h"

/* Older generated headers did not include dimensions or brightness. */
#ifdef DESIGN_WIDTH
BUILD_ASSERT(DESIGN_WIDTH == MATRIX_COLS && DESIGN_HEIGHT == MATRIX_ROWS,
             "Design dimensions must match matrix");
#endif
#ifndef DESIGN_BRIGHTNESS_PERCENT
#define DESIGN_BRIGHTNESS_PERCENT CONFIG_LED_BRIGHTNESS_PERCENT
#endif
BUILD_ASSERT(DESIGN_BRIGHTNESS_PERCENT >= 1 && DESIGN_BRIGHTNESS_PERCENT <= 100,
             "Invalid design brightness");

uint8_t design_brightness_percent(void)
{
	return DESIGN_BRIGHTNESS_PERCENT;
}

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
