// ATUM: minimal RGB565 display + touch proof of concept.
using Pixel = unsigned short;
static_assert(sizeof(Pixel) == 2, "RGB565 requires 16-bit pixels");

static constexpr int WIDTH = 1280;
static constexpr int HEIGHT = 720;
static constexpr int SQUARE_SIZE = 64;
static constexpr Pixel WHITE = 0xffff;
static constexpr Pixel BLACK = 0x0000;

static Pixel framebuffer[WIDTH * HEIGHT];
static int square_x = WIDTH / 2;
static int square_y = HEIGHT / 2;
static unsigned int active_id = 0;
static bool dragging = false;
static bool dirty = true;

static void gfx_clear(Pixel color)
{
    for (int i = 0; i < WIDTH * HEIGHT; ++i)
        framebuffer[i] = color;
}

static void gfx_fill_rect(int x, int y, int w, int h, Pixel color)
{
    const int left = x < 0 ? 0 : x;
    const int top = y < 0 ? 0 : y;
    const int right = x + w > WIDTH ? WIDTH : x + w;
    const int bottom = y + h > HEIGHT ? HEIGHT : y + h;

    for (int py = top; py < bottom; ++py)
        for (int px = left; px < right; ++px)
            framebuffer[py * WIDTH + px] = color;
}

static int clamp(int value, int limit)
{
    return value < 0 ? 0 : (value >= limit ? limit - 1 : value);
}

// Browser-facing ABI. No browser APIs or native pointers cross into app logic.
extern "C" {

int display_width() { return WIDTH; }
int display_height() { return HEIGHT; }
Pixel* display_framebuffer() { return framebuffer; }

// state: 0 = UP, 1 = DOWN, 2 = MOVE, 3 = CANCEL.
// First contact owns the drag until UP or CANCEL.
void touch_set(unsigned int id, int x, int y, unsigned int state)
{
    if (state == 1) {
        if (dragging) return;
        active_id = id;
        dragging = true;
    } else if (!dragging || active_id != id) {
        return;
    }

    if (state == 3) {
        dragging = false;
        return;
    }
    if (state > 2) return;

    square_x = clamp(x, WIDTH);
    square_y = clamp(y, HEIGHT);
    dirty = true;
    if (state == 0) dragging = false;
}

// Return 1 when the host needs to present a new framebuffer.
int os_update()
{
    if (!dirty) return 0;
    gfx_clear(WHITE);
    gfx_fill_rect(square_x - SQUARE_SIZE / 2,
                  square_y - SQUARE_SIZE / 2,
                  SQUARE_SIZE, SQUARE_SIZE, BLACK);
    dirty = false;
    return 1;
}

} // extern "C"
