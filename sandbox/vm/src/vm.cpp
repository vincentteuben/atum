#include "vm.h"
#include "native_interface.h"
#include "bytecode.h"

#include <stdio.h>
#include <string.h>

// Native system services are independent of the processor lifecycle.
static char clock_time[6] = "00:00";

const char* time_get(void) {
    return clock_time;
}

bool time_set(const char* value) {
    if (!value || strlen(value) != 5 || value[2] != ':') return false;
    for (unsigned i = 0; i < 5; ++i)
        if (i != 2 && (value[i] < '0' || value[i] > '9')) return false;
    unsigned hour = (value[0] - '0') * 10 + value[1] - '0';
    unsigned minute = (value[3] - '0') * 10 + value[4] - '0';
    if (hour > 23 || minute > 59) return false;
    memcpy(clock_time, value, sizeof clock_time);
    return true;
}

void print(const char* value) {
    puts(value);
}

static bool fail(const char* message) {
    fprintf(stderr, "VM: %s\n", message);
    return false;
}

static uint16_t read_u16(const uint8_t* code, size_t& pc) {
    uint16_t value = static_cast<uint16_t>(code[pc] | (code[pc + 1] << 8));
    pc += 2;
    return value;
}

static bool read_string(const uint8_t* code, size_t code_size, size_t& pc, char* text) {
    if (code_size - pc < 2) return fail("truncated string length");
    uint16_t n = read_u16(code, pc);
    if (code_size - pc < n) return fail("truncated string");
    memcpy(text, code + pc, n);
    if (!bytecode::valid_utf8(text, n)) return fail("invalid UTF-8 string");
    text[n] = '\0';
    pc += n;
    return true;
}

VM::VM() : code(nullptr), codeSize(0), pc(0), running(false) {}

// Borrow the program buffer; the caller owns its storage.
bool VM::load(const uint8_t* code, size_t size) {
    reset();
    this->code = code;
    codeSize = code ? size : 0;
    if (!code && size) return fail("null bytecode buffer");
    return true;
}

void VM::reset() {
    pc = 0;
    running = false;
}

void VM::start() {
    running = pc < codeSize;
}

void VM::stop() {
    running = false;
}

bool VM::isRunning() const {
    return running;
}

// Execute exactly one opcode. EOF is normal; faults stop the processor.
// A successful final instruction returns true and clears running.
bool VM::step() {
    if (!running) return false;
    if (codeSize - pc < 2) {
        stop();
        return fail("truncated opcode");
    }

    size_t next = pc;
    // Shared scratch buffer for the single-threaded interpreter.
    static char text[bytecode::MAX_STRING + 1];
    switch (read_u16(code, next)) {
    case OP_PRINT:
        if (!read_string(code, codeSize, next, text)) {
            stop();
            return false;
        }
        print(text);
        break;
    case OP_TIME_GET:
        print(time_get());
        break;
    case OP_TIME_SET:
        if (!read_string(code, codeSize, next, text)) {
            stop();
            return false;
        }
        if (!time_set(text)) {
            stop();
            return fail("invalid time; expected HH:MM (00:00-23:59)");
        }
        break;
    default:
        stop();
        return fail("unknown or reserved opcode");
    }

    pc = next;
    if (pc == codeSize) stop();
    return true;
}
