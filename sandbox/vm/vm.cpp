#include <stdio.h>
#include <stdint.h>
#include <string.h>

constexpr uint16_t OP_PRINT = 0x0001;
constexpr size_t MAX_PROGRAM = 1024 * 1024;
constexpr size_t MAX_STRING = 65535;

// Fixed workspaces: no C++ standard library, allocator or exceptions.
static uint8_t source[MAX_PROGRAM];
static uint8_t code[MAX_PROGRAM];
static char text[MAX_STRING + 1];
static size_t source_size, code_size;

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

// Minimal BASIC frontend. Optional line labels; source-file order.
static bool compile_line(size_t p, size_t end) {
    skip_space(p, end);
    if (p == end) return true;
    while (p < end && source[p] >= '0' && source[p] <= '9') ++p;
    skip_space(p, end);
    const char* keyword = "PRINT";
    for (size_t i = 0; keyword[i]; ++i) {
        if (p == end) return false;
        uint8_t c = source[p++];
        if (c >= 'a' && c <= 'z') c -= 'a' - 'A';
        if (c != keyword[i]) return false;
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
    emit_u16(OP_PRINT);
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

// Runtime knows bytecode only. Strings on the wire are length-prefixed.
static bool execute() {
    size_t pc = 0;
    while (pc < code_size) {
        if (code_size - pc < 2) return fail("truncated opcode");
        switch (read_u16(pc)) {
        case OP_PRINT: {
            if (code_size - pc < 2) return fail("truncated string length");
            uint16_t n = read_u16(pc);
            if (code_size - pc < n) return fail("truncated string");
            memcpy(text, code + pc, n);
            if (!valid_utf8(text, n)) return fail("invalid UTF-8 string");
            text[n] = '\0';
            pc += n;
            print(text);
            break;
        }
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
