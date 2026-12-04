#pragma once

class Command {
    char input_[128]{};
    char output_[128]{};
public:
    const char* exec(const char* line);
    char* buffer() { return input_; }
    unsigned capacity() const { return sizeof(input_); }
    const char* execute_buffer(unsigned length);
};
extern Command command;
