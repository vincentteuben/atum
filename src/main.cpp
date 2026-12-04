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
    const BiosConfig config{WIDTH, HEIGHT, framebuffer, WIDTH * HEIGHT, true, true, true};
    booted = bios_init(config) && os_start("snake");
    return booted ? 1 : 0;
}

int clock_sync(int y,int m,int d,int h,int min,int s)
{
    return booted && clock_device.set(DateTime{y,m,d,h,min,s});
}
void host_tick(unsigned elapsed_ms)
{
    if (booted) { timer.advance(elapsed_ms); clock_device.tick(elapsed_ms); }
}
unsigned audio_take() { return speaker.take(); }
unsigned audio_rate() { return speaker.sample_rate(); }
const short* audio_buffer() { return speaker.buffer(); }
unsigned command_buffer_capacity() { return command.capacity(); }
char* command_buffer() { return command.buffer(); }
const char* command_exec(unsigned length) { return command.execute_buffer(length); }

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
