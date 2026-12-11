#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "burner.h"
#include "target/null/burner.h"

static unsigned calls;
static int kernel(void)
{
    ++calls;
    return -7;
}

int main(int argc, char **argv)
{
    assert(argc == 3);
    const char *path = argv[2];
    uint8_t byte = 0x55;

    /* Independent process: read the value written by the previous process. */
    if (!strcmp(argv[1], "read")) {
        assert(atum_null_load(path, &byte) && byte == 0xa7);
        puts("BURNER TEST PASS | persistent byte across processes");
        return 0;
    }
    assert(!strcmp(argv[1], "write"));

    atum_null_radio radio = {0, 0};
    assert(!atum_null_rx(&radio, &byte) && byte == 0x55);
    assert(!atum_null_tx(0, 0) && !atum_null_rx(0, &byte));
    for (unsigned i = 0; i < 256; ++i) {
        assert(atum_null_tx(&radio, (uint8_t)i));
        assert(!atum_null_tx(&radio, (uint8_t)(i ^ 255)));
        assert(!atum_null_rx(&radio, 0));
        assert(atum_null_rx(&radio, &byte) && byte == i);
        assert(!atum_null_rx(&radio, &byte) && byte == i);
    }
    puts("BURNER TEST PASS | all 256 bytes; empty/full; invalid arguments");

    byte = 0x55;
    assert(!atum_null_load(path, &byte) && byte == 0x55);
    assert(!atum_null_store(0, 0) && !atum_null_store("", 0));
    assert(!atum_null_load(0, &byte) && !atum_null_load(path, 0));
    FILE *file = fopen(path, "wb");
    assert(file && fclose(file) == 0);
    assert(!atum_null_load(path, &byte) && byte == 0x55);
    file = fopen(path, "wb");
    assert(file && fputs("XX", file) >= 0 && fclose(file) == 0);
    assert(!atum_null_load(path, &byte) && byte == 0x55);
    for (unsigned i = 0; i < 256; ++i) {
        assert(atum_null_store(path, (uint8_t)i));
        assert(atum_null_load(path, &byte) && byte == i);
    }
    assert(atum_null_store(path, 0xa7));
    puts("BURNER TEST PASS | storage; all bytes; missing/empty/oversized files");

    int result = 42;
    assert(!atum_burner_boot(0, &result) && result == 42 && calls == 0);
    assert(!atum_burner_boot(kernel, 0) && calls == 0);
    assert(atum_burner_boot(kernel, &result) && result == -7 && calls == 1);
    puts("BURNER TEST PASS | kernel called once; return code preserved");
    return 0;
}
