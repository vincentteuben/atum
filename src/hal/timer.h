#pragma once

// Monotonic milliseconds, independent of the adjustable calendar clock.
// Unsigned subtraction handles rollover for intervals below 2^32 ms.
class Timer {
    unsigned ms_=0;
public:
    unsigned now() const { return ms_; }
    void advance(unsigned elapsed) { ms_+=elapsed; }
};
inline Timer timer;
