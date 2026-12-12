// TMC stepper servo using a PIO STEP source and a normal direction GPIO.
#pragma once
#include "../TmcServoDriver.h"

#ifdef SERVO_TMC_PIO_PRESENT
#if defined(__MBED__) || !(defined(ARDUINO_ARCH_RP2040) || defined(ARDUINO_ARCH_RP2350))
  #error "SERVO_TMC2240_PIO/SERVO_TMC5160_PIO require the Arduino-Pico RP2040/RP2350 core."
#else
#include "../TmcNative.h"
#include "../../../../../pulse/PioPulse.h"

class ServoTmcPio : public TmcServoDriver {
  public:
    ServoTmcPio(uint8_t axisNumber, const ServoPins *pins, const ServoSettings *settings,
                float countsToStepsRatio, int16_t microsteps, int16_t current, int8_t decay, int8_t decaySlewing);
    bool init(bool reverse) override;
    void enable(bool state) override;
    float setMotorVelocity(float velocity) override;
    void calibrateDriver() override;
  protected:
    virtual onstep::tmc::Driver &chip() = 0;
    virtual void configureChip() {}
    virtual bool checkInterface(onstep::tmc::Transport &bus) { (void)bus; return true; }
  private:
    void readStatus() override;
    void stopOutput();
    onstep::tmc::SpiTransport spi;
    onstep::PioPulse pulse;
    bool initialized = false, outputReverse = false;
};
#endif
#endif
