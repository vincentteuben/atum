#include <stdio.h>
#include <time.h>
#include "flame.h"

int flame_run(void)
{
    static uint8_t image[FLAME_2K];
    static volatile uint8_t ram[FLAME_2K];
    const unsigned rounds = 1000;

    puts("\nATUM / FLAME");
    for (size_t size = FLAME_1K; size <= FLAME_2K; size *= 2) {
        if (!flame_logo(image, size))
            return 1;
        for (size_t i = 0; i < size; ++i)
            ram[i] = (uint8_t)~image[i];
        if (flame_verify(ram, image, size))
            return 1;

        const clock_t start = clock();
        for (unsigned i = 0; i < rounds; ++i) {
            flame_write(ram, image, size);
            if (!flame_verify(ram, image, size)) {
                puts("FLAME FAIL | RAM readback");
                return 1;
            }
        }
        const clock_t end = clock();
        printf("%zuK | %zu/%zu bytes | %u rounds | PASS", size / 1024, size, size, rounds);
        if (start != (clock_t)-1 && end != (clock_t)-1 && end >= start)
            printf(" | %.3f ms CPU time", 1000.0 * (end - start) / CLOCKS_PER_SEC);
        putchar('\n');
    }
    puts("FLAME PASS | local RAM transfer\nLeave a sparkle.");
    return 0;
}
