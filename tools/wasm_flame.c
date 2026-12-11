#include "atum.h"
#include "flame.h"

static uint8_t image[FLAME_2K];
static volatile uint8_t guarded[FLAME_2K + 2];

volatile uint8_t *atum_flame_ram(void) { return guarded + 1; }

unsigned atum_flame(size_t size, unsigned rounds)
{
    if (*atum_memory() != ATUM_MAGIC || !rounds || rounds > 1000 ||
        !flame_logo(image, size))
        return 0;
    volatile uint8_t *ram = atum_flame_ram();
    if (flame_verify(ram, image, size))
        return 0;
    for (unsigned i = 0; i < rounds; ++i) {
        flame_write(ram, image, size);
        if (!flame_verify(ram, image, size))
            return 0;
    }
    return rounds;
}
