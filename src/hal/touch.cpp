#include "touch.h"

Touch touch;

void Touch::configure(int width, int height)
{
    width_ = width;
    height_ = height;
    active_ = false;
    revision_ = 0;
    x_ = y_ = 0;
}

static int clamp(int value, int limit)
{
    return value < 0 ? 0 : (value >= limit ? limit - 1 : value);
}

bool Touch::set(unsigned id, int x, int y, TouchState state)
{
    if (width_ <= 0 || height_ <= 0 || unsigned(state) > 3) return false;
    if (state == TouchState::Down) {
        if (active_) return false;
        active_ = true;
        id_ = id;
    } else if (!active_ || id_ != id) return false;

    if (state == TouchState::Cancel) {
        active_ = false;
        return true;
    }
    x_ = clamp(x, width_);
    y_ = clamp(y, height_);
    ++revision_;
    if (state == TouchState::Up) active_ = false;
    return true;
}
