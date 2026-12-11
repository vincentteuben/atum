#if defined(ATUM_BURNER_NULL) || defined(ATUM_BURNER_UBUNTU) || defined(ATUM_BURNER_WINDOWS)
#ifdef ATUM_BURNER_WINDOWS
#include "target/windows/bootloader.h"
using NativeBootloader = WindowsBootloader;
#else
#include "target/posix/bootloader.h"
using NativeBootloader = PosixBootloader;
#endif
#include <cstdio>

extern "C" int atum_native_burner_run(const char* path, const char* image)
{
    NativeBootloader adapter(path);
    Bootloader& loader = adapter;
    uint8_t byte = 0;
    int32_t result = -1;
    constexpr uint32_t address = 256;
    std::puts("\nATUM / BURNER");
    if (!loader.tx(0x37) || !loader.rx(&byte) || byte != 0x37) return 1;
    std::puts("[PASS] TX / RX | loopback 0x37");
    if (!loader.write(0, 0x13) || !loader.read(0, &byte) || byte != 0x13) return 1;
    std::puts("[PASS] STORAGE | durable byte");
    FILE* file = std::fopen(image, "rb");
    if (!file) return 1;
    uint32_t offset = address;
    int value;
    bool ok = true;
    while ((value = std::fgetc(file)) != EOF) {
        if (!loader.write(offset++, static_cast<uint8_t>(value))) { ok = false; break; }
    }
    if (std::ferror(file)) ok = false;
    if (std::fclose(file)) ok = false;
    if (!ok || !loader.boot(address, &result) || result != 42) return 1;
    std::puts("[PASS] BOOT | independent native kernel returned 42");
    std::puts("BURNER PASS\nLeave a sparkle.");
    return 0;
}
#endif
