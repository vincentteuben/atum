#include <stdio.h>
#include <string.h>
#include "transfer.h"
#include "flame_image.h"

#define SIDE 512u
#define IMAGE_HASH 0xc956eba4u

/* A 24-bit top-down BMP: 54-byte header, BGR pixels, no row padding at 512 px. */
static const uint8_t bmp_header[54] = {
    0x42,0x4d,0x36,0x00,0x0c,0x00, 0,0,0,0, 54,0,0,0,
    40,0,0,0, 0,2,0,0, 0,0xfe,0xff,0xff,
    1,0,24,0, 0,0,0,0, 0,0,0x0c,0,
    0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0
};

int flame_image(const char *source, const char *output)
{
    static volatile uint8_t ram[ATUM_TRANSFER_SIZE + 2];
    uint8_t chunk[ATUM_CHUNK_SIZE];
    FILE *in = fopen(source, "rb");
    if (!in) { perror(source); return 1; }
    for (size_t i = 0; i < sizeof ram; ++i) ram[i] = 0xa5;
    for (size_t offset = 0; offset < ATUM_TRANSFER_SIZE; offset += sizeof chunk) {
        if (fread(chunk, 1, sizeof chunk, in) != sizeof chunk ||
            !atum_receive(ram + 1, ATUM_TRANSFER_SIZE, offset, chunk, sizeof chunk)) {
            fclose(in);
            puts("FLAME IMAGE FAIL | input/readback");
            return 1;
        }
    }
    const int extra = fgetc(in);
    const int error = ferror(in);
    fclose(in);
    if (extra != EOF || error || ram[0] != 0xa5 ||
        ram[ATUM_TRANSFER_SIZE + 1] != 0xa5 ||
        atum_checksum(ram + 1, ATUM_TRANSFER_SIZE) != IMAGE_HASH) {
        puts("FLAME IMAGE FAIL | size/checksum/guards");
        return 1;
    }

    /* The only pixels presented are those read from verified RAM. */
    FILE *out = fopen(output, "wb");
    if (!out) { perror(output); return 1; }
    const size_t len = strlen(output);
    const int bmp = len >= 4 && strcmp(output + len - 4, ".bmp") == 0;
    int ok = bmp ? fwrite(bmp_header, 1, sizeof bmp_header, out) == sizeof bmp_header
                 : fprintf(out, "P6\n%u %u\n255\n", SIDE, SIDE) > 0;
    for (size_t i = 0; ok && i < ATUM_TRANSFER_SIZE; i += 2) {
        const unsigned p = ram[1+i] | ((unsigned)ram[2+i] << 8);
        const unsigned r = (p >> 11) & 31, g = (p >> 5) & 63, b = p & 31;
        uint8_t rgb[3] = { (r << 3) | (r >> 2),
                                 (g << 2) | (g >> 4), (b << 3) | (b >> 2) };
        if (bmp) {
            const uint8_t red = rgb[0];
            rgb[0] = rgb[2];
            rgb[2] = red;
        }
        ok = fwrite(rgb, 1, sizeof rgb, out) == sizeof rgb;
    }
    if (fclose(out) != 0) ok = 0;
    if (!ok) { remove(output); puts("FLAME IMAGE FAIL | output"); return 1; }
    printf("FLAME IMAGE PASS | 512 x 512 RGB565 | 524288 bytes | FNV32 %08x\n", (unsigned)IMAGE_HASH);
    return 0;
}
