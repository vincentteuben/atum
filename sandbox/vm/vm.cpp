#include <cstdio>
#include <cstdint>
#include <string>
#include <vector>

using Bytes = std::vector<uint8_t>;

constexpr uint16_t OP_PRINT = 0x0001;

void print(const char* text) {
    std::puts(text);
}

static bool fail(const char* message) {
    std::fprintf(stderr, "VM: %s\n", message);
    return false;
}

static bool read_file(const char* path, Bytes& data) {
    FILE* file = std::fopen(path, "rb");
    if (!file) return fail("cannot open input file");
    uint8_t buffer[4096];
    size_t n;
    while ((n = std::fread(buffer, 1, sizeof buffer, file)) != 0)
        data.insert(data.end(), buffer, buffer + n);
    bool ok = !std::ferror(file);
    std::fclose(file);
    return ok || fail("cannot read input file");
}

static bool write_file(const char* path, const Bytes& data) {
    FILE* file = std::fopen(path, "wb");
    if (!file) return fail("cannot open output file");
    bool ok = data.empty() || std::fwrite(data.data(), 1, data.size(), file) == data.size();
    if (std::fclose(file) != 0) ok = false;
    return ok || fail("cannot write output file");
}

static bool valid_utf8(const std::string& text) {
    for (size_t i = 0; i < text.size();) {
        uint32_t c = static_cast<uint8_t>(text[i++]);
        if (c == 0) return false;
        if (c < 0x80) continue;
        unsigned n;
        uint32_t minimum;
        if (c >= 0xC2 && c <= 0xDF) { n = 1; minimum = 0x80; c &= 0x1F; }
        else if (c >= 0xE0 && c <= 0xEF) { n = 2; minimum = 0x800; c &= 0x0F; }
        else if (c >= 0xF0 && c <= 0xF4) { n = 3; minimum = 0x10000; c &= 0x07; }
        else return false;
        if (n > text.size() - i) return false;
        while (n--) {
            uint8_t b = static_cast<uint8_t>(text[i++]);
            if ((b & 0xC0) != 0x80) return false;
            c = (c << 6) | (b & 0x3F);
        }
        if (c < minimum || c > 0x10FFFF || (c >= 0xD800 && c <= 0xDFFF)) return false;
    }
    return true;
}

static void emit_u16(Bytes& code, uint16_t n) {
    code.push_back(static_cast<uint8_t>(n));
    code.push_back(static_cast<uint8_t>(n >> 8));
}

static uint16_t read_u16(const Bytes& code, size_t& pc) {
    uint16_t n = static_cast<uint16_t>(code[pc] | (code[pc + 1] << 8));
    pc += 2;
    return n;
}

// A minimal BASIC frontend: optional line labels, PRINT strings, blank lines.
// Instructions execute in source-file order; no jumps or variables yet.
static bool compile_line(const std::string& line, Bytes& code) {
    size_t p = 0;
    auto space = [&]() { while (p < line.size() && (line[p] == ' ' || line[p] == '\t' || line[p] == '\r')) ++p; };
    space();
    if (p == line.size()) return true;
    while (p < line.size() && line[p] >= '0' && line[p] <= '9') ++p;
    space();
    for (char expected : std::string("PRINT")) {
        if (p == line.size()) return false;
        char c = line[p++];
        if (c >= 'a' && c <= 'z') c -= 'a' - 'A';
        if (c != expected) return false;
    }
    space();
    if (p == line.size() || line[p++] != '"') return false;
    std::string text;
    bool closed = false;
    while (p < line.size()) {
        char c = line[p++];
        if (c == '"') {
            if (p == line.size() || line[p] != '"') { closed = true; break; }
            ++p; // BASIC doubled quote.
        }
        text.push_back(c);
    }
    space();
    if (!closed || p != line.size() || text.size() > 65535 || !valid_utf8(text)) return false;
    emit_u16(code, OP_PRINT);
    emit_u16(code, static_cast<uint16_t>(text.size()));
    code.insert(code.end(), text.begin(), text.end());
    return true;
}

static bool compile_basic(const Bytes& source, Bytes& code) {
    size_t start = 0;
    unsigned line_number = 1;
    // Accept a UTF-8 BOM, as used by some text editors.
    if (source.size() >= 3 && source[0] == 0xEF && source[1] == 0xBB && source[2] == 0xBF) start = 3;
    while (start < source.size()) {
        size_t end = start;
        while (end < source.size() && source[end] != '\n') ++end;
        std::string line(source.begin() + start, source.begin() + end);
        if (!compile_line(line, code)) {
            std::fprintf(stderr, "VM: invalid BASIC instruction on line %u\n", line_number);
            return false;
        }
        start = end < source.size() ? end + 1 : end;
        ++line_number;
    }
    return true;
}

// The runtime only knows binary opcodes; it does not parse BASIC.
static bool execute(const Bytes& code) {
    size_t pc = 0;
    while (pc < code.size()) {
        if (code.size() - pc < 2) return fail("truncated opcode");
        switch (read_u16(code, pc)) {
        case OP_PRINT: {
            if (code.size() - pc < 2) return fail("truncated string length");
            uint16_t n = read_u16(code, pc);
            if (code.size() - pc < n) return fail("truncated string");
            std::string text(code.begin() + pc, code.begin() + pc + n);
            if (!valid_utf8(text)) return fail("invalid UTF-8 string");
            pc += n;
            print(text.c_str());
            break;
        }
        default:
            return fail("unknown or reserved opcode");
        }
    }
    return true;
}

int main(int argc, char* argv[]) {
    Bytes source, code;
    if (argc == 3 && std::string(argv[1]) == "--bytecode")
        return read_file(argv[2], code) && execute(code) ? 0 : 1;
    if (argc == 4 && std::string(argv[1]) == "--compile")
        return read_file(argv[2], source) && compile_basic(source, code) && write_file(argv[3], code) ? 0 : 1;
    if (argc == 2 && argv[1][0] != '-')
        return read_file(argv[1], source) && compile_basic(source, code) && execute(code) ? 0 : 1;
    std::fprintf(stderr, "Usage: vm <file.bas> | --compile <file.bas> <file.bin> | --bytecode <file.bin>\n");
    return 2;
}
