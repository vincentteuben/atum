#include "vm.h"
#include "bytecode.h"
#include "native_interface.h"
#include <stdio.h>
#include <string.h>

// One virtual computer, with shared BASIC registers and native devices.
static uint32_t vars[26];
static char text[65536];

static void number(uint32_t value)
{
    char s[16];
    snprintf(s, sizeof s, "%lu", (unsigned long)value);
    msg(s);
}

// Bounds-checked little-endian decoder. A failed read latches the error flag.
struct Reader
{
    const uint8_t* data;
    size_t size, pos;
    bool ok = true;

    uint8_t u8()
    {
        if (pos == size)
        {
            ok = false;
            return 0;
        }
        return data[pos++];
    }

    uint16_t u16()
    {
        uint16_t a = u8();
        return a | (uint16_t(u8()) << 8);
    }

    uint32_t u32()
    {
        uint32_t a = u16();
        return a | (uint32_t(u16()) << 16);
    }

    // Operand tag: 0 = immediate u32; 1 = BASIC register A..Z.
    uint32_t operand()
    {
        uint8_t tag = u8();
        if (tag == 0)
            return u32();
        if (tag == 1)
        {
            uint8_t i = u8();
            if (i < 26)
                return vars[i];
        }
        ok = false;
        return 0;
    }
};

VM::VM() : code(nullptr), codeSize(0), pc(0), running(false)
{
}

bool VM::load(const uint8_t* data, size_t size)
{
    code = data;
    codeSize = data ? size : 0;
    reset();
    return data || !size;
}

// Reset the processor and shared BASIC registers, not the native devices.
void VM::reset()
{
    pc = 0;
    running = false;
    memset(vars, 0, sizeof vars);
}

void VM::start()
{
    running = pc < codeSize;
}

void VM::stop()
{
    running = false;
}

bool VM::isRunning() const
{
    return running;
}

bool VM::step()
{
    if (!running)
        return false;
    // Decode using a temporary cursor; commit the PC only after success.
    Reader r{code, codeSize, pc};
    uint16_t op = r.u16();
    uint32_t result = 0, a[5] = {};
    uint8_t dest = 255;
    // Query destinations 0..25 select A..Z; 255 prints the result.
    bool query = op >= OP_TICKS && op <= OP_VIDEO_BUFFER;
    query = query || op == OP_RANDOM;
    if (query)
    {
        dest = r.u8();
        if (dest >= 26 && dest != 255)
            r.ok = false;
    }
    // Decode the instruction arguments before dispatching to a native service.
    unsigned count =
        op == OP_KEY_DOWN || op == OP_KEY_UP || op == OP_GFX_CLEAR || op == OP_RANDOM_SEED ? 1
        : op == OP_GFX_RECT                                                                ? 5
                                                                                           : 0;
    for (unsigned i = 0; i < count; ++i)
        a[i] = r.operand();
    if (op == OP_KEY_DOWN || op == OP_KEY_UP)
        r.ok = r.ok && a[0] <= 255;
    if (op == OP_GFX_RECT)
        for (unsigned i = 0; i < 4; ++i)
            r.ok = r.ok && a[i] <= 65535;
    // PRINT accepts either a length-prefixed UTF-8 string or a numeric operand.
    if (op == OP_PRINT)
    {
        uint8_t tag = r.u8();
        if (tag == 0)
        {
            uint16_t n = r.u16();
            if (r.ok && n <= r.size - r.pos &&
                valid_utf8(reinterpret_cast<const char*>(r.data + r.pos), n))
            {
                memcpy(text, r.data + r.pos, n);
                text[n] = 0;
                r.pos += n;
            }
            else
                r.ok = false;
        }
        else if (tag == 1)
            result = r.operand();
        else
            r.ok = false;
        if (r.ok)
        {
            if (tag == 0)
                msg(text);
            else
                number(result);
        }
    }
    else if (r.ok)
    {
        switch (op)
        {
            case OP_TICKS:
                result = ticks();
                break;
            case OP_KEY_DOWN:
                result = key_is_down(uint8_t(a[0]));
                break;
            case OP_KEY_UP:
                result = key_is_up(uint8_t(a[0]));
                break;
            case OP_MOUSE_DOWN:
                result = mouse_is_down();
                break;
            case OP_MOUSE_X:
                result = mouse_get_x();
                break;
            case OP_MOUSE_Y:
                result = mouse_get_y();
                break;
            case OP_VIDEO_WIDTH:
                result = video_res_width();
                break;
            case OP_VIDEO_HEIGHT:
                result = video_res_height();
                break;
            case OP_VIDEO_SIZE:
                result = video_fb_size();
                break;
            // Portable bytecode sees a handle, never the host memory address.
            case OP_VIDEO_BUFFER:
                result = video_fb_ptr() ? 1 : 0;
                break;
            case OP_GFX_CLEAR:
                gfx_clear(a[0]);
                break;
            case OP_GFX_RECT:
                gfx_draw_square(uint16_t(a[0]), uint16_t(a[1]), uint16_t(a[2]), uint16_t(a[3]),
                                a[4]);
                break;
            case OP_RANDOM:
                result = fast_rand16();
                break;
            case OP_RANDOM_SEED:
                fast_srand(a[0]);
                break;
            default:
                r.ok = false;
                break;
        }
        if (r.ok && query)
        {
            if (dest == 255)
                number(result);
            else
                vars[dest] = result;
        }
    }
    if (!r.ok)
    {
        stop();
        fprintf(stderr, "Invalid opcode or argument at byte %zu\n", pc);
        return false;
    }
    pc = r.pos;
    if (pc == codeSize)
        stop();
    return true;
}
