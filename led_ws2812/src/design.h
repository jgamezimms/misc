/* SPDX-License-Identifier: Apache-2.0 */
#ifndef LED_MATRIX_DESIGN_H
#define LED_MATRIX_DESIGN_H
#include <stdint.h>
#include <zephyr/drivers/led_strip.h>
#define MATRIX_ROWS 17
#define MATRIX_COLS 17
#define MATRIX_PIXELS (MATRIX_ROWS * MATRIX_COLS)
/* Render logical top-left row-major RGB pixels. Return the frame period in ms. */
uint32_t design_render(struct led_rgb pixels[MATRIX_ROWS][MATRIX_COLS]);
#endif
