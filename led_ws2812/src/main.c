/*
 * Copyright (c) 2017 Linaro Limited
 * Copyright (c) 2018 Intel Corporation
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <sys/types.h>

#include <zephyr/logging/log.h>
LOG_MODULE_REGISTER(main);

#include <zephyr/kernel.h>
#include <zephyr/drivers/led_strip.h>
#include <zephyr/device.h>
#include <zephyr/sys/util.h>
#include <zephyr/random/random.h>

#define STRIP_NODE		DT_ALIAS(led_strip)
#define STRIP_NUM_PIXELS	DT_PROP(DT_ALIAS(led_strip), chain_length)

// TODO: Hardcoded rows and columns
#define MATRIX_ROWS	17
#define MATRIX_COLS	17

BUILD_ASSERT(STRIP_NUM_PIXELS == MATRIX_ROWS * MATRIX_COLS,
	     "LED chain length must match the fixed 17 x 17 matrix");

#define RGB(_r, _g, _b) { .r = (_r), .g = (_g), .b = (_b) }

typedef enum 
{
	E_BOTTOM_UP,
	E_UP_BOTTOM
} e_matrixDirecton;

static e_matrixDirecton matrixDirection = E_UP_BOTTOM;

#define LED_C_WHI RGB(0x08, 0x08, 0x08)		/* white */
#define LED_C_RED RGB(0x20, 0x00, 0x00)		/* red */
#define LED_C_GRE RGB(0x00, 0x10, 0x00)		/* green */
#define LED_C_BLU RGB(0x00, 0x00, 0x20)		/* blue */
#define LED_C_YEL RGB(0x40, 0x40, 0x00) 	/* yellow*/
#define LED_C_YE2 RGB(0x10, 0x10, 0x00) 	/* yellow light*/
#define LED_C_BRO RGB(0x30, 0x10, 0x04)   	/* brown */
#define LED_C_OFF  RGB(0x00, 0x00, 0x00)	/* off */

static const struct led_rgb colorSequence[] = 
{
	LED_C_RED, 
	LED_C_GRE, 
	LED_C_BLU
};

// This are values sent to the led strip
static struct led_rgb pixels[STRIP_NUM_PIXELS];

// This the desired image
// static const struct led_rgb christmas_tree[17][17] = 
// {
//     {LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF},
// 	{LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_YEL, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF},

//     {LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_WHI, LED_C_GRE, LED_C_WHI, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF},
//     {LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_WHI, LED_C_GRE, LED_C_WHI, LED_C_GRE, LED_C_WHI, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF},
//     {LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_WHI, LED_C_GRE, LED_C_WHI, LED_C_GRE, LED_C_WHI, LED_C_GRE, LED_C_WHI, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF},
//     {LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_GRE, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF},
    
//     {LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_GRE, LED_C_WHI, LED_C_GRE, LED_C_WHI, LED_C_GRE, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF},
//     {LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_GRE, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_GRE, LED_C_WHI, LED_C_GRE, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF},
//     {LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_GRE, LED_C_WHI, LED_C_GRE, LED_C_WHI, LED_C_GRE, LED_C_WHI, LED_C_GRE, LED_C_WHI, LED_C_GRE, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF},
//     {LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_WHI, LED_C_WHI, LED_C_GRE, LED_C_WHI, LED_C_GRE, LED_C_WHI, LED_C_GRE, LED_C_WHI, LED_C_GRE, LED_C_WHI, LED_C_WHI, LED_C_OFF, LED_C_OFF, LED_C_OFF},
//     {LED_C_OFF, LED_C_OFF, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_GRE, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_GRE, LED_C_WHI, LED_C_GRE, LED_C_WHI, LED_C_WHI, LED_C_OFF, LED_C_OFF},

//     {LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_BRO, LED_C_BRO, LED_C_BRO, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF},
// 	{LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_BRO, LED_C_BRO, LED_C_BRO, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF},
//     {LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_BRO, LED_C_BRO, LED_C_BRO, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF},
//     {LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_BRO, LED_C_BRO, LED_C_BRO, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF},
// 	{LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI},
// 	{LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI}
// };

// This the desired image
// static const struct led_rgb christmas_tree[17][17] = 
// {
//     {LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF},
// 	{LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_YEL, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF},

//     {LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_GRE, LED_C_YE2, LED_C_GRE, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF},
//     {LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_YE2, LED_C_GRE, LED_C_YE2, LED_C_GRE, LED_C_YE2, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF},
//     {LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_GRE, LED_C_GRE, LED_C_YE2, LED_C_YE2, LED_C_YE2, LED_C_GRE, LED_C_GRE, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF},
//     {LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_GRE, LED_C_GRE, LED_C_GRE, LED_C_GRE, LED_C_YE2, LED_C_GRE, LED_C_GRE, LED_C_GRE, LED_C_GRE, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF},
    
