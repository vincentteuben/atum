#include "os.h"

// Zero-initialized list; registration does not depend on TU constructor order.
static AppRegistrar* registry = nullptr;
static Application* current = nullptr;
static bool paused = false;

AppRegistrar::AppRegistrar(const char* name, Application* app)
    : name(name), app(app), next(registry)
{
    registry = this;
}

static bool equal(const char* a, const char* b)
{
    if (!a || !b) return false;
    while (*a && *a == *b) { ++a; ++b; }
    return *a == *b;
}

bool os_start(const char* name)
{
    for (auto* entry = registry; entry; entry = entry->next) {
        if (!equal(name, entry->name)) continue;
        os_stop();
        current = entry->app;
        current->setup();
        return true;
    }
    return false;
}

void os_stop()
{
    if (current) current->cleanup();
    current = nullptr;
    paused = false;
}

void os_pause()
{
    if (current && !paused) { paused = true; current->pause(); }
}

void os_resume()
{
    if (current && paused) { paused = false; current->resume(); }
}

void os_event(const Event& event)
{
    if (current && !paused) current->event(event);
}

bool os_step()
{
    if (current && !paused) current->loop();
    return display.take_dirty();
}
