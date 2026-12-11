#include "Bootloader.h"

extern "C" {
__attribute__((import_module("atum"), import_name("capacity"))) uint32_t host_capacity();
__attribute__((import_module("atum"), import_name("read"))) int32_t host_read(uint32_t address);
__attribute__((import_module("atum"), import_name("write"))) int32_t host_write(uint32_t address, uint32_t byte);
__attribute__((import_module("atum"), import_name("execute"))) int32_t host_execute(const uint8_t* payload, uint32_t size, int32_t* result);
}

namespace {
constexpr uint32_t limit = 1024u * 1024u;
constexpr uint32_t header_size = 20;
uint8_t payload[limit];
uint8_t pending;
bool full;

uint32_t le(const uint8_t* p, unsigned n)
{
    uint32_t result = 0;
    for (unsigned i = 0; i < n; ++i) result |= uint32_t(p[i]) << (8 * i);
    return result;
}
uint32_t crc32(const uint8_t* data, uint32_t size)
{
    uint32_t crc = 0xffffffffu;
    for (uint32_t i = 0; i < size; ++i) {
        crc ^= data[i];
        for (unsigned j = 0; j < 8; ++j)
            crc = (crc >> 1) ^ ((crc & 1u) ? 0xedb88320u : 0u);
    }
    return ~crc;
}

class WasmBootloader final : public Bootloader
{
public:
    bool tx(uint8_t byte) override {
        if (full) return false;
        pending = byte; full = true; return true;
    }
    bool rx(uint8_t* byte) override {
        if (!byte || !full) return false;
        *byte = pending; full = false; return true;
    }
    uint32_t capacity() const override {
        const auto cap = host_capacity();
        return cap <= limit ? cap : 0;
    }
    bool write(uint32_t address, uint8_t byte) override {
        return address < capacity() && host_write(address, byte) == 1;
    }
    bool read(uint32_t address, uint8_t* byte) override {
        if (!byte || address >= capacity()) return false;
        const int32_t value = host_read(address);
        if (value < 0 || value > 255) return false;
        *byte = static_cast<uint8_t>(value);
        return true;
    }
    bool boot(uint32_t address, int32_t* result) override {
        const auto cap = capacity();
        if (!result || address > cap || cap-address < header_size) return false;
        uint8_t h[header_size];
        for (uint32_t i = 0; i < header_size; ++i)
            if (!read(address+i, h+i)) return false;
        if (h[0]!='B' || h[1]!='O' || h[2]!='O' || h[3]!='T' ||
            le(h+4,2)!=1 || le(h+6,2)!=4 || le(h+12,4)!=0) return false;
        const auto size = le(h+8,4);
        if (!size || size > cap-address-header_size) return false;
        for (uint32_t i = 0; i < size; ++i)
            if (!read(address+header_size+i, payload+i)) return false;
        if (crc32(payload,size)!=le(h+16,4)) return false;
        int32_t code = 0;
        if (host_execute(payload,size,&code)!=1) return false;
        *result = code;
        return true;
    }
};
}
void operator delete(void*) noexcept {}
void operator delete(void*, __SIZE_TYPE__) noexcept {}
extern "C" {
int32_t burner_tx(uint32_t byte) { WasmBootloader b; return byte <= 255 && b.tx(byte); }
int32_t burner_rx() { WasmBootloader b; uint8_t v; return b.rx(&v) ? v : -1; }
uint32_t burner_capacity() { WasmBootloader b; return b.capacity(); }
int32_t burner_write(uint32_t address,uint32_t byte) { WasmBootloader b; return byte<=255 && b.write(address,byte); }
int32_t burner_read(uint32_t address) { WasmBootloader b; uint8_t v; return b.read(address,&v)?v:-1; }
static int32_t result;
int32_t burner_boot(uint32_t address) { WasmBootloader b; return b.boot(address,&result); }
int32_t burner_result() { return result; }
}
