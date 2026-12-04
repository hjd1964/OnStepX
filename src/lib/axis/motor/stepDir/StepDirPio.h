// -----------------------------------------------------------------------------------
// RP2040/RP2350 PIO step/dir motor. The existing timer-based StepDirMotor is independent.
#pragma once

#include "../../../../Common.h"

#if defined(STEP_DIR_MOTOR_PRESENT) && STEP_DIR_PIO == ON

#include "StepDir.h"
#include <hardware/pio.h>

class StepDirPioMotor : public Motor {
  public:
    StepDirPioMotor(uint8_t axisNumber, int8_t reverse, const StepDirPins *pins, StepDirDriver *driver);
    bool init() override;
    void enable(bool state) override;
    void setReverse(bool state) override;
    void setSynchronized(bool state) override;
    void setFrequencySteps(float frequency) override;
    float getFrequencySteps() override;
    float getFrequencyStepsMax() override;
    void setFrequencyMax(float frequency) override { driver->setFrequencyMax(frequency); }
    void setSlewing(bool state) override;
    int getStepsPerStepSlewing() override { return driver->getMicrostepRatio(); }
    int getSequencerSteps() override { return driver->getMicrostepMode(); }
    DriverStatus getDriverStatus() override;
    bool isStalled(double axisPosition = NAN) override;
    bool getStallGuardTelemetry(char *reply, size_t size) override { return driver->getStallGuardTelemetry(reply, size); }
    void calibrateDriver() override;
    void poll() override;
    const char* name() override;
    void inhibitDriverEnable() { driverEnableInhibited = true; }
    void useDefaults() { driver->useDefaults(); }
    uint8_t getParameterCount() override { return Motor::getParameterCount() + driver->getParameterCount(); }
    AxisParameter* getParameter(uint8_t number) override {
      return number > Motor::getParameterCount() ? driver->getParameter(number - Motor::getParameterCount()) : Motor::getParameter(number);
    }
    bool parameterIsValid(AxisParameter *parameter, bool next = false) override {
      return Motor::parameterIsValid(parameter, next) && driver->parameterIsValid(parameter, next);
    }

    // Called by a shared PIO IRQ and a 1 ms software task, always on the init() core.
    static void irqHandler();
    void service();

    StepDirDriver *driver;
    const StepDirPins *Pins;

  protected:
    void synchronizePosition() override;
    void beginCoordinateChange() override;
    void endCoordinateChange() override;

  private:
    bool claimResources();
    void releaseResources();
    void stopGenerator();
    void latchFault();
    void refill();
    void changeMicrosteps(int size);
    void setHardwareEnable(bool state);
    uint64_t minimumPeriodSubMicros() const;

    PIO pio = nullptr;
    int pulseSm = -1, countSm = -1;
    uint pulseOffset = 0, countOffset = 0;
    uint8_t taskHandle = 0;
    volatile uint32_t lastCounter = 0;
    volatile uint32_t pendingPulses = 0;
    volatile uint32_t queuedPulses = 0;
    volatile uint32_t electricalSteps = 0;
    volatile uint32_t lastCommandMicros = 0;
    int pulseDirection = 0;
    int pulseSize = 1;
    bool backlashSegment = false;
    volatile bool running = false;
    volatile bool refreshing = false;
    volatile bool changingMode = false;
    volatile bool faulted = false;
    bool driverEnableInhibited = false;
    volatile uint8_t changeDepth = 0;
    uint8_t initCore = 0;
    volatile float requestedFrequency = 0;
    double pioHz = 8000000.0;
    uint32_t highTicks = 16;
    uint64_t periodSubMicros = 0;
    uint64_t nextPulseSubMicros = 0;
    double frameError = 0;
};

#endif
