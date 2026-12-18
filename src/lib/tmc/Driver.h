// Uniform motor-facing API; no shared chip register bits.
#pragma once

#include "Transport.h"
#include <math.h>

namespace onstep { namespace tmc {

struct Status {
  bool shortA = false, shortB = false, openA = false, openB = false;
  bool temperatureWarning = false, temperatureShutdown = false, standstill = false;
};

class Driver {
  public:
    virtual ~Driver() {}
    virtual bool begin(Transport &transport) = 0;
    virtual void setMicrosteps(uint16_t subdivisions) = 0;
    virtual void setInterpolation(bool enabled) = 0;
    // All currents are peak milliamps, as in OnStepX configuration.
    virtual void setCurrent(float peak, float holdRatio, float rSense, bool byPot = false) = 0;
    virtual void setStealthChop(bool enabled) = 0;
    virtual void setEnabled(bool enabled) = 0;
    virtual bool readStatus(Status &status) = 0;
    // [改动 2026-12-17 14:05] 读取芯片输入引脚状态（TMC2209 为 IOIN 寄存器），
    // 供上电接线自检确认 STEP/DIR 等信号是否真正到达芯片；不支持或读取失败返回 false。
    virtual bool readInputs(uint32_t &value) { (void)value; return false; }
    virtual bool hasStallGuard() const { return false; }
    virtual bool stallGuardUsesStealthChop() const { return false; }
    virtual void setStallThreshold(uint8_t percent) { (void)percent; }
    virtual bool readStallResult(uint32_t &result) { (void)result; return false; }

    // Optional chip features used by the existing servo drivers.
    virtual void setPwmAutoscale(bool enabled) { (void)enabled; }
    virtual void setPwmAutograd(bool enabled) { (void)enabled; }
    virtual void setPwmOffset(uint8_t offset) { (void)offset; }
    virtual void setPwmGradient(uint8_t gradient) { (void)gradient; }
    virtual void setPwmThreshold(uint32_t threshold) { (void)threshold; }
    virtual bool setDirectMode(bool enabled) { (void)enabled; return false; }
    virtual void setDirectCurrent(int16_t current) { (void)current; }
    virtual bool setVelocityMode() { return false; }
    virtual void setVelocity(int32_t velocity) { (void)velocity; }

    bool canRead() const { return transport && transport->canRead(); }
    // A failed write leaves the hardware configuration uncertain. Only begin()
    // clears this latch, after which the caller must configure the driver again.
    bool hasWriteError() const { return writeError; }

  protected:
    Transport *transport = nullptr;
    void beginTransport(Transport &bus) { transport = &bus; writeError = false; }
    bool write(uint8_t address, uint32_t value) {
      const bool sent = transport && transport->write(address, value);
      if (!sent) writeError = true;
      return sent;
    }
    bool read(uint8_t address, uint32_t &value) { return transport && transport->read(address, value); }
    static uint8_t microstepCode(uint16_t subdivisions) {
      uint8_t code = 0;
      for (uint16_t n = 256; n > subdivisions && code < 8; n >>= 1) code++;
      return code;
    }
    static uint8_t currentCode(float value) {
      if (value < 0) return 0;
      if (value > 31) return 31;
      return (uint8_t)lroundf(value);
    }
    static float ratio(float value) { return value < 0 ? 0 : (value > 1 ? 1 : value); }
  private:
    bool writeError = false;
};

} }

