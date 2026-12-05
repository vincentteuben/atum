#include "native_interface.h"
#include "host_interface.h"
#include "vm.h"
#include <assert.h>
#include <string.h>

int main()
{
    // Verify the host-to-device input path.
    assert(ticks() == 0);
    c_incr_timer();
    assert(ticks() == 1);
    c_set_keymap(KEY_A | KEY_LEFT);
    assert(key_is_down(KEY_A) == 1 && key_is_up(KEY_A) == 0);
    assert(key_is_down(KEY_B) == 0 && key_is_up(KEY_B) == 1);
    c_set_mouseclick(MOUSE_DOWN, 123, 234);
    assert(mouse_is_down() == 128 && mouse_get_x() == 123 && mouse_get_y() == 234);
    c_set_mouseclick(MOUSE_UP, 12, 34);
    assert(mouse_is_down() == 0 && mouse_get_x() == 12 && mouse_get_y() == 34);
    assert(video_res_width() == 800 && video_res_height() == 480 && video_fb_size() == 1536000);
    uint8_t* fb = video_fb_ptr();
    assert(fb);
    // Verify all pixels, including clipping at the bottom-right corner.
    gfx_clear(COLOR_RED);
    const uint8_t red[] = {255, 0, 0, 255}, green[] = {0, 255, 0, 255};
    for (int i = 0; i < video_fb_size(); i += 4)
        assert(!memcmp(fb + i, red, 4));
    gfx_draw_square(799, 479, 65535, 65535, COLOR_GREEN);
    for (int i = 0; i < video_fb_size() - 4; i += 4)
        assert(!memcmp(fb + i, red, 4));
    assert(!memcmp(fb + video_fb_size() - 4, green, 4));
    gfx_draw_square(65535, 65535, 5, 5, COLOR_BLUE);
    assert(!memcmp(fb + video_fb_size() - 4, green, 4));
    // Stable seed behavior and known PRNG results.
    fast_srand(0);
    assert(fast_rand16() == 15496);
    fast_srand(12345);
    assert(fast_rand16() == 1337);
    // Exercise load, step, pause/resume, reset, and malformed bytecode.
    VM vm;
    const uint8_t program[] = {0x0f, 0, 0, 0x39, 0x30, 0, 0, 0x0e, 0, 0};
    assert(vm.load(program, sizeof program));
    assert(!vm.isRunning());
    vm.start();
    assert(vm.step());
    vm.stop();
    assert(!vm.step());
    vm.start();
    assert(vm.step() && !vm.isRunning());
    vm.reset();
    vm.start();
    assert(vm.step() && vm.step() && !vm.isRunning());
    const uint8_t bad[] = {0xff, 0xff};
    assert(vm.load(bad, sizeof bad));
    vm.start();
    assert(!vm.step() && !vm.isRunning());
    assert(!vm.load(nullptr, 1));
    assert(vm.load(nullptr, 0));
    vm.start();
    assert(!vm.isRunning());
}
