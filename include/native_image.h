#pragma once
#include <stdint.h>

namespace atum {
// Native BOOT v3/v4 retain the 20-byte layout. The checksum covers bytes
// 0..15 (magic, version, machine, length, entry), followed by the payload.
inline uint32_t crc32_update(uint32_t crc, const uint8_t* data, uint32_t size)
{
    for (uint32_t i = 0; i < size; ++i) {
        crc ^= data[i];
        for (unsigned j = 0; j < 8; ++j)
            crc = (crc >> 1) ^ ((crc & 1u) ? 0xedb88320u : 0u);
    }
    return crc;
}

inline uint32_t native_image_crc(const uint8_t* header, const uint8_t* payload, uint32_t size)
{
    return ~crc32_update(crc32_update(0xffffffffu, header, 16), payload, size);
}
}
