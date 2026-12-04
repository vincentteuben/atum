#pragma once

struct DateTime {
    int year, month, day, hour, minute, second;
};

class Clock {
    DateTime now_{2026, 12, 4, 23, 59, 59};
    unsigned remainder_ = 0, revision_ = 0, ticks_ = 0;
    bool enabled_ = false;
public:
    void configure(bool enabled) { enabled_ = enabled; remainder_ = 0; }
    bool enabled() const { return enabled_; }
    const DateTime& now() const { return now_; }
    unsigned revision() const { return revision_; }
    unsigned ticks() const { return ticks_; }
    bool set(const DateTime& value);
    bool tick(unsigned elapsed_ms);
};
extern Clock clock_device;
