#ifdef ATUM_BURNER_NULL
#include <stdio.h>
#include "target/null/burner.h"

int atum_null_tx(atum_null_radio *radio, uint8_t byte)
{
    if (!radio || radio->full) return 0;
    radio->byte = byte;
    radio->full = 1;
    return 1;
}

int atum_null_rx(atum_null_radio *radio, uint8_t *byte)
{
    if (!radio || !byte || !radio->full) return 0;
    *byte = radio->byte;
    radio->full = 0;
    return 1;
}

int atum_null_store(const char *path, uint8_t byte)
{
    if (!path || !*path) return 0;
    FILE *file = fopen(path, "wb");
    if (!file) return 0;
    const int written = fputc(byte, file) != EOF;
    const int closed = fclose(file) == 0;
    return written && closed;
}

int atum_null_load(const char *path, uint8_t *byte)
{
    if (!path || !*path || !byte) return 0;
    FILE *file = fopen(path, "rb");
    if (!file) return 0;
    const int value = fgetc(file);
    const int extra = fgetc(file);
    const int error = ferror(file);
    const int closed = fclose(file) == 0;
    if (value == EOF || extra != EOF || error || !closed) return 0;
    *byte = (uint8_t)value;
    return 1;
}
#endif
