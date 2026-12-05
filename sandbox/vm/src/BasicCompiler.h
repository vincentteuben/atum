#ifndef BASIC_COMPILER_H
#define BASIC_COMPILER_H

#include "bytecode.h"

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

#endif // BASIC_COMPILER_H
