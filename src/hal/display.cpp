#include "display.h"

Display display;

bool Display::bind(Pixel* pixels, unsigned capacity, int width, int height)
{
    if (!pixels || width <= 0 || height <= 0 ||
        unsigned(width) > capacity / unsigned(height)) return false;
    pixels_ = pixels;
    width_ = width;
    height_ = height;
    dirty_ = false;
    return true;
}
