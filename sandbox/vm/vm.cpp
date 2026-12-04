// Minimal freestanding C++ program. The host provides console output.
extern "C" void console_write(const char* text, unsigned length);

extern "C" void vm_run()
{
    constexpr char message[] = "Hello World!\n";
    console_write(message, sizeof(message) - 1);
}
