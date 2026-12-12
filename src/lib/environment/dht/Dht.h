// DHT pulse-frame decoder; GPIO and scheduling are separate.
#pragma once
#include "../Environment.h"
#include "DhtTypes.h"
#ifndef IRAM_ATTR
  #define IRAM_ATTR
#endif
namespace onstep { namespace environment {
class Dht {
  public:
    enum class Result : uint8_t { Pending, Ready, Failed };
    static constexpr Capabilities capabilities() { return capability(Metric::Temperature) | capability(Metric::Humidity); }
    bool begin(uint8_t model);
    bool start(uint32_t nowMicros);
    void IRAM_ATTR edge(bool high, uint32_t atMicros);
    bool IRAM_ATTR pending() const { return phase >= AwaitResponse && phase <= DataHigh; }
    Result finish(Sample &sample, uint32_t nowMicros, uint32_t nowMillis);
  private:
    enum Phase : uint8_t { Idle, AwaitResponse, ResponseLow, ResponseHigh, DataLow, DataHigh, Complete, Failed };
    uint8_t model = 0;
    volatile uint8_t phase = Idle, bits = 0, frame[5] = {};
    uint32_t startedAt = 0;
    volatile uint32_t edgeAt = 0, completedAt = 0;
};
} }
