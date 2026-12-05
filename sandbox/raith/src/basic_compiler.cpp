#include "basic_compiler.h"
#include "bytecode.h"
#include "vm.h"
#include "native_interface.h"
#include <stdio.h>
#include <string.h>

// Bounded bytecode emitter. Overflow latches ok=false.
struct Writer
{
    uint8_t* data;
    size_t cap, pos = 0;
    bool ok = true;

    void u8(uint8_t v)
    {
        if (pos == cap)
            ok = false;
        else
            data[pos++] = v;
    }

    void u16(uint16_t v)
    {
        u8(v);
        u8(v >> 8);
    }

    void u32(uint32_t v)
    {
        u16(v);
        u16(v >> 16);
    }
};

static char upper(char c)
{
    return c >= 'a' && c <= 'z' ? char(c - 32) : c;
}

static bool ident(char c)
{
    c = upper(c);
    return (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
}

// Parse one source line at a time; BASIC keywords are case-insensitive.
struct Parser
{
    const char* p;
    const char* end;
    Writer& w;

    void space()
    {
        while (p != end && (*p == ' ' || *p == '\t' || *p == '\r'))
            ++p;
    }

    bool take(char c)
    {
        space();
        if (p == end || *p != c)
            return false;
        ++p;
        return true;
    }

    bool word(const char* s)
    {
        space();
        const char* q = p;
        while (*s && q != end && upper(*q) == *s)
        {
            ++q;
            ++s;
        }
        if (*s || (q != end && ident(*q)))
            return false;
        p = q;
        return true;
    }

    // Operands are unsigned literals, named constants, or A..Z registers.
    bool operand(bool key = false)
    {
        space();
        if (p == end)
            return false;
        if (*p >= '0' && *p <= '9')
        {
            unsigned base = 10;
            uint32_t n = 0;
            unsigned digits = 0;
            if (end - p >= 2 && p[0] == '0' && upper(p[1]) == 'X')
            {
                p += 2;
                base = 16;
            }
            while (p != end)
            {
                char c = upper(*p);
                unsigned d = c >= '0' && c <= '9'   ? unsigned(c - '0')
                             : c >= 'A' && c <= 'F' ? unsigned(c - 'A' + 10)
                                                    : 99;
                if (d >= base)
                    break;
                if (n > (UINT32_MAX - d) / base)
                    return false;
                n = n * base + d;
                ++p;
                ++digits;
            }
            if (!digits || (p != end && ident(*p)))
                return false;
            w.u8(0);
            w.u32(n);
            return w.ok;
        }

        struct Constant
        {
            const char* name;
            uint32_t value;
        };

        static const Constant constants[] = {{"BLACK", COLOR_BLACK},
                                             {"WHITE", COLOR_WHITE},
                                             {"GRAY", COLOR_GRAY},
                                             {"LIGHTGRAY", COLOR_LIGHTGRAY},
                                             {"DARKGRAY", COLOR_DARKGRAY},
                                             {"RED", COLOR_RED},
                                             {"GREEN", COLOR_GREEN},
                                             {"BLUE", COLOR_BLUE},
                                             {"YELLOW", COLOR_YELLOW},
                                             {"CYAN", COLOR_CYAN},
                                             {"MAGENTA", COLOR_MAGENTA},
                                             {"ORANGE", COLOR_ORANGE},
                                             {"PURPLE", COLOR_PURPLE},
                                             {"BROWN", COLOR_BROWN},
                                             {"PINK", COLOR_PINK},
                                             {"KEY_LEFT", KEY_LEFT},
                                             {"KEY_RIGHT", KEY_RIGHT},
                                             {"KEY_UP", KEY_UP},
                                             {"KEY_DOWN", KEY_DOWN},
                                             {"KEY_A", KEY_A},
                                             {"KEY_B", KEY_B},
                                             {"KEY_SELECT", KEY_SELECT},
                                             {"KEY_START", KEY_START}};
        // Short button names apply only in the keyboard argument context.
        static const Constant aliases[] = {
            {"LEFT", KEY_LEFT}, {"RIGHT", KEY_RIGHT}, {"UP", KEY_UP},         {"DOWN", KEY_DOWN},
            {"A", KEY_A},       {"B", KEY_B},         {"SELECT", KEY_SELECT}, {"START", KEY_START}};
        if (key)
            for (auto c : aliases)
                if (word(c.name))
                {
                    w.u8(0);
                    w.u32(c.value);
                    return w.ok;
                }
        for (auto c : constants)
            if (word(c.name))
            {
                w.u8(0);
                w.u32(c.value);
                return w.ok;
            }
        if (p != end && upper(*p) >= 'A' && upper(*p) <= 'Z' && (p + 1 == end || !ident(p[1])))
        {
            w.u8(1);
            w.u8(upper(*p++) - 'A');
            return w.ok;
        }
        return false;
    }

    // Emit a system query with a register or console destination.
    bool query(uint8_t dest)
    {
        const char* start = p;
        uint16_t op = 0;
        if (word("TICKS"))
            op = OP_TICKS;
        else if (word("KEY"))
        {
            if (word("DOWN"))
                op = OP_KEY_DOWN;
            else if (word("UP"))
                op = OP_KEY_UP;
        }
        else if (word("MOUSE"))
        {
            if (word("DOWN"))
                op = OP_MOUSE_DOWN;
            else if (word("X"))
                op = OP_MOUSE_X;
            else if (word("Y"))
                op = OP_MOUSE_Y;
        }
        else if (word("VIDEO"))
        {
            if (word("WIDTH"))
                op = OP_VIDEO_WIDTH;
            else if (word("HEIGHT"))
                op = OP_VIDEO_HEIGHT;
            else if (word("SIZE"))
                op = OP_VIDEO_SIZE;
            else if (word("BUFFER"))
                op = OP_VIDEO_BUFFER;
        }
        else if (word("RANDOM"))
            op = OP_RANDOM;
        if (!op || !take('('))
        {
            p = start;
            return false;
        }
        w.u16(op);
        w.u8(dest);
        if ((op == OP_KEY_DOWN || op == OP_KEY_UP) && !operand(true))
            return false;
        return take(')') && w.ok;
    }

    bool line()
    {
        // Optional line numbers are ignored; execution follows file order.
        space();
        while (p != end && *p >= '0' && *p <= '9')
            ++p;
        space();
        if (p == end)
            return true;
        if (word("PRINT"))
        {
            if (take('"'))
            {
                // Reserve the string length, then backpatch it after parsing.
                w.u16(OP_PRINT);
                w.u8(0);
                size_t length = w.pos;
                w.u16(0);
                size_t n = 0;
                bool closed = false;
                while (p != end)
                {
                    char c = *p++;
                    if (c == '"')
                    {
                        if (p == end || *p != '"')
                        {
                            closed = true;
                            break;
                        }
                        ++p;
                    }
                    if (!c || n == 65535)
                        return false;
                    w.u8(uint8_t(c));
                    ++n;
                }
                if (!closed || !w.ok ||
                    !valid_utf8(reinterpret_cast<const char*>(w.data + length + 2), n))
                    return false;
                w.data[length] = uint8_t(n);
                w.data[length + 1] = uint8_t(n >> 8);
            }
            else
            {
                // Prefer a system query; fall back to printing a numeric operand.
                size_t old = w.pos;
                const char* saved = p;
                if (!query(255))
                {
                    if (w.pos != old || !w.ok)
                        return false;
                    p = saved;
                    w.u16(OP_PRINT);
                    w.u8(1);
                    if (!operand())
                        return false;
                }
            }
        }
        else if (word("GFX"))
        {
            if (word("CLEAR"))
            {
                w.u16(OP_GFX_CLEAR);
                if (!operand())
                    return false;
            }
            else if (word("RECT"))
            {
                w.u16(OP_GFX_RECT);
                for (unsigned i = 0; i < 5; ++i)
                    if ((i && !take(',')) || !operand())
                        return false;
            }
            else
                return false;
        }
        else
        {
            const char* saved = p;
            if (word("RANDOM") && word("SEED"))
            {
                w.u16(OP_RANDOM_SEED);
                if (!operand())
                    return false;
            }
            else
            {
                p = saved;
                space();
                const char* q = p;
                if (p != end && upper(*p) >= 'A' && upper(*p) <= 'Z')
                {
                    uint8_t dest = upper(*p++) - 'A';
                    if (take('='))
                    {
                        if (!query(dest))
                            return false;
                    }
                    else
                    {
                        p = q;
                        if (!query(255))
                            return false;
                    }
                }
                else
                    return false;
            }
        }
        space();
        return p == end && w.ok;
    }
};

bool BasicCompiler::compile(const uint8_t* input, size_t size, uint8_t* output, size_t capacity,
                            size_t& output_size)
{
    output_size = 0;
    if ((!input && size) || (!output && capacity))
        return false;
    Writer w{output, capacity};
    size_t pos = 0;
    unsigned line = 1;
    // Accept an optional UTF-8 BOM at the beginning of the file.
    if (size >= 3 && input[0] == 0xef && input[1] == 0xbb && input[2] == 0xbf)
        pos = 3;
    while (pos < size)
    {
        size_t end = pos;
        while (end < size && input[end] != '\n')
            ++end;
        Parser p{reinterpret_cast<const char*>(input + pos),
                 reinterpret_cast<const char*>(input + end), w};
        if (!p.line())
        {
            fprintf(stderr, "Invalid BASIC on line %u\n", line);
            return false;
        }
        pos = end < size ? end + 1 : end;
        ++line;
    }
    output_size = w.pos;
    return true;
}
