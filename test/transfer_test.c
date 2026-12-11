#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "transfer.h"
int main(void)
{
    volatile uint8_t ram[10];
    const uint8_t data[] = {0, 1, 0x80, 0xff};
    for (size_t i = 0; i < sizeof ram; ++i) ram[i] = 0xa5;
    assert(!atum_receive(ram + 1, 8, 8, data, 1));
    assert(!atum_receive(ram + 1, 8, (size_t)-1, data, 1));
    assert(!atum_receive(ram + 1, 8, 5, data, 4));
    assert(!atum_receive(ram + 1, 8, 0, data, 0));
    assert(!atum_receive(0, 8, 0, data, 4));
    assert(!atum_receive(ram + 1, 8, 0, 0, 4));
    for (size_t i = 0; i < sizeof ram; ++i) assert(ram[i] == 0xa5);
    assert(atum_receive(ram + 1, 8, 4, data, 4));
    assert(atum_receive(ram + 1, 8, 0, data, 4));
    assert(ram[0] == 0xa5 && ram[9] == 0xa5);
    for (size_t i = 0; i < 8; ++i) assert(ram[i+1] == data[i%4]);
    const uint32_t hash = atum_checksum(ram + 1, 8);
    assert(hash == atum_checksum(ram + 1, 8));
    ram[8] ^= 1;
    assert(atum_checksum(ram + 1, 8) != hash);
    assert(atum_receive(ram + 1, 8, 4, data, 4));
    assert(atum_checksum(ram + 1, 8) == hash);
    assert(atum_transfer_test() == 0);
    puts("TRANSFER TEST PASS | bounds, no writes on rejection, readback, corruption, recovery");
    return 0;
}
