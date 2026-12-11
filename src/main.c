#include <stdio.h>
#include <string.h>
#include "atum.h"
#ifdef ATUM_FLAME
#include "flame.h"
#include "transfer.h"
#include "flame_image.h"
#endif
#if defined(ATUM_BURNER_NULL) || defined(ATUM_BURNER_UBUNTU) || defined(ATUM_BURNER_WINDOWS)
int atum_native_burner_run(const char *path, const char *image);
#endif

int main(int argc, char **argv)
{
    const uint16_t result = atum_boot();
    if (result != ATUM_MAGIC || *atum_memory() != ATUM_MAGIC)
        return 1;
    puts("ATUM / SPARK\n");
    for (unsigned y = 0; y < 16; ++y) {
        for (unsigned x = 0; x < 32; ++x)
            putchar(atum_bitmap()[y * 4 + x / 8] & (0x80u >> (x % 8)) ? '#' : ' ');
        putchar('\n');
    }
    printf("\n0x%04X | CPU + RAM\nLeave a sparkle.\n", (unsigned)result);
    #ifdef ATUM_FLAME
    if (flame_run()) return 1;
    if (atum_transfer_test()) return 1;
    #ifdef ATUM_BURNER_NULL
    /* Headless acceptance path. */
    (void)argv;
    if (argc != 1) return 1;
    return atum_native_burner_run(".pio/build/null/bootloader.nv", ".pio/build/null/kernel.img");
    #elif defined(ATUM_BURNER_UBUNTU)
    if (argc == 3) return flame_image(argv[1], argv[2]);
    if (argc == 4) {
        if (strcmp(argv[3], "--burner") || flame_image(argv[1], argv[2])) return 1;
    } else if (argc != 1) return 1;
    return atum_native_burner_run(".pio/build/ubuntu/bootloader.nv", ".pio/build/ubuntu/kernel.img");
    #elif defined(ATUM_BURNER_WINDOWS)
    if (argc == 3) return flame_image(argv[1], argv[2]);
    if (argc == 6) {
        if (strcmp(argv[3], "--burner") || flame_image(argv[1], argv[2])) return 1;
        return atum_native_burner_run(argv[4], argv[5]);
    }
    if (argc != 1) return 1;
    return atum_native_burner_run(".pio/build/windows/bootloader.nv", ".pio/build/windows/kernel.img");
    #else
    if (argc == 3) return flame_image(argv[1], argv[2]);
    if (argc != 1) return 1;
    return 0;
    #endif
    #else
    (void)argc;
    (void)argv;
    return 0;
    #endif
}
