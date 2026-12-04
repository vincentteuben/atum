// WASM entry point / BIOS provider. No application drawing or state here.
#include "bios/bios.h"
#include "os/os.h"

static constexpr int WIDTH = 1280;
static constexpr int HEIGHT = 720;
static Pixel framebuffer[WIDTH * HEIGHT];
static bool booted = false;

extern "C" {

int os_boot()
{
    if (booted) return 1;
    const BiosConfig config{WIDTH, HEIGHT, framebuffer, WIDTH * HEIGHT, true};
    booted = bios_init(config) && os_start("hello_touch");
    return booted ? 1 : 0;
}

int display_width() { return display.width(); }
int display_height() { return display.height(); }
Pixel* display_framebuffer() { return display.framebuffer(); }

void touch_set(unsigned id, int x, int y, unsigned state)
{
    if (!booted) return;
    const auto kind = static_cast<TouchState>(state);
    if (touch.set(id, x, y, kind))
        os_event(Event{id, touch.x(), touch.y(), kind});
}

int os_update() { return booted && os_step() ? 1 : 0; }

} // extern "C"
