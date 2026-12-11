#include <stdint.h>

/* Caller owns two disjoint, equally sized RAM ranges. */
uint32_t atum_flame_copy(volatile uint8_t *dst, const uint8_t *src, uint32_t size)
{
    for (uint32_t i = 0; i < size; ++i)
        dst[i] = src[i];
    for (uint32_t i = 0; i < size; ++i)
        if (dst[i] != src[i]) return 0;
    return 1;
}
