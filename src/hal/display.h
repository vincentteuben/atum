#pragma once

using Pixel = unsigned short;
static_assert(sizeof(Pixel) == 2, "RGB565 requires 16-bit pixels");

class Display {
    Pixel* pixels_ = nullptr;
    int width_ = 0, height_ = 0;
    bool dirty_ = false;
public:
    bool bind(Pixel* pixels, unsigned capacity, int width, int height);
    Pixel* framebuffer() const { return pixels_; }
    int width() const { return width_; }
    int height() const { return height_; }
    void invalidate() { dirty_ = true; }
    bool take_dirty() { const bool dirty = dirty_; dirty_ = false; return dirty; }
};
extern Display display;
