#ifndef VM_H
#define VM_H

#include <stddef.h>
#include <stdint.h>

// Stable 16-bit system instruction identifiers. Zero is reserved.
enum : uint16_t
{
    OP_PRINT = 0x0001,
    OP_TICKS = 0x0002,
    OP_KEY_DOWN = 0x0003,
    OP_KEY_UP = 0x0004,
    OP_MOUSE_DOWN = 0x0005,
    OP_MOUSE_X = 0x0006,
    OP_MOUSE_Y = 0x0007,
    OP_VIDEO_WIDTH = 0x0008,
    OP_VIDEO_HEIGHT = 0x0009,
    OP_VIDEO_SIZE = 0x000a,
    OP_VIDEO_BUFFER = 0x000b,
    OP_GFX_CLEAR = 0x000c,
    OP_GFX_RECT = 0x000d,
    OP_RANDOM = 0x000e,
    OP_RANDOM_SEED = 0x000f
};

// The processor owns no program memory or device state.
class VM
{
public:
    VM();
    // The caller retains ownership of the bytecode buffer.
    bool load(const uint8_t* code, size_t size);
    void reset();
    void start();
    void stop();
    bool step();
    bool isRunning() const;

private:
    const uint8_t* code;
    size_t codeSize;
    size_t pc;
    bool running;
};
#endif
