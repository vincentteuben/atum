#ifndef BYTECODE_H
#define BYTECODE_H

#include <stddef.h>
#include <stdint.h>

// Wire strings contain UTF-8 bytes, without embedded NUL terminators.
inline bool valid_utf8(const char* data, size_t size)
{
    for (size_t i = 0; i < size;)
    {
        uint32_t c = uint8_t(data[i++]);
        if (c == 0)
            return false;
        if (c < 0x80)
            continue;
        unsigned n;
        uint32_t minimum;
        if (c >= 0xc2 && c <= 0xdf)
        {
            n = 1;
            minimum = 0x80;
            c &= 0x1f;
        }
        else if (c >= 0xe0 && c <= 0xef)
        {
            n = 2;
            minimum = 0x800;
            c &= 0x0f;
        }
        else if (c >= 0xf0 && c <= 0xf4)
        {
            n = 3;
            minimum = 0x10000;
            c &= 7;
        }
        else
            return false;
        if (n > size - i)
            return false;
        while (n--)
        {
            uint8_t b = uint8_t(data[i++]);
            if ((b & 0xc0) != 0x80)
                return false;
            c = (c << 6) | (b & 0x3f);
        }
        // Reject overlong sequences, surrogates and out-of-range code points.
        if (c < minimum || c > 0x10ffff || (c >= 0xd800 && c <= 0xdfff))
            return false;
    }
    return true;
}
#endif
