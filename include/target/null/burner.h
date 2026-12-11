#ifndef ATUM_NULL_BURNER_H
#define ATUM_NULL_BURNER_H
#include <stdint.h>

/* NULL has one byte of loopback capacity. No hardware, no network. */
typedef struct {
    uint8_t byte;
    int full;
} atum_null_radio;

int atum_null_tx(atum_null_radio *radio, uint8_t byte);
int atum_null_rx(atum_null_radio *radio, uint8_t *byte);

/* One persistent byte, represented by an exactly one-byte host file. */
int atum_null_store(const char *path, uint8_t byte);
int atum_null_load(const char *path, uint8_t *byte);

int atum_null_burner_run(const char *path);

#endif
