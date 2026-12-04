#include "vm.h"

#include <stdio.h>
#include <stdint.h>
#include <string.h>

constexpr uint16_t OP_PRINT = 0x0001;
constexpr uint16_t OP_TIME_GET = 0x0002;
constexpr uint16_t OP_TIME_SET = 0x0003;
constexpr size_t MAX_PROGRAM = 1024 * 1024;
constexpr size_t MAX_STRING = 65535;

// Fixed workspaces: no C++ standard library, allocator or exceptions.
static uint8_t source[MAX_PROGRAM];
static uint8_t code[MAX_PROGRAM];
static char text[MAX_STRING + 1];
static size_t source_size, code_size;
static char clock_time[6] = "00:00";

const char* time_get() {
    return clock_time;
}

bool time_set(const char* value) {
    if (strlen(value) != 5 || value[2] != ':') return false;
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

static bool read_file(const char* path, uint8_t* data, size_t& size) {
    FILE* file = fopen(path, "rb");
    if (!file) return fail("cannot open input file");
    size = fread(data, 1, MAX_PROGRAM, file);
    bool too_large = size == MAX_PROGRAM && fgetc(file) != EOF;
    bool error = ferror(file) != 0;
    fclose(file);
    if (error) return fail("cannot read input file");
    if (too_large) return fail("program exceeds 1 MiB");
    return true;
}

static bool write_file(const char* path) {
    FILE* file = fopen(path, "wb");
    if (!file) return fail("cannot open output file");
    bool ok = fwrite(code, 1, code_size, file) == code_size;
    if (fclose(file) != 0) ok = false;
    return ok || fail("cannot write output file");
}

static bool valid_utf8(const char* data, size_t size) {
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

static void emit_u16(uint16_t value) {
    code[code_size++] = static_cast<uint8_t>(value);
    code[code_size++] = static_cast<uint8_t>(value >> 8);
}

static uint16_t read_u16(size_t& pc) {
    uint16_t value = static_cast<uint16_t>(code[pc] | (code[pc + 1] << 8));
    pc += 2;
    return value;
}

static void skip_space(size_t& p, size_t end) {
    while (p < end && (source[p] == ' ' || source[p] == '\t' || source[p] == '\r')) ++p;
}

static bool match_keyword(size_t& p, size_t end, const char* keyword) {
    size_t start = p;
    for (size_t i = 0; keyword[i]; ++i) {
        if (p == end) { p = start; return false; }
        uint8_t c = source[p++];
        if (c >= 'a' && c <= 'z') c -= 'a' - 'A';
        if (c != keyword[i]) { p = start; return false; }
    }
    if (p < end && source[p] != ' ' && source[p] != '\t' &&
        source[p] != '\r' && source[p] != '"') {
        p = start;
        return false;
    }
    return true;
}

// Minimal BASIC frontend. Optional line labels; source-file order.
static bool compile_line(size_t p, size_t end) {
    skip_space(p, end);
    if (p == end) return true;
    while (p < end && source[p] >= '0' && source[p] <= '9') ++p;
    skip_space(p, end);
    uint16_t opcode;
    if (match_keyword(p, end, "PRINT")) {
        opcode = OP_PRINT;
    } else if (match_keyword(p, end, "TIME")) {
        skip_space(p, end);
        if (match_keyword(p, end, "GET")) {
            skip_space(p, end);
            if (p != end || MAX_PROGRAM - code_size < 2) return false;
            emit_u16(OP_TIME_GET);
            return true;
        }
        if (!match_keyword(p, end, "SET")) return false;
        opcode = OP_TIME_SET;
    } else {
        return false;
    }
    skip_space(p, end);
    if (p == end || source[p++] != '"') return false;
    size_t n = 0;
    bool closed = false;
    while (p < end) {
        uint8_t c = source[p++];
        if (c == '"') {
            if (p == end || source[p] != '"') { closed = true; break; }
            ++p; // BASIC doubled quote.
        }
        if (n == MAX_STRING) return false;
        text[n++] = static_cast<char>(c);
    }
    skip_space(p, end);
    if (!closed || p != end || !valid_utf8(text, n)) return false;
    if (MAX_PROGRAM - code_size < 4 + n) return false;
    emit_u16(opcode);
    emit_u16(static_cast<uint16_t>(n));
    memcpy(code + code_size, text, n);
    code_size += n;
    return true;
}

static bool compile_basic() {
    code_size = 0;
    size_t start = 0;
    unsigned line = 1;
    if (source_size >= 3 && source[0] == 0xEF && source[1] == 0xBB && source[2] == 0xBF) start = 3;
    while (start < source_size) {
        size_t end = start;
        while (end < source_size && source[end] != '\n') ++end;
        if (!compile_line(start, end)) {
            fprintf(stderr, "VM: invalid BASIC instruction or program too large on line %u\n", line);
            return false;
        }
        start = end < source_size ? end + 1 : end;
        ++line;
    }
    return true;
}

static bool read_string(size_t& pc) {
    if (code_size - pc < 2) return fail("truncated string length");
    uint16_t n = read_u16(pc);
    if (code_size - pc < n) return fail("truncated string");
    memcpy(text, code + pc, n);
    if (!valid_utf8(text, n)) return fail("invalid UTF-8 string");
    text[n] = '\0';
    pc += n;
    return true;
}

// Runtime knows bytecode only. Strings on the wire are length-prefixed.
static bool execute() {
    size_t pc = 0;
    while (pc < code_size) {
        if (code_size - pc < 2) return fail("truncated opcode");
        switch (read_u16(pc)) {
        case OP_PRINT:
            if (!read_string(pc)) return false;
            print(text);
            break;
        case OP_TIME_GET:
            print(time_get());
            break;
        case OP_TIME_SET:
            if (!read_string(pc)) return false;
            if (!time_set(text)) return fail("invalid time; expected HH:MM (00:00-23:59)");
            break;
        default:
            return fail("unknown or reserved opcode");
        }
    }
    return true;
}

int main(int argc, char* argv[]) {
    if (argc == 3 && strcmp(argv[1], "--bytecode") == 0)
        return read_file(argv[2], code, code_size) && execute() ? 0 : 1;
    if (argc == 4 && strcmp(argv[1], "--compile") == 0)
        return read_file(argv[2], source, source_size) && compile_basic() && write_file(argv[3]) ? 0 : 1;
    if (argc == 2 && argv[1][0] != '-')
        return read_file(argv[1], source, source_size) && compile_basic() && execute() ? 0 : 1;
    fprintf(stderr, "Usage: vm <file.bas> | --compile <file.bas> <file.bin> | --bytecode <file.bin>\n");
    return 2;
}
