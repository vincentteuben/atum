#ifndef FLAME_H
#define FLAME_H
#include <stddef.h>
#include <stdint.h>

#define FLAME_1K 1024u
#define FLAME_2K 2048u

/* 128 pixels wide; 64 or 128 rows, MSB first. */
int flame_logo(uint8_t *image, size_t size);
void flame_write(volatile uint8_t *ram, const uint8_t *image, size_t size);
int flame_verify(const volatile uint8_t *ram, const uint8_t *image, size_t size);
int flame_run(void);
#endif
