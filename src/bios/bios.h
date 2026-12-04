#pragma once
#include "hal/display.h"
#include "hal/touch.h"
#include "hal/clock.h"
#include "hal/speaker.h"

struct BiosConfig {
    int display_width;
    int display_height;
    Pixel* framebuffer;
    unsigned framebuffer_pixels;
    bool touch_enabled;
    bool clock_enabled = false;
    bool audio_enabled = false;
};

inline bool bios_init(const BiosConfig& config)
{
    if (!display.bind(config.framebuffer, config.framebuffer_pixels,
                      config.display_width, config.display_height)) return false;
    touch.configure(config.touch_enabled ? config.display_width : 0,
                    config.touch_enabled ? config.display_height : 0);
    clock_device.configure(config.clock_enabled);
    speaker.configure(config.audio_enabled);
    return true;
}
