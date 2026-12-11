#include <assert.h>
#include <stdio.h>
#include "atum.h"

int main(int argc, char **argv)
{
    assert(argc == 2);
    FILE *f = fopen(argv[1], "rb");
    assert(f);
    uint8_t expected[64];
    assert(fread(expected, 1, sizeof expected, f) == sizeof expected);
    assert(fgetc(f) == EOF);
    fclose(f);
    assert(*atum_memory() == 0);
    for (unsigned i = 0; i < 64; ++i) assert(atum_bitmap()[i] == 0);
    for (unsigned pass = 0; pass < 3; ++pass) {
        *atum_memory() = (uint16_t)(0xdead + pass);
        for (unsigned i = 0; i < 64; ++i) atum_bitmap()[i] = (uint8_t)~expected[i];
        assert(atum_boot() == 0x1337);
        assert(*atum_memory() == 0x1337);
        for (unsigned i = 0; i < 64; ++i) assert(atum_bitmap()[i] == expected[i]);
    }
    puts("NULL PASS | execute, initial RAM, overwrite, readback, 64 bytes, repeated boot");
    return 0;
}
