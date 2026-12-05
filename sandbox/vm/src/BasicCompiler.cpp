#include "BasicCompiler.h"
#include "vm.h"

#include <stdio.h>
#include <string.h>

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
