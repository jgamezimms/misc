/* Example generated design: one blue center pixel. Replace using LED Matrix Studio. */
#ifndef LED_CUSTOM_FRAMES_H
#define LED_CUSTOM_FRAMES_H
#include <stdint.h>
#include <zephyr/drivers/led_strip.h>
static const struct led_rgb design_frames[][289] = {
    { [144] = { .r = 0, .g = 0, .b = 255 } },
};
static const uint32_t design_frame_duration_ms[] = { 1000 };
#endif
