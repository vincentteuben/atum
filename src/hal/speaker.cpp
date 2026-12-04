#include "speaker.h"

static_assert(sizeof(short) == 2, "PCM16 requires 16-bit samples");
Speaker speaker;

void Speaker::configure(bool enabled)
{
    enabled_ = enabled;
    pending_ = false;
    // Sine oscillator, G4 = 391.995 Hz; short attack and decay to avoid clicks.
    double s = 0.0, c = 1.0;
    constexpr double sn = 0.055822, cs = 0.99844078;
    for (unsigned i = 0; i < COUNT; ++i) {
        double envelope = i < 220 ? double(i)/220 : double(COUNT-1-i)/(COUNT-220);
        pcm_[i] = short(s * envelope * 8500.0);
        const double next = s*cs + c*sn;
        c = c*cs - s*sn;
        s = next;
    }
}
void Speaker::beep() { if (enabled_) pending_ = true; }
unsigned Speaker::take()
{
    if (!pending_) return 0;
    pending_ = false;
    return COUNT;
}
