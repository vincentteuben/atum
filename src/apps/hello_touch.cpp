#include "app.h"

class HelloTouch : public Application
{
    unsigned revision = 0;

    void draw(int x, int y)
    {
        gfx.clear(WHITE);
        gfx.fill_rect(x - 32, y - 32, 64, 64, BLACK);
    }

public:
    void setup() override
    {
        revision = touch.revision();
        draw(display.width() / 2, display.height() / 2);
    }

    void loop() override
    {
        if (revision == touch.revision()) return;
        revision = touch.revision();
        draw(touch.x(), touch.y());
    }
};

APP_REGISTER("hello_touch", HelloTouch);
