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
    assert(image.size() > 20 && image[4] == 4 && image[5] == 0);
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
        // In-range entry offset corruption must not execute a different byte.
        assert(b.write(12, image[12] ^ 1));
        assert(!b.boot(0,&result) && result == 43 && context == 43);
        assert(b.write(12, image[12]));
        assert(b.write(4, 3));
        assert(!b.boot(0,&result) && result == 43 && context == 43);
        assert(b.write(4, image[4]));
        assert(b.boot(0,&result) && result == 44 && context == 44);
    }
    std::puts("BURNER PASS | native v4 opaque context; entry and ABI integrity; no-context rejection");
}
