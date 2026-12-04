#pragma once
#include <stdint.h>

// Small typed bytecode writer. Rendering is performed by upstream KEHMRA.
class KehmraCanvas {
    uint8_t bytes_[32768]{};
    unsigned size_=0;
    bool overflow_=false;
    void u8(uint8_t v);
    void u32(uint32_t v);
    void f32(float v);
    void fill(uint32_t color);
public:
    void clear(uint32_t color);
    void rect(float x,float y,float w,float h,uint32_t color);
    void circle(float x,float y,float r,uint32_t color);
    bool present();
};
extern KehmraCanvas vector_gfx;