//     {LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_RED, LED_C_OFF, LED_C_BLU, LED_C_YE2, LED_C_YE2, LED_C_YE2, LED_C_BLU, LED_C_OFF, LED_C_RED, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF},
//     {LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_GRE, LED_C_YE2, LED_C_GRE, LED_C_YE2, LED_C_GRE, LED_C_YE2, LED_C_GRE, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF},
//     {LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_GRE, LED_C_YE2, LED_C_GRE, LED_C_GRE, LED_C_YE2, LED_C_GRE, LED_C_GRE, LED_C_YE2, LED_C_GRE, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF},
//     {LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_GRE, LED_C_YE2, LED_C_GRE, LED_C_GRE, LED_C_GRE, LED_C_YE2, LED_C_GRE, LED_C_GRE, LED_C_GRE, LED_C_YE2, LED_C_GRE, LED_C_OFF, LED_C_OFF, LED_C_OFF},
//     {LED_C_OFF, LED_C_OFF, LED_C_GRE, LED_C_YE2, LED_C_GRE, LED_C_GRE, LED_C_GRE, LED_C_GRE, LED_C_YE2, LED_C_GRE, LED_C_GRE, LED_C_GRE, LED_C_GRE, LED_C_YE2, LED_C_GRE, LED_C_OFF, LED_C_OFF},

//     {LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_RED, LED_C_OFF, LED_C_BLU, LED_C_OFF, LED_C_BRO, LED_C_RED, LED_C_BRO, LED_C_OFF, LED_C_BLU, LED_C_OFF, LED_C_RED, LED_C_OFF, LED_C_OFF, LED_C_OFF},
// 	{LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_BRO, LED_C_BRO, LED_C_BRO, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF},
//     {LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_BRO, LED_C_BRO, LED_C_BRO, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF},
//     {LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_BRO, LED_C_BRO, LED_C_BRO, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF},
// 	{LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI},
// 	{LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI, LED_C_WHI}
// };

// static const struct led_rgb text_2025[17][17] = 
// {
//     {LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF},
// 	{LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF},
//     {LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF},
//     {LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF},
//     {LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF},

//     {LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF},
//     {LED_C_OFF, LED_C_RED, LED_C_RED, LED_C_RED, LED_C_OFF, LED_C_RED, LED_C_RED, LED_C_RED, LED_C_OFF, LED_C_RED, LED_C_RED, LED_C_RED, LED_C_OFF, LED_C_RED, LED_C_RED, LED_C_RED, LED_C_OFF},
//     {LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_RED, LED_C_OFF, LED_C_RED, LED_C_OFF, LED_C_RED, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_RED, LED_C_OFF, LED_C_RED, LED_C_OFF, LED_C_OFF, LED_C_OFF},
//     {LED_C_OFF, LED_C_RED, LED_C_RED, LED_C_RED, LED_C_OFF, LED_C_RED, LED_C_OFF, LED_C_RED, LED_C_OFF, LED_C_RED, LED_C_RED, LED_C_RED, LED_C_OFF, LED_C_RED, LED_C_RED, LED_C_RED, LED_C_OFF},
//     {LED_C_OFF, LED_C_RED, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_RED, LED_C_OFF, LED_C_RED, LED_C_OFF, LED_C_RED, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_RED, LED_C_OFF},

//     {LED_C_OFF, LED_C_RED, LED_C_RED, LED_C_RED, LED_C_OFF, LED_C_RED, LED_C_RED, LED_C_RED, LED_C_OFF, LED_C_RED, LED_C_RED, LED_C_RED, LED_C_OFF, LED_C_RED, LED_C_RED, LED_C_RED, LED_C_OFF},
//     {LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF},
// 	{LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF},
//     {LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF},
//     {LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF},

// 	{LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF},
// 	{LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF, LED_C_OFF},
// };

