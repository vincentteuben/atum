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

void Graphics::fill_circle(int x,int y,int r,Pixel color)
{
    if (r<=0 || r>32767) return;
    for (int dy=-r;dy<=r;++dy) {
        int dx=r;
        while (dx*dx+dy*dy>r*r) --dx;
        fill_rect(x-dx,y+dy,2*dx+1,1,color);
    }
}
void Graphics::digit(int x,int y,int s,int value,Pixel color)
{
    static const unsigned masks[]={0x3f,0x06,0x5b,0x4f,0x66,0x6d,0x7d,0x07,0x7f,0x6f};
    if (value<0 || value>9 || s<8) return;
    const int t=s/6, half=s-t/2;
    const unsigned m=masks[value];
    if(m&1)  fill_rect(x+t,y,s-2*t,t,color);
    if(m&2)  fill_rect(x+s-t,y+t,t,half-t,color);
    if(m&4)  fill_rect(x+s-t,y+s+t/2,t,half-t,color);
    if(m&8)  fill_rect(x+t,y+2*s-t,s-2*t,t,color);
    if(m&16) fill_rect(x,y+s+t/2,t,half-t,color);
    if(m&32) fill_rect(x,y+t,t,half-t,color);
    if(m&64) fill_rect(x+t,y+s-t/2,s-2*t,t,color);
}
void Graphics::colon(int x,int y,int s,Pixel color)
{
    fill_circle(x,y+s/2,s/12,color);
    fill_circle(x,y+3*s/2,s/12,color);
}
