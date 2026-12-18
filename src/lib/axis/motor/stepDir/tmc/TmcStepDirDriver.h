// -----------------------------------------------------------------------------------
// axis step/dir motor driver
#pragma once

#include "../StepDirDriver.h"
#include "../../../../tmc/Config.h"
#include "../../../../tmc/Driver.h"

#ifdef STEP_DIR_MOTOR_PRESENT

class TmcStepDirDriver : public StepDirDriver {
  public:
    TmcStepDirDriver(uint8_t axisNumber, const StepDirDriverPins *Pins, const StepDirDriverSettings *Settings,
                     int16_t currentHold, int16_t currentRun, int16_t currentSlewing, int8_t intpol);

    // set up driver
    virtual bool init();

    // check if axis parameter is valid
    bool parameterIsValid(AxisParameter* parameter, bool next = false);

    void modeMicrostepTracking() override;
    int modeMicrostepSlewing() override;
    void modeDecayTracking() override;
    void modeDecaySlewing() override;
    bool enable(bool state) override;
    void calibrateDriver() override;

    // [改动 2026-12-17 14:05] 回读原生 TMC 芯片 IOIN（TMC2209 用于 STEP/DIR 走线自检）
    bool readInputs(uint32_t &value) override;

  protected:
    void setNativeDriver(onstep::tmc::Driver &chip, bool uart, bool addressable);
    bool initNative();
    void readStatus() override;
    void listenNative();
    onstep::tmc::Driver *nativeChip = nullptr;
    onstep::tmc::SpiTransport nativeSpi;
    #if defined(STEP_DIR_TMC_UART_PRESENT) || defined(SERVO_TMC2209_PRESENT)
      onstep::tmc::UartConnection nativeSerial;
    #endif
    bool nativeUart = false, nativeAddressable = true, nativeInitialized = false;

    // driver current control
    bool currentByPot = false;
    float rSense = 0.11F;
    int16_t currentMax = 0;

    float iHold, iRun, iGoto, iHoldRatio;

    // runtime adjustable settings
    AxisParameter currentHold    = {NAN, NAN, NAN, 0, 20000, AXP_INTEGER, AXPN_CURRENT_HOLD};
    AxisParameter currentRun     = {NAN, NAN, NAN, 0, 20000, AXP_INTEGER, AXPN_CURRENT_RUN};
    AxisParameter currentSlewing = {NAN, NAN, NAN, 0, 20000, AXP_INTEGER, AXPN_CURRENT_GOTO};
    AxisParameter intpol         = {NAN, NAN, NAN, -2, -1, AXP_BOOLEAN, AXPN_INTERPOLATE};
};

#endif
