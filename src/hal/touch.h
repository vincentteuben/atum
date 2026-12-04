#pragma once

enum class TouchState : unsigned { Up = 0, Down = 1, Move = 2, Cancel = 3 };

class Touch {
    unsigned id_ = 0, revision_ = 0;
    int x_ = 0, y_ = 0, width_ = 0, height_ = 0;
    bool active_ = false;
public:
    void configure(int width, int height);
    bool set(unsigned id, int x, int y, TouchState state);
    bool active() const { return active_; }
    int x() const { return x_; }
    int y() const { return y_; }
    unsigned revision() const { return revision_; }
};
extern Touch touch;
