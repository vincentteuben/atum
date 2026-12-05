#ifndef HOST_INTERFACE_H
#define HOST_INTERFACE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C"
{
#endif
// Host-to-computer input. The platform supplies time and input state.
void c_incr_timer(void);
void c_set_keymap(uint8_t keymap);
void c_set_mouseclick(uint8_t state, uint16_t x, uint16_t y);
#ifdef __cplusplus
}
#endif
#endif
