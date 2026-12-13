#ifdef ATUM_BURNER_WINDOWS
#include "target/windows/adapter.h"
using NativeBootloader = WindowsBootloader;
#else
#include "target/posix/bootloader.h"
using NativeBootloader = PosixBootloader;
#endif
#include <cassert>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <vector>

int main(int argc, char** argv)
{
    assert(argc == 4);
    NativeBootloader adapter(argv[2]);
    Bootloader& b = adapter;
    uint8_t byte = 0x55;
    int32_t result = -99;
    assert(b.capacity() == 1024u * 1024u);
    if (!std::strcmp(argv[1], "read")) {
        assert(b.read(0, &byte) && byte == 0xa7);
        assert(b.boot(256, &result) && result == 42);
        std::puts("PASS | persistent byte and independently loaded kernel after process restart");
        return 0;
    }
    assert(!std::strcmp(argv[1], "write"));
    assert(!b.rx(&byte) && byte == 0x55);
    for (unsigned i = 0; i < 256; ++i) {
        assert(b.tx(i) && !b.tx(i) && !b.rx(nullptr));
        assert(b.rx(&byte) && byte == i && !b.rx(&byte));
        assert(b.write(i, i) && b.read(i, &byte) && byte == i);
    }
    assert(!b.write(b.capacity(), 0) && !b.read(b.capacity(), &byte));
    assert(!b.read(0, nullptr));
    assert(b.write(0, 0xa7));
    std::ifstream in(argv[3], std::ios::binary);
    std::vector<uint8_t> image((std::istreambuf_iterator<char>(in)), {});
    assert(image.size() > 20);
    const auto install = [&]() {
        for (uint32_t i = 0; i < image.size(); ++i) assert(b.write(256+i, image[i]));
    };
    install();
    assert(!b.boot(256, nullptr) && !b.boot(b.capacity(), &result) && result == -99);
    assert(image[4] == 3 && image[5] == 0);
    // Every single-bit mutation of header, checksum and payload must fail.
    for (uint32_t offset = 0; offset < image.size(); ++offset) {
        for (unsigned bit = 0; bit < 8; ++bit) {
            assert(b.write(256+offset, image[offset] ^ (1u << bit)));
            assert(!b.boot(256, &result) && result == -99);
            assert(b.write(256+offset, image[offset]));
        }
    }
    // Explicitly refuse a legacy image rather than silently downgrade.
    assert(b.write(260, 1));
    assert(!b.boot(256, &result) && result == -99);
    assert(b.write(260, image[4]));
    assert(b.boot(256, &result) && result == 42);
    std::puts("PASS | TX/RX all bytes, durable storage, bounds, header/CRC rejection, native kernel");
}
