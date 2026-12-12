// Shared no-hold Si7021/HTU21D temperature and humidity acquisition.
#pragma once
#include "../Environment.h"
namespace onstep { namespace environment {
class Si7021 {
  public:
    using Read = bool (*)(void *, uint8_t *, uint8_t);
    using Write = bool (*)(void *, const uint8_t *, uint8_t);
    using Wait = void (*)(unsigned long);
    enum class Result : uint8_t { Pending, Ready, Failed };
    Si7021(void *bus, Read read, Write write, Wait wait) : bus(bus), readBytes(read), writeBytes(write), wait(wait) {}
    static constexpr Capabilities capabilities() { return capability(Metric::Temperature) | capability(Metric::Humidity); }
    bool begin();
    bool start(Metric metric);
    Result poll(Sample &sample);
    bool isBusy() const { return measuring; }
  private:
    bool readConfiguration(uint8_t &value);
    static uint8_t checksum(const uint8_t *data);
    void *bus;
    Read readBytes;
    Write writeBytes;
    Wait wait;
    bool initialized = false, measuring = false;
    Metric metric = Metric::Temperature;
    uint32_t startedAt = 0;
};
} }
