#include <stdio.h>
#include <time.h>
#include "transfer.h"

int atum_transfer_test(void)
{
    static volatile uint8_t ram[ATUM_TRANSFER_SIZE + 2];
    uint8_t chunk[ATUM_CHUNK_SIZE];
    uint32_t seed = 0x1337u;
    for (size_t i = 0; i < sizeof ram; ++i) ram[i] = 0xa5;
    const clock_t start = clock();
    for (size_t offset = 0; offset < ATUM_TRANSFER_SIZE; offset += sizeof chunk) {
        for (size_t i = 0; i < sizeof chunk; ++i) {
            seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
            chunk[i] = (uint8_t)seed;
        }
        if (!atum_receive(ram + 1, ATUM_TRANSFER_SIZE, offset, chunk, sizeof chunk))
            goto fail;
    }
    /* Independent, pinned FNV-1a of the complete reference stream. */
    if (atum_checksum(ram + 1, ATUM_TRANSFER_SIZE) != 0x18465aa7u ||
        ram[0] != 0xa5 || ram[ATUM_TRANSFER_SIZE + 1] != 0xa5) goto fail;
    const clock_t end = clock();
    printf("FLAME PASS | 524288 bytes | 128 x 4096 | FNV32 18465aa7 | local RAM");
    if (start != (clock_t)-1 && end != (clock_t)-1 && end >= start)
        printf(" | %.3f ms CPU time", 1000.0 * (end - start) / CLOCKS_PER_SEC);
    puts("\nLeave a sparkle.");
    return 0;
fail:
    puts("FLAME FAIL | capacity/readback");
    return 1;
}
