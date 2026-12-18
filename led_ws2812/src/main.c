/*
 * Copyright (c) 2017 Linaro Limited
 * Copyright (c) 2018 Intel Corporation
 * SPDX-License-Identifier: Apache-2.0
 */
#include <zephyr/device.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/util.h>
#include "design.h"
LOG_MODULE_REGISTER(main);
#define STRIP_NODE DT_ALIAS(led_strip)
#define STRIP_NUM_PIXELS DT_PROP(STRIP_NODE, chain_length)
BUILD_ASSERT(STRIP_NUM_PIXELS == MATRIX_PIXELS, "LED chain length must match matrix");
static const struct device *const strip = DEVICE_DT_GET(STRIP_NODE);
static struct led_rgb image[MATRIX_ROWS][MATRIX_COLS];
static struct led_rgb pixels[MATRIX_PIXELS];

static void map_image(void)
{
#ifdef CONFIG_LED_DESIGN_CUSTOM
	const uint8_t brightness = design_brightness_percent();
#else
	const uint8_t brightness = CONFIG_LED_BRIGHTNESS_PERCENT;
#endif

	for (size_t row = 0; row < MATRIX_ROWS; row++) {
		size_t y = IS_ENABLED(CONFIG_LED_MATRIX_BOTTOM_FIRST) ? MATRIX_ROWS - 1 - row : row;
		for (size_t col = 0; col < MATRIX_COLS; col++) {
			size_t x = row % 2 ? MATRIX_COLS - 1 - col : col;
			struct led_rgb c = image[y][x];
			pixels[row * MATRIX_COLS + col] = (struct led_rgb){
				.r = c.r * brightness / 100,
				.g = c.g * brightness / 100,
				.b = c.b * brightness / 100,
			};
		}
	}
}
int main(void)
{
	if (!device_is_ready(strip)) {
		LOG_ERR("LED strip is not ready");
		return 0;
	}
	LOG_INF("Displaying selected LED design on %s", strip->name);
	while (1) {
		int64_t start = k_uptime_get();
		uint32_t period = design_render(image);
		map_image();
		int rc = led_strip_update_rgb(strip, pixels, MATRIX_PIXELS);
		if (rc < 0) {
			LOG_ERR("LED update failed: %d", rc);
		}
		/* Account for transfer time; never busy-loop if the period is too short. */
		int64_t remaining = period - (k_uptime_get() - start);
		k_sleep(K_MSEC(MAX(remaining, 1)));
	}
}
