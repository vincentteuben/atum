#include <assert.h>
#include <stdio.h>
#include "atum.h"
#include "flame.h"

int main(int argc, char **argv)
{
    uint8_t original[64], image[FLAME_2K];
    volatile uint8_t guarded[FLAME_2K + 2];
    volatile uint8_t *ram = guarded + 1;
    assert(argc == 2);
    FILE *f = fopen(argv[1], "rb");
    assert(f && fread(original, 1, 64, f) == 64 && fgetc(f) == EOF);
    fclose(f);
    assert(atum_boot() == ATUM_MAGIC);

    image[0] = 0x5a;
    assert(!flame_logo(image, 0) && !flame_logo(image, 1023));
    assert(image[0] == 0x5a);
    for (size_t size = FLAME_1K; size <= FLAME_2K; size *= 2) {
        assert(flame_logo(image, size));
        /* Independent oracle: each original nibble becomes two 4-pixel runs. */
        for (size_t i = 0; i < size; ++i) {
            const size_t row = i / 16, col = i % 16;
            const size_t top = size == FLAME_2K ? 32 : 0;
            uint8_t expected = 0;
            if (row >= top && row < top + 64) {
                const uint8_t b = original[(row - top) / 4 * 4 + col / 4];
                const unsigned shift = 6 - 2 * (col % 4);
                expected = ((b >> shift) & 2 ? 0xf0 : 0) | ((b >> shift) & 1 ? 0x0f : 0);
            }
            assert(image[i] == expected);
        }
        guarded[0] = 0xa5;
        guarded[size + 1] = 0x5a;
        for (size_t i = 0; i < size; ++i)
            ram[i] = (uint8_t)~image[i];
        assert(!flame_verify(ram, image, size));
        flame_write(ram, image, size);
        assert(flame_verify(ram, image, size));
        assert(guarded[0] == 0xa5 && guarded[size + 1] == 0x5a);
        ram[size - 1] ^= 1;
        assert(!flame_verify(ram, image, size));
        flame_write(ram, image, size);
        assert(flame_verify(ram, image, size));
    }
    flame_write(ram, image, 0);
    assert(flame_verify(ram, image, 0));
    puts("FLAME TEST PASS | 1K + 2K PNG oracle, poison, guards, corruption, recovery");
    return 0;
}
