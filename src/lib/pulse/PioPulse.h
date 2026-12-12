// Continuous, rate-only STEP output. Position control belongs to the servo loop.
#pragma once
#include <stdint.h>

#if !defined(__MBED__) && (defined(ARDUINO_ARCH_RP2040) || defined(ARDUINO_ARCH_RP2350))
#include <hardware/pio.h>

namespace onstep {
class PioPulse {
  public:
    ~PioPulse() { end(); }
    PioPulse() = default;
    PioPulse(const PioPulse &) = delete;
    PioPulse &operator=(const PioPulse &) = delete;
    bool begin(int16_t pin);
    void end();
    // Returns the achieved pulses/second, or zero when stopped/uninitialized.
    float setFrequency(float frequency);
    void stop();
    bool ready() const { return pio != nullptr; }
  private:
    PIO pio = nullptr;
    int sm = -1;
    uint offset = 0;
    int16_t pin = -1;
    uint32_t period = 0;
    double clockHz = 0;
};
}
#endif
