#pragma once
#include "hal/display.h"

inline constexpr Pixel WHITE = 0xffff;
inline constexpr Pixel BLACK = 0x0000;

class Graphics {
public:
    void clear(Pixel color);
    void fill_circle(int x,int y,int radius,Pixel color);
    void digit(int x,int y,int scale,int value,Pixel color);
    void colon(int x,int y,int scale,Pixel color);
    void fill_rect(int x, int y, int w, int h, Pixel color);
};
extern Graphics gfx;
