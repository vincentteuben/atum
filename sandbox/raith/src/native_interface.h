#ifndef NATIVE_INTERFACE_H
#define NATIVE_INTERFACE_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define SCREEN_WIDTH 800
#define SCREEN_HEIGHT 480
#define KEY_LEFT 0x80
#define KEY_RIGHT 0x40
#define KEY_UP 0x20
#define KEY_DOWN 0x10
#define KEY_A 0x08
#define KEY_B 0x04
#define KEY_SELECT 0x02
#define KEY_START 0x01
#define MOUSE_DOWN 0x80
#define MOUSE_UP 0x40
#define COLOR_BLACK 0x000000ffu
#define COLOR_WHITE 0xffffffffu
#define COLOR_GRAY 0x808080ffu
#define COLOR_LIGHTGRAY 0xb0b0b0ffu
#define COLOR_DARKGRAY 0x404040ffu
#define COLOR_RED 0xff0000ffu
#define COLOR_GREEN 0x00ff00ffu
#define COLOR_BLUE 0x0000ffffu
#define COLOR_YELLOW 0xffff00ffu
#define COLOR_CYAN 0x00ffffffu
#define COLOR_MAGENTA 0xff00ffffu
#define COLOR_ORANGE 0xff8000ffu
#define COLOR_PURPLE 0x8000ffffu
#define COLOR_BROWN 0x804000ffu
#define COLOR_PINK 0xff80b0ffu
void msg(char* line);
uint32_t ticks(void);
uint8_t key_is_down(uint8_t key);
uint8_t key_is_up(uint8_t key);
uint8_t mouse_is_down(void);
uint16_t mouse_get_x(void);
uint16_t mouse_get_y(void);
int video_res_width(void);
int video_res_height(void);
int video_fb_size(void);
uint8_t* video_fb_ptr(void);
void gfx_clear(uint32_t color);
void gfx_draw_square(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint32_t color);
uint16_t fast_rand16(void);
void fast_srand(uint32_t seed);
#ifdef __cplusplus
}
#endif
#endif
