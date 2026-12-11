#ifdef ATUM_BURNER_WINDOWS
#include "target/windows/adapter.h"
using Adapter = WindowsBootloader;
#else
#include "target/posix/bootloader.h"
using Adapter = PosixBootloader;
#endif
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>

int main(int argc, char** argv)
{
    assert(argc == 3);
    std::ifstream in(argv[2], std::ios::binary);
    std::vector<uint8_t> image((std::istreambuf_iterator<char>(in)), {});
    assert(image.size() > 20);
    int32_t result = -1;
    {
        Adapter b(argv[1]);
        for (uint32_t i=0; i<image.size(); ++i) assert(b.write(i,image[i]));
        assert(!b.boot(0,&result) && result == -1);
    }
    int context = 41;
    {
        Adapter b(argv[1], &context);
        assert(b.boot(0,&result) && result == 42 && context == 42);
        assert(b.boot(0,&result) && result == 43 && context == 43);
    }
    std::puts("BURNER PASS | native v2 opaque context; no-context rejection");
}
