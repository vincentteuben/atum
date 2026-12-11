#include "atum.h"
#include "flame.h"

int flame_logo(uint8_t *image, size_t size)
{
    if (size != FLAME_1K && size != FLAME_2K)
        return 0;

    /* Enlarge SPARK 4x; centre it in the larger 2K bitmap. */
    const unsigned top = size == FLAME_2K ? 32 : 0;
    for (size_t i = 0; i < size; ++i)
        image[i] = 0;

    for (unsigned y = 0; y < 64; ++y) {
        for (unsigned x = 0; x < 128; ++x) {
            const unsigned sx = x / 4, sy = y / 4;
            if (atum_bitmap()[sy * 4 + sx / 8] & (0x80u >> (sx % 8)))
                image[(y + top) * 16 + x / 8] |= 0x80u >> (x % 8);
        }
    }
    return 1;
}

void flame_write(volatile uint8_t *ram, const uint8_t *image, size_t size)
{
    for (size_t i = 0; i < size; ++i)
        ram[i] = image[i];
}

int flame_verify(const volatile uint8_t *ram, const uint8_t *image, size_t size)
{
    for (size_t i = 0; i < size; ++i)
        if (ram[i] != image[i])
            return 0;
    return 1;
}
