#ifndef BYTECODE_H
#define BYTECODE_H

#include <stddef.h>
#include <stdint.h>

namespace bytecode {

constexpr size_t MAX_STRING = UINT16_MAX;

inline bool valid_utf8(const char* data, size_t size) {
    for (size_t i = 0; i < size;) {
        uint32_t c = static_cast<uint8_t>(data[i++]);
        if (c == 0) return false;
        if (c < 0x80) continue;
        unsigned n;
        uint32_t minimum;
        if (c >= 0xC2 && c <= 0xDF) { n = 1; minimum = 0x80; c &= 0x1F; }
        else if (c >= 0xE0 && c <= 0xEF) { n = 2; minimum = 0x800; c &= 0x0F; }
        else if (c >= 0xF0 && c <= 0xF4) { n = 3; minimum = 0x10000; c &= 0x07; }
        else return false;
        if (n > size - i) return false;
        while (n--) {
            uint8_t b = static_cast<uint8_t>(data[i++]);
            if ((b & 0xC0) != 0x80) return false;
            c = (c << 6) | (b & 0x3F);
        }
        if (c < minimum || c > 0x10FFFF || (c >= 0xD800 && c <= 0xDFFF)) return false;
    }
    return true;
}

} // namespace bytecode

#endif // BYTECODE_H
