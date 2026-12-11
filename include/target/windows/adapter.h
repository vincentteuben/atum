#pragma once
#include "Bootloader.h"
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

class WindowsBootloader final : public Bootloader
{
public:
    explicit WindowsBootloader(const char* path, void* context = nullptr);
    ~WindowsBootloader() override;
    WindowsBootloader(const WindowsBootloader&) = delete;
    WindowsBootloader& operator=(const WindowsBootloader&) = delete;
    bool tx(uint8_t byte) override;
    bool rx(uint8_t* byte) override;
    uint32_t capacity() const override;
    bool write(uint32_t address, uint8_t byte) override;
    bool read(uint32_t address, uint8_t* byte) override;
    bool boot(uint32_t address, int32_t* result) override;
private:
    void* context_;
    HANDLE file_ = INVALID_HANDLE_VALUE;
    uint8_t byte_ = 0;
    bool full_ = false;
    bool read_bytes(uint32_t address, void* data, uint32_t size);
};
