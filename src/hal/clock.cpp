#include "clock.h"

Clock clock_device;

static int days(int y, int m)
{
    static const int lengths[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    return lengths[m-1] + (m == 2 && y%4 == 0 && (y%100 != 0 || y%400 == 0));
}

bool Clock::set(const DateTime& d)
{
    if (!enabled_ || d.year < 1 || d.year > 9999 || d.month < 1 || d.month > 12 ||
        d.day < 1 || d.day > days(d.year,d.month) || d.hour < 0 || d.hour > 23 ||
        d.minute < 0 || d.minute > 59 || d.second < 0 || d.second > 59) return false;
    now_ = d;
    remainder_ = 0;
    ++revision_;
    return true;
}

bool Clock::tick(unsigned elapsed_ms)
{
    if (!enabled_) return false;
    unsigned seconds = elapsed_ms / 1000;
    remainder_ += elapsed_ms % 1000;
    if (remainder_ >= 1000) { remainder_ -= 1000; ++seconds; }
    if (!seconds) return false;
    ticks_ += seconds;
    unsigned s = unsigned(now_.hour*3600 + now_.minute*60 + now_.second) + seconds;
    unsigned extra_days = s / 86400;
    s %= 86400;
    now_.hour = s / 3600;
    now_.minute = s / 60 % 60;
    now_.second = s % 60;
    while (extra_days--) {
        if (++now_.day <= days(now_.year,now_.month)) continue;
        now_.day = 1;
        if (++now_.month <= 12) continue;
        now_.month = 1;
        if (++now_.year > 9999) now_.year = 1;
    }
    ++revision_;
    return true;
}
