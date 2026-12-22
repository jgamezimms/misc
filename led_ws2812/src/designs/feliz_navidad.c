/* SPDX-License-Identifier: Apache-2.0 */
/* Snowman and green "Feliz Navidad" from the supplied LED Matrix Studio JSON.
 * The 114 original frames are reconstructed losslessly from a fixed image
 * and a scrolling monochrome mask. Logical coordinates, top-left origin.
 */
#include "../design.h"
#include <zephyr/sys/util.h>

#define SCROLL_STEPS 114
#define TEXT_START_X 18

/* Palette index 0 is transparent to the text behind the snowman. */
static const struct led_rgb palette[] = {
	{ .r = 0, .g = 0, .b = 0 },
	{ .r = 21, .g = 27, .b = 41 },
	{ .r = 27, .g = 30, .b = 41 },
	{ .r = 17, .g = 23, .b = 36 },
	{ .r = 39, .g = 44, .b = 59 },
	{ .r = 51, .g = 57, .b = 77 },
	{ .r = 50, .g = 56, .b = 74 },
	{ .r = 77, .g = 30, .b = 3 },
	{ .r = 38, .g = 43, .b = 57 },
	{ .r = 77, .g = 11, .b = 8 },
	{ .r = 31, .g = 34, .b = 46 },
	{ .r = 33, .g = 37, .b = 50 },
	{ .r = 11, .g = 14, .b = 20 },
	{ .r = 27, .g = 30, .b = 40 },
	{ .r = 42, .g = 47, .b = 62 },
	{ .r = 23, .g = 26, .b = 35 },
};

/* One hexadecimal palette index per logical pixel (no string terminators). */
static const char background[MATRIX_ROWS][MATRIX_COLS] = {
	"00000011111000000",
	"02000011111000000",
	"00000333333340000",
	"00000055555000000",
	"00600050505000000",
	"00000055755000000",
	"00008055555000000",
	"00000999999900000",
	"000000555590a0b00",
	"00000555559500000",
	"00000555c55500000",
	"00005555555550000",
	"0d000555c55500000",
	"00000555555500020",
	"00e00055c55000000",
	"00000000500000000",
	"fffffffffffffffff",
};

/* One column per word-strip pixel; bit y represents logical row y.
 * All set bits lie within rows 2 through 12, so 16 bits are sufficient.
 * Text hidden by the foreground in every exported frame is irrelevant.
 */
static const uint16_t text_columns[] = {
	0x1ff8, 0x0088, 0x0088, 0x0088, 0x0088, 0x0088, 0x0000, 0x0000,
	0x0780, 0x0940, 0x1120, 0x1120, 0x1120, 0x1160, 0x09c0, 0x0000,
	0x0000, 0x1ffc, 0x0000, 0x0000, 0x1fec, 0x0000, 0x0000, 0x1820,
	0x1420, 0x1220, 0x1120, 0x10a0, 0x1060, 0x0000, 0x0000, 0x0000,
	0x0000, 0x0000, 0x0000, 0x1ff8, 0x0018, 0x0020, 0x00c0, 0x0300,
	0x0400, 0x1800, 0x1ff8, 0x0000, 0x0000, 0x0e40, 0x1120, 0x1120,
	0x1120, 0x0920, 0x1fc0, 0x0000, 0x0060, 0x0380, 0x0c00, 0x1000,
	0x0c00, 0x0380, 0x0060, 0x0000, 0x1fec, 0x0000, 0x0000, 0x0780,
	0x0840, 0x1020, 0x1020, 0x1020, 0x0840, 0x1ffc, 0x0000, 0x0000,
	0x0e40, 0x1120, 0x1120, 0x1120, 0x0920, 0x1fc0, 0x0000, 0x0000,
	0x0780, 0x0840, 0x1020, 0x1020, 0x1020, 0x0840, 0x1ffc,
};

BUILD_ASSERT(MATRIX_ROWS == 17 && MATRIX_COLS == 17, "Expected 17 x 17");
BUILD_ASSERT(ARRAY_SIZE(text_columns) == 87, "Unexpected text width");

uint32_t design_render(struct led_rgb pixels[MATRIX_ROWS][MATRIX_COLS])
{
	static unsigned int step;
	const struct led_rgb text_color = { .r = 30, .g = 237, .b = 2 };

	for (int y = 0; y < MATRIX_ROWS; y++) {
		for (int x = 0; x < MATRIX_COLS; x++) {
			char c = background[y][x];
			unsigned int index = c <= '9' ? c - '0' : c - 'a' + 10;
			int col = x + (int)step - TEXT_START_X;

			pixels[y][x] = palette[index];
			if (index == 0 && col >= 0 &&
			    col < (int)ARRAY_SIZE(text_columns) &&
			    (text_columns[col] & (1U << y))) {
				pixels[y][x] = text_color;
			}
		}
	}

	step = (step + 1U) % SCROLL_STEPS;
	return CONFIG_SAMPLE_LED_UPDATE_DELAY;
}
