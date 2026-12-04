#pragma once
#include "gfx/gfx.h"
#include "hal/touch.h"
#include "hal/clock.h"
#include "hal/speaker.h"
#include "hal/timer.h"
#include "gfx/kehmra_canvas.h"
#include "services/command.h"

struct Event {
    unsigned id;
    int x, y;
    TouchState state;
};

class Application {
public:
    virtual void setup() {}
    virtual void loop() {}
    virtual void cleanup() {}
    virtual void pause() {}
    virtual void resume() {}
    virtual bool event(const Event&) { return false; }
protected:
    // Static app instances; never delete through Application*.
    ~Application() = default;
};

struct AppRegistrar {
    const char* name;
    Application* app;
    AppRegistrar* next;
    AppRegistrar(const char* name, Application* app);
};

#define APP_REGISTER(name, type) \
    static type instance_##type; \
    static AppRegistrar registrar_##type(name, &instance_##type)
