#include "vm.h"
#include "BasicCompiler.h"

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
