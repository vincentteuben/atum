#ifndef BASIC_COMPILER_H
#define BASIC_COMPILER_H
#include <stddef.h>
#include <stdint.h>
class BasicCompiler {
public:
    bool compile(const uint8_t* input, size_t input_size, uint8_t* output, size_t capacity, size_t& output_size);
};
#endif
