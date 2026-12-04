#include "kehmra_canvas.h"
#include "gfx.h"
#define KEHMRA_IMPLEMENTATION
#include "kehmra/kehmra.h"

void kehmra_scratch_reset();
KehmraCanvas vector_gfx;

static Pixel rgb565(uint32_t c)
{
    return Pixel(((c>>8)&0xf800)|((c>>5)&0x07e0)|((c>>3)&0x001f));
}
static void video_clear(uint32_t c) { gfx.clear(rgb565(c)); }
static void video_rect(uint16_t x,uint16_t y,uint16_t w,uint16_t h,uint32_t color)
{
    unsigned a=color>>24;
    if(!a) return;
    if(a==255) { gfx.fill_rect(x,y,w,h,rgb565(color)); return; }
    const unsigned r=(color>>16)&255,g=(color>>8)&255,b=color&255;
    Pixel* pixels=display.framebuffer();
    for(unsigned py=y;py<unsigned(y)+h;++py)
        for(unsigned px=x;px<unsigned(x)+w;++px) {
            Pixel& p=pixels[py*unsigned(display.width())+px];
            unsigned dr=((p>>11)&31)*255/31,dg=((p>>5)&63)*255/63,db=(p&31)*255/31;
            p=rgb565(((r*a+dr*(255-a)+127)/255<<16)|
                     ((g*a+dg*(255-a)+127)/255<<8)|
                      (b*a+db*(255-a)+127)/255);
        }
}
static void video_span(uint16_t x,uint16_t y,uint16_t w,uint32_t c) { video_rect(x,y,w,1,c); }
static void video_pixel(uint16_t x,uint16_t y,uint32_t c) { video_rect(x,y,1,1,c); }

void KehmraCanvas::u8(uint8_t v)
{
    if(size_==sizeof(bytes_)) { overflow_=true; return; }
    bytes_[size_++]=v;
}
void KehmraCanvas::u32(uint32_t v) { for(unsigned i=0;i<4;++i) u8(uint8_t(v>>(8*i))); }
void KehmraCanvas::f32(float v)
{
    uint32_t bits=0; __builtin_memcpy(&bits,&v,4); u32(bits);
}
void KehmraCanvas::fill(uint32_t c) { u8(K_FILL_COLOR); u32(c); }
void KehmraCanvas::clear(uint32_t c)
{
    size_=0; overflow_=false; u8(K_CLEAR); u32(c);
}
void KehmraCanvas::rect(float x,float y,float w,float h,uint32_t c)
{
    fill(c); u8(K_DRAW_RECT); f32(x); f32(y); f32(w); f32(h);
}
void KehmraCanvas::circle(float x,float y,float r,uint32_t c)
{
    fill(c); u8(K_DRAW_CIRCLE); f32(x); f32(y); f32(r);
}
bool KehmraCanvas::present()
{
    u8(K_END);
    if(overflow_ || !display.framebuffer()) return false;
    video_t v{uint16_t(display.width()),uint16_t(display.height()),video_clear,video_pixel,video_span,video_rect};
    kehmra_scratch_reset();
    const auto status=kehmra_execute(&v,bytes_,size_);
    display.invalidate();
    return status.code==K_OK;
}
