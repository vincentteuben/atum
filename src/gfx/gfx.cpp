#include "gfx.h"

Graphics gfx;

void Graphics::clear(Pixel color)
{
    Pixel* pixels = display.framebuffer();
    if (!pixels) return;
    const unsigned count = unsigned(display.width()) * unsigned(display.height());
    for (unsigned i = 0; i < count; ++i) pixels[i] = color;
    display.invalidate();
}

void Graphics::fill_rect(int x, int y, int w, int h, Pixel color)
{
    Pixel* pixels = display.framebuffer();
    if (!pixels || w <= 0 || h <= 0) return;
    const int width = display.width(), height = display.height();
    const int left = x < 0 ? 0 : x;
    const int top = y < 0 ? 0 : y;
    const long long x_end = static_cast<long long>(x) + w;
    const long long y_end = static_cast<long long>(y) + h;
    const int right = x_end > width ? width : int(x_end);
    const int bottom = y_end > height ? height : int(y_end);
    if (left >= right || top >= bottom) return;
    for (int py = top; py < bottom; ++py)
        for (int px = left; px < right; ++px)
            pixels[unsigned(py) * unsigned(width) + unsigned(px)] = color;
    display.invalidate();
}
