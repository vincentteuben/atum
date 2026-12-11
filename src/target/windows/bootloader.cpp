#ifdef ATUM_BURNER_WINDOWS
#include "target/windows/adapter.h"
#include <cstring>
#include <vector>

namespace {
constexpr uint32_t storage_size = 1024u * 1024u;
constexpr uint32_t header_size = 20;
#if !defined(__x86_64__) && !defined(_M_X64)
#error Windows BURNER currently supports x64
#endif
uint32_t le(const uint8_t* p, unsigned n)
{
    uint32_t result = 0;
    for (unsigned i = 0; i < n; ++i) result |= uint32_t(p[i]) << (8 * i);
    return result;
}
uint32_t crc32(const uint8_t* data, uint32_t size)
{
    uint32_t crc = 0xffffffffu;
    for (uint32_t i = 0; i < size; ++i) {
        crc ^= data[i];
        for (unsigned j = 0; j < 8; ++j)
            crc = (crc >> 1) ^ ((crc & 1u) ? 0xedb88320u : 0u);
    }
    return ~crc;
}
bool seek(HANDLE f, uint32_t offset)
{
    LARGE_INTEGER p{};
    p.QuadPart = offset;
    return SetFilePointerEx(f, p, nullptr, FILE_BEGIN) != 0;
}
}

WindowsBootloader::WindowsBootloader(const char* path, void* context) : context_(context)
{
    if (!path || !*path) return;
    file_ = CreateFileA(path, GENERIC_READ | GENERIC_WRITE, 0, nullptr,
                       OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file_ == INVALID_HANDLE_VALUE) return;
    LARGE_INTEGER size{};
    if (!GetFileSizeEx(file_, &size) ||
        (size.QuadPart != storage_size &&
         (size.QuadPart != 0 || !seek(file_, storage_size) ||
          !SetEndOfFile(file_) || !FlushFileBuffers(file_)))) {
        CloseHandle(file_);
        file_ = INVALID_HANDLE_VALUE;
    }
}
WindowsBootloader::~WindowsBootloader()
{
    if (file_ != INVALID_HANDLE_VALUE) CloseHandle(file_);
}
bool WindowsBootloader::tx(uint8_t byte)
{
    if (full_) return false;
    byte_ = byte;
    full_ = true;
    return true;
}
bool WindowsBootloader::rx(uint8_t* byte)
{
    if (!byte || !full_) return false;
    *byte = byte_;
    full_ = false;
    return true;
}
uint32_t WindowsBootloader::capacity() const
{
    return file_ != INVALID_HANDLE_VALUE ? storage_size : 0;
}
bool WindowsBootloader::write(uint32_t address, uint8_t byte)
{
    DWORD n = 0;
    return address < capacity() && seek(file_, address) &&
           WriteFile(file_, &byte, 1, &n, nullptr) && n == 1 &&
           FlushFileBuffers(file_);
}
bool WindowsBootloader::read_bytes(uint32_t address, void* data, uint32_t size)
{
    const uint32_t cap = capacity();
    DWORD n = 0;
    return data && address <= cap && size <= cap - address &&
           seek(file_, address) && ReadFile(file_, data, size, &n, nullptr) && n == size;
}
bool WindowsBootloader::read(uint32_t address, uint8_t* byte)
{
    uint8_t value;
    if (!byte || !read_bytes(address, &value, 1)) return false;
    *byte = value;
    return true;
}
bool WindowsBootloader::boot(uint32_t address, int32_t* result)
{
    const uint32_t cap = capacity();
    if (!result || address > cap || cap-address < header_size) return false;
    uint8_t h[header_size];
    if (!read_bytes(address, h, sizeof h)) return false;
    const uint32_t version = le(h+4, 2);
    if (std::memcmp(h, "BOOT", 4) || (version != 1 && version != 2) ||
        (version == 2 && !context_) || le(h+6, 2) != 3) return false;
    const uint32_t size = le(h+8, 4), entry = le(h+12, 4);
    if (!size || size > cap-address-header_size || entry >= size) return false;
    std::vector<uint8_t> payload(size);
    if (!read_bytes(address+header_size, payload.data(), size) ||
        crc32(payload.data(), size) != le(h+16, 4)) return false;

    // Trusted native image; honor the host's executable memory policy.
    void* memory = VirtualAlloc(nullptr, size, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    if (!memory) return false;
    std::memcpy(memory, payload.data(), size);
    DWORD previous;
    if (!VirtualProtect(memory, size, PAGE_EXECUTE_READ, &previous) ||
        !FlushInstructionCache(GetCurrentProcess(), memory, size)) {
        VirtualFree(memory, 0, MEM_RELEASE);
        return false;
    }
    using Entry = int32_t (*)();
    using ContextEntry = int32_t (*)(void*);
    auto* code = static_cast<char*>(memory)+entry;
    const int32_t value = version == 1 ? reinterpret_cast<Entry>(code)()
        : reinterpret_cast<ContextEntry>(code)(context_);
    VirtualFree(memory, 0, MEM_RELEASE);
    *result = value;
    return true;
}
#endif
