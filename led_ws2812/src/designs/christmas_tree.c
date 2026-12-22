/*
 * Copyright (c) 2017 Linaro Limited
 * Copyright (c) 2018 Intel Corporation
 * Original Christmas tree and snow effect.
 * SPDX-License-Identifier: Apache-2.0
 */
#include "../design.h"
#include <stdbool.h>
#include <string.h>
#include <zephyr/random/random.h>
#define RGB(_r, _g, _b) { .r = (_r), .g = (_g), .b = (_b) }

#define LED_C_WHI RGB(0x08, 0x08, 0x08)		/* white */
#define LED_C_RED RGB(0x20, 0x00, 0x00)		/* red */
#define LED_C_GRE RGB(0x00, 0x10, 0x00)		/* green */
#define LED_C_BLU RGB(0x00, 0x00, 0x20)		/* blue */
#define LED_C_YEL RGB(0x40, 0x40, 0x00) 	/* yellow*/
#define LED_C_YE2 RGB(0x10, 0x10, 0x00) 	/* yellow light*/
#define LED_C_BRO RGB(0x30, 0x10, 0x04)   	/* brown */
#define LED_C_OFF  RGB(0x00, 0x00, 0x00)	/* off */
static const struct led_rgb christmas_tree[17][17] =
{
    {LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF},
	{LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_YEL, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF},

    {LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_GRE, LED_C_YE2, LED_C_GRE, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF},
    {LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_YE2, LED_C_GRE, LED_C_YE2, LED_C_GRE, LED_C_YE2, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF},
    {LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_GRE, LED_C_GRE, LED_C_YE2, LED_C_YE2, LED_C_YE2, LED_C_GRE, LED_C_GRE, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF},
    {LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_GRE, LED_C_GRE, LED_C_GRE, LED_C_GRE, LED_C_YE2, LED_C_GRE, LED_C_GRE, LED_C_GRE, LED_C_GRE, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF},

    {LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_RED, LED_C_OFF, LED_C_BLU, LED_C_YE2, LED_C_YE2, LED_C_YE2, LED_C_BLU, LED_C_OFF, LED_C_RED, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF},
    {LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_GRE, LED_C_YE2, LED_C_GRE, LED_C_YE2, LED_C_GRE, LED_C_YE2, LED_C_GRE, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF},
    {LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_GRE, LED_C_YE2, LED_C_GRE, LED_C_GRE, LED_C_YE2, LED_C_GRE, LED_C_GRE, LED_C_YE2, LED_C_GRE, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF},
    {LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_GRE, LED_C_YE2, LED_C_GRE, LED_C_GRE, LED_C_GRE, LED_C_YE2, LED_C_GRE, LED_C_GRE, LED_C_GRE, LED_C_YE2, LED_C_GRE, LED_C_OFF, LED_C_OFF, LED_C_OFF},
    {LED_C_OFF, LED_C_OFF, LED_C_GRE, LED_C_YE2, LED_C_GRE, LED_C_GRE, LED_C_GRE, LED_C_GRE, LED_C_YE2, LED_C_GRE, LED_C_GRE, LED_C_GRE, LED_C_GRE, LED_C_YE2, LED_C_GRE, LED_C_OFF, LED_C_OFF},

    {LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_RED, LED_C_OFF, LED_C_BLU, LED_C_OFF, LED_C_BRO, LED_C_RED, LED_C_BRO, LED_C_OFF, LED_C_BLU, LED_C_OFF, LED_C_RED, LED_C_OFF, LED_C_OFF, LED_C_OFF},
	{LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_BRO, LED_C_BRO, LED_C_BRO, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF},
    {LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_BRO, LED_C_BRO, LED_C_BRO, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF},
    {LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_BRO, LED_C_BRO, LED_C_BRO, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF},
	{LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI},
	{LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI}
};
static int8_t snowScreen[17][17];
uint32_t design_render(struct led_rgb pixels[MATRIX_ROWS][MATRIX_COLS])
{
	// Restore the tree before applying this frame's snow.
	memcpy(pixels, christmas_tree, sizeof(christmas_tree));
	// Apply snow mask
	for(uint8_t snowRow = MATRIX_ROWS-1; snowRow > 0; snowRow--)
	{
		// Copy snow mask from upper row to current row
		memcpy(snowScreen[snowRow], snowScreen[snowRow-1], sizeof(snowScreen[0]));
		// Draw snow pixels according to mask
		for(uint8_t snowPixel = 0; snowPixel < MATRIX_COLS; snowPixel++)
		{
			// Check for image				
			bool treePixel = pixels[snowRow][snowPixel].r || pixels[snowRow][snowPixel].g || pixels[snowRow][snowPixel].b;
			uint8_t snowIntensity = snowScreen[snowRow][snowPixel];
			// Draw if empty or high intensity
			if(!treePixel || (snowIntensity>20))
			{
				pixels[snowRow][snowPixel] = (struct led_rgb){.r=snowIntensity,.g=snowIntensity,.b=snowIntensity};
			}
		}
	}
	for(uint8_t topRowPixel = 0; topRowPixel < MATRIX_COLS; topRowPixel++)
	{
		// Generate a random number
		uint32_t r32 = sys_rand32_get();
		// Probability of 1/32 of generating snow in the top row
		if(r32 < (1 << 27))
		{
			uint8_t snowIntensity = (r32 & 0x0000001F) + 1;
			snowScreen[0][topRowPixel] = snowIntensity;
			pixels[0][topRowPixel] = (struct led_rgb){.r=snowIntensity,.g=snowIntensity,.b=snowIntensity};
		}
		else {
			snowScreen[0][topRowPixel] = 0;
		}

	}

	return CONFIG_SAMPLE_LED_UPDATE_DELAY;
}
