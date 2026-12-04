#include "app.h"

class ClockDemo : public Application
{
    unsigned revision = 0, ticks = 0;
    bool dirty = true, dot = false;
    int x = 0, y = 0;

    void render()
    {
        const auto& d = clock_device.now();
        gfx.clear(WHITE);
        int scale = display.width() * 9 / 70;
        if (scale > display.height() * 2 / 5) scale = display.height() * 2 / 5;
        int gap = scale / 8, colon = scale / 3;
        int total = 6*scale + 3*gap + 2*colon + 4*gap;
        int px = (display.width()-total)/2;
        int py = (display.height()-2*scale)/2;
        const int values[] = {d.hour, d.minute, d.second};
        for (int i=0;i<3;++i) {
            gfx.digit(px,py,scale,values[i]/10,BLACK); px+=scale+gap;
            gfx.digit(px,py,scale,values[i]%10,BLACK); px+=scale;
            if (i<2) { px+=gap; gfx.colon(px+colon/2,py,scale,BLACK); px+=colon+gap; }
        }
        if (dot) gfx.fill_circle(x,y,12,0xf800);
    }
public:
    void setup() override { dot=false; dirty=true; revision=clock_device.revision(); ticks=clock_device.ticks(); }
    void loop() override
    {
        if (ticks!=clock_device.ticks()) { ticks=clock_device.ticks(); speaker.beep(); }
        if (revision!=clock_device.revision()) {
            revision=clock_device.revision();
            dirty=true;
        }
        if (dirty) { render(); dirty=false; }
    }
    bool event(const Event& e) override
    {
        if (e.state!=TouchState::Cancel) {
            x=e.x; y=e.y; dot=true; dirty=true;
        }
        return true;
    }
};
APP_REGISTER("clock_demo", ClockDemo);
