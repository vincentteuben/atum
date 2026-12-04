#pragma once
#include "hal/display.h"
#include "hal/touch.h"

struct BiosConfig {
    int display_width;
    int display_height;
    Pixel* framebuffer;
    unsigned framebuffer_pixels;
    bool touch_enabled;
};

inline bool bios_init(const BiosConfig& config)
{
    if (!display.bind(config.framebuffer, config.framebuffer_pixels,
                      config.display_width, config.display_height)) return false;
    touch.configure(config.touch_enabled ? config.display_width : 0,
                    config.touch_enabled ? config.display_height : 0);
    return true;
}
