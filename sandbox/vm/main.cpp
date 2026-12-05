#include "vm.h"
#include "bytecode.h"

#include <stdio.h>
#include <string.h>

constexpr size_t MAX_PROGRAM = 1024 * 1024;

// CLI-owned buffers. The VM never sees source text or filenames.
static uint8_t source[MAX_PROGRAM];
static uint8_t code[MAX_PROGRAM];
static size_t source_size, code_size;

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

static bool write_file(const char* path, const uint8_t* code, size_t code_size) {
    FILE* file = fopen(path, "wb");
    if (!file) return fail("cannot open output file");
    bool ok = fwrite(code, 1, code_size, file) == code_size;
    if (fclose(file) != 0) ok = false;
    return ok || fail("cannot write output file");
}

class BasicCompiler {
public:
    bool compile(const uint8_t* input, size_t input_size,
                 uint8_t* output, size_t output_capacity, size_t& output_size);

private:
    const uint8_t* source = nullptr;
    uint8_t* code = nullptr;
    size_t source_size = 0;
    size_t capacity = 0;
    size_t code_size = 0;
    char text[bytecode::MAX_STRING + 1] = {};

    void emit_u16(uint16_t value);
    void skip_space(size_t& p, size_t end);
    bool match_keyword(size_t& p, size_t end, const char* keyword);
    bool compile_line(size_t p, size_t end);
};

void BasicCompiler::emit_u16(uint16_t value) {
    code[code_size++] = static_cast<uint8_t>(value);
    code[code_size++] = static_cast<uint8_t>(value >> 8);
}

void BasicCompiler::skip_space(size_t& p, size_t end) {
    while (p < end && (source[p] == ' ' || source[p] == '\t' || source[p] == '\r')) ++p;
}

bool BasicCompiler::match_keyword(size_t& p, size_t end, const char* keyword) {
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
bool BasicCompiler::compile_line(size_t p, size_t end) {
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
            if (p != end || capacity - code_size < 2) return false;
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
        if (n == bytecode::MAX_STRING) return false;
        text[n++] = static_cast<char>(c);
    }
    skip_space(p, end);
    if (!closed || p != end || !bytecode::valid_utf8(text, n)) return false;
    if (capacity - code_size < 4 + n) return false;
    emit_u16(opcode);
    emit_u16(static_cast<uint16_t>(n));
    memcpy(code + code_size, text, n);
    code_size += n;
    return true;
}

bool BasicCompiler::compile(const uint8_t* input, size_t input_size,
                            uint8_t* output, size_t output_capacity, size_t& output_size) {
    source = input;
    source_size = input_size;
    code = output;
    capacity = output_capacity;
    code_size = 0;
    output_size = 0;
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
    output_size = code_size;
    return true;
}

static bool run(const uint8_t* code, size_t size) {
    VM vm;
    if (!vm.load(code, size)) return false;
    vm.start();
    while (vm.isRunning()) {
        if (!vm.step()) return false;
    }
    return true;
}

int main(int argc, char* argv[]) {
    static BasicCompiler compiler;
    if (argc == 3 && strcmp(argv[1], "--bytecode") == 0)
        return read_file(argv[2], code, code_size) && run(code, code_size) ? 0 : 1;
    if (argc == 4 && strcmp(argv[1], "--compile") == 0)
        return read_file(argv[2], source, source_size) && compiler.compile(source, source_size, code, sizeof code, code_size) && write_file(argv[3], code, code_size) ? 0 : 1;
    if (argc == 2 && argv[1][0] != '-')
        return read_file(argv[1], source, source_size) && compiler.compile(source, source_size, code, sizeof code, code_size) && run(code, code_size) ? 0 : 1;
    fprintf(stderr, "Usage: vm <file.bas> | --compile <file.bas> <file.bin> | --bytecode <file.bin>\n");
    return 2;
}
