// ATUM's first freestanding WebAssembly proof of concept.
extern "C" const char* atum_hello()
{
    return "Hello World!";
}

extern "C" unsigned int atum_tick()
{
    static unsigned int ticks = 0;
    return ++ticks;
}
