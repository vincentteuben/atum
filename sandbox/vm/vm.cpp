#include "vm.h"

#include <stdio.h>
#include <string.h>

static VM default_vm;

VM& VM::instance() {
    return default_vm;
}

const char* VM::time_get() const {
    return clock_time;
}

bool VM::time_set(const char* value) {
    if (strlen(value) != 5 || value[2] != ':') return false;
    for (unsigned i = 0; i < 5; ++i)
        if (i != 2 && (value[i] < '0' || value[i] > '9')) return false;
    unsigned hour = (value[0] - '0') * 10 + value[1] - '0';
    unsigned minute = (value[3] - '0') * 10 + value[4] - '0';
    if (hour > 23 || minute > 59) return false;
    memcpy(clock_time, value, sizeof clock_time);
    return true;
}

void VM::print(const char* value) {
    puts(value);
}

// Native C API uses the same VM instance as the CLI.
extern "C" void print(const char* text) {
    VM::instance().print(text);
}

extern "C" const char* time_get(void) {
    return VM::instance().time_get();
}

extern "C" bool time_set(const char* value) {
    return VM::instance().time_set(value);
}

static bool fail(const char* message) {
    fprintf(stderr, "VM: %s\n", message);
    return false;
}

bool VM::valid_utf8(const char* data, size_t size) {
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

uint16_t VM::read_u16(const uint8_t* code, size_t& pc) {
    uint16_t value = static_cast<uint16_t>(code[pc] | (code[pc + 1] << 8));
    pc += 2;
    return value;
}

bool VM::read_string(const uint8_t* code, size_t code_size, size_t& pc) {
    if (code_size - pc < 2) return fail("truncated string length");
    uint16_t n = read_u16(code, pc);
    if (code_size - pc < n) return fail("truncated string");
    memcpy(text, code + pc, n);
    if (!valid_utf8(text, n)) return fail("invalid UTF-8 string");
    text[n] = '\0';
    pc += n;
    return true;
}

// Runtime knows bytecode only. Strings on the wire are length-prefixed.
bool VM::execute(const uint8_t* code, size_t code_size) {
    if (!code && code_size) return fail("null bytecode buffer");
    size_t pc = 0;
    while (pc < code_size) {
        if (code_size - pc < 2) return fail("truncated opcode");
        switch (read_u16(code, pc)) {
        case OP_PRINT:
            if (!read_string(code, code_size, pc)) return false;
            print(text);
            break;
        case OP_TIME_GET:
            print(time_get());
            break;
        case OP_TIME_SET:
            if (!read_string(code, code_size, pc)) return false;
            if (!time_set(text)) return fail("invalid time; expected HH:MM (00:00-23:59)");
            break;
        default:
            return fail("unknown or reserved opcode");
        }
    }
    return true;
}
