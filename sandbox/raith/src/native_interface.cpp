#include "native_interface.h"
#include "host_interface.h"
#include <stdio.h>
static uint32_t timer, rng = 1;
static uint8_t keys, mouse;
static uint16_t mx, my;
static uint8_t fb[SCREEN_WIDTH * SCREEN_HEIGHT * 4];
void msg(char* line) { puts(line); }
void c_incr_timer(void) { ++timer; }
uint32_t ticks(void) { return timer; }
void c_set_keymap(uint8_t keymap) { keys = keymap; }
uint8_t key_is_down(uint8_t key) { return (keys & key) != 0; }
uint8_t key_is_up(uint8_t key) { return (keys & key) == 0; }
void c_set_mouseclick(uint8_t state, uint16_t x, uint16_t y) { mouse = state; mx = x; my = y; }
uint8_t mouse_is_down(void) { return mouse & MOUSE_DOWN; }
uint16_t mouse_get_x(void) { return mx; }
uint16_t mouse_get_y(void) { return my; }
int video_res_width(void) { return SCREEN_WIDTH; }
int video_res_height(void) { return SCREEN_HEIGHT; }
int video_fb_size(void) { return sizeof fb; }
uint8_t* video_fb_ptr(void) { return fb; }
void gfx_draw_square(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint32_t color) {
    for (uint32_t py = y; py < uint32_t(y) + h && py < SCREEN_HEIGHT; ++py)
        for (uint32_t px = x; px < uint32_t(x) + w && px < SCREEN_WIDTH; ++px) {
            uint8_t* p = fb + 4 * (py * SCREEN_WIDTH + px);
            p[0] = color >> 24; p[1] = color >> 16; p[2] = color >> 8; p[3] = color;
        }
}
void gfx_clear(uint32_t color) { gfx_draw_square(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, color); }
uint16_t fast_rand16(void) { rng = rng * 1664525u + 1013904223u; return uint16_t(rng >> 16); }
void fast_srand(uint32_t seed) { rng = seed ? seed : 1; }
