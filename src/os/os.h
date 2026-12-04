#pragma once
#include "app.h"

bool os_start(const char* name);
void os_stop();
void os_pause();
void os_resume();
void os_event(const Event& event);
bool os_step();