static const bool text_mask_2025[17][17] = 
{
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
	{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},

    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 1, 1, 0, 0, 0, 1, 0, 0, 1, 1, 0, 0, 1, 1, 1, 0},
    {0, 0, 0, 1, 0, 1, 0, 1, 0, 0, 0, 1, 0, 1, 0, 0, 0},
    {0, 0, 1, 0, 0, 1, 0, 1, 0, 0, 1, 0, 0, 1, 1, 0, 0},
    {0, 1, 0, 0, 0, 1, 0, 1, 0, 1, 0, 0, 0, 0, 0, 1, 0},

    {0, 1, 1, 1, 0, 0, 1, 0, 0, 1, 1, 1, 0, 1, 1, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
	{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},

	{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
	{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
};

static int8_t snowScreen[17][17] = {0};
static struct led_rgb finalImage[17][17];


static void setMatrixImage(const struct led_rgb array[MATRIX_ROWS][MATRIX_COLS])
{
	size_t index = 0;
	switch(matrixDirection)
	{
		case E_BOTTOM_UP:
		// Set rows
		for(uint32_t row = 0; row < MATRIX_ROWS; row++)
		{
			// Even rows are just copied
			if(row%2==0)
			{
				memcpy(&pixels[index], array[row], sizeof(array[0]));
				index+= MATRIX_COLS;
			}
			else
			{
				for(uint32_t col = 0; col < MATRIX_COLS; col++)
				{
					pixels[index++] = array[row][MATRIX_COLS-(col+1)];
				}
			}
		}
		break;
		case E_UP_BOTTOM:  
		// Set rows
		for(uint32_t row = 0; row < MATRIX_ROWS; row++)
		{
			// Even rows are just copied
			if(row%2==0)
			{
				memcpy(&pixels[index], array[MATRIX_ROWS - 1 - row], sizeof(array[0]));
				index+= MATRIX_COLS;
			}
			else
			{
				for(uint32_t col = 0; col < MATRIX_COLS; col++)
				{
					pixels[index++] = array[MATRIX_ROWS - 1 - row][MATRIX_COLS-(col+1)];
				}
			}
		}		
		break;
	}
}

static const struct device *const strip = DEVICE_DT_GET(STRIP_NODE);

int main(void)
{
	int rc;

	if (device_is_ready(strip)) {
		LOG_INF("Found LED strip device %s", strip->name);
	} else {
		LOG_ERR("LED strip device %s is not ready", strip->name);
		return 0;
	}

	LOG_INF("Displaying pattern on strip");

	const int64_t refreshTimeMs = 2000;
	int64_t timeOld_ms = -refreshTimeMs-1;
	int64_t timeCurrent_ms;
	size_t colorIndex = 0;
	while(1)
	{
		// (Re)Draw Image
		//memcpy(finalImage, christmas_tree, sizeof(finalImage));
		for(size_t row = 0; row < MATRIX_ROWS; row++)
		{
			for(size_t col = 0; col < MATRIX_COLS; col ++)
			{
				if(text_mask_2025[row][col])
				{
					finalImage[row][col] = colorSequence[colorIndex];
				}
				else 
				{
					finalImage[row][col] = (struct led_rgb)LED_C_OFF;
				}
			}
		}
		timeCurrent_ms = k_uptime_get();		
		if((timeCurrent_ms - timeOld_ms) > refreshTimeMs)
		{
			timeOld_ms = timeCurrent_ms;
			if(++colorIndex >= sizeof(colorSequence)/sizeof(colorSequence[0]))
			{
				colorIndex = 0;
			}
		}
		// Apply snow mask
		for(uint8_t snowRow = MATRIX_ROWS-1; snowRow > 0; snowRow--)
		{
			// Copy snow mask from upper row to current row
			memcpy(snowScreen[snowRow], snowScreen[snowRow-1], sizeof(snowScreen[0]));
			// Draw snow pixels according to mask
			for(uint8_t snowPixel = 0; snowPixel < MATRIX_COLS; snowPixel++)
			{
				// Check for image				
				bool treePixel = finalImage[snowRow][snowPixel].r || finalImage[snowRow][snowPixel].g || finalImage[snowRow][snowPixel].b;
				uint8_t snowIntensity = snowScreen[snowRow][snowPixel];
				// Draw if empty or high intensity
				if(!treePixel || (snowIntensity>20))
				{
					finalImage[snowRow][snowPixel] = (struct led_rgb){.r=snowIntensity,.g=snowIntensity,.b=snowIntensity};;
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
				finalImage[0][topRowPixel] = (struct led_rgb){.r=snowIntensity,.g=snowIntensity,.b=snowIntensity};
			}
			else {
				snowScreen[0][topRowPixel] = 0;
			}

		}

		setMatrixImage(finalImage);
	 	rc = led_strip_update_rgb(strip, pixels, STRIP_NUM_PIXELS);
		if (rc < 0) {
			LOG_ERR("Couldn't update LED strip: %d", rc);
		}
		k_sleep(K_MSEC(CONFIG_SAMPLE_LED_UPDATE_DELAY));
	} 

	// Pixel dancing test
	// while (1) 	
	// {	
	// 	static struct led_rgb testMatrix[17][17];
	// 	for(size_t idx = 0; idx < MATRIX_COLS-1; idx++)
	// 	{			
	// 		memset(testMatrix, 0x00, sizeof(testMatrix));
	// 		// Bottom row
	// 		testMatrix[0][idx] = (struct led_rgb) LED_C_BLU;
	// 		// Upper row
	// 		testMatrix[MATRIX_COLS-1][MATRIX_ROWS - 1 - idx] = (struct led_rgb) LED_C_BLU;
	// 		// First column
	// 		testMatrix[MATRIX_ROWS-1-idx][0] = (struct led_rgb) LED_C_BLU;
	// 		// Last column
	// 		testMatrix[idx][MATRIX_COLS-1] = (struct led_rgb) LED_C_BLU;

	// 		// Update pixel array
	// 		setMatrixImage(testMatrix);
	// 		rc = led_strip_update_rgb(strip, pixels, STRIP_NUM_PIXELS);

	// 		if (rc) {
	// 			LOG_ERR("couldn't update strip: %d", rc);
	// 		}
	// 		k_sleep(K_MSEC(75));
	// 	}

	// }
	// return 0;
}
