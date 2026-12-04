#pragma once

// Minimal PCM output mailbox; a full streaming/ring-buffer API is future work.
class Speaker {
    static constexpr unsigned COUNT = 4410; // 100 ms at 44.1 kHz
    short pcm_[COUNT]{};
    bool enabled_ = false, pending_ = false;
public:
    void configure(bool enabled);
    void beep();
    void tone(unsigned hz);
    unsigned take();
    const short* buffer() const { return pcm_; }
    static constexpr unsigned sample_rate() { return 44100; }
};
extern Speaker speaker;
