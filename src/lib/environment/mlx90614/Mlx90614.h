// Read-only MLX90614 object-temperature acquisition with SMBus PEC checking.
#pragma once
#include "../Environment.h"
namespace onstep { namespace environment {
class Mlx90614 {
  public:
    using Read = bool (*)(void *, uint8_t, uint8_t, uint8_t *);
    Mlx90614(void *bus, Read read) : bus(bus), readFrame(read) {}
    static constexpr Capabilities capabilities() { return capability(Metric::SkyTemperature); }
    bool begin(uint8_t address = 0x5A);
    bool readSample(Sample &sample);
  private:
    bool readWord(uint8_t command, uint16_t &value);
    void *bus;
    Read readFrame;
    uint8_t address = 0x5A;
    bool initialized = false;
};
} }
