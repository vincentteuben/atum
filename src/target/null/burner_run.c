#ifdef ATUM_BURNER_NULL
#include <stdio.h>
#include "burner.h"
#include "target/null/burner.h"

int null_kernel(void);

int atum_null_burner_run(const char *path)
{
    atum_null_radio radio = {0, 0};
    uint8_t byte = 0;
    int result = -1;

    puts("\nATUM / BURNER / NULL");

    /* TX -> RX: prove both directions of the local test adapter. */
    if (!atum_null_tx(&radio, 0x37) || !atum_null_rx(&radio, &byte) ||
        byte != 0x37) goto fail;
    puts("[PASS] TX / RX | loopback 0x37");

    /* Close the file after the write; reopen it for the read. */
    if (!atum_null_store(path, 0x13)) goto fail;
    byte = 0;
    if (!atum_null_load(path, &byte) || byte != 0x13) goto fail;
    puts("[PASS] STORAGE | 0x13 | write / close / reopen / read");

    /* All required conditions passed. Hand control to the test kernel. */
    puts("BOOT | entering linked kernel");
    if (!atum_burner_boot(null_kernel, &result) || result != 0) goto fail;
    puts("[PASS] BOOT | kernel returned 0");
    puts("BURNER PASS | NULL\nLeave a sparkle.");
    return 0;
fail:
    puts("BURNER FAIL | NULL");
    return 1;
}
#endif
