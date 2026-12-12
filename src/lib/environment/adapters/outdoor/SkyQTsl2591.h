// -----------------------------------------------------------------------------------------------------------------
// gets sky brightness in mag/arc-sec^2
#pragma once

#include "../../../../Common.h"
#include "../../Selection.h"

#if defined(WEATHER_SENSOR_SKYQ_TSL2591) && WEATHER_SENSOR_SKYQ_TSL2591 != OFF

class Tsl2591w {
  public:
    enum class DarkCalibration : uint8_t { Idle, Running, Complete, Failed };
    struct Calibration {
      float darkChannel0 = 0; // Counts normalized to High gain / 100 ms.
      float darkChannel1 = 0;
      float zeroPoint = 0;
    };
    using CalibrationSaver = bool (*)(const Calibration &);
    bool init();
    void poll();
    // Cover the sensor before starting. Sixteen fixed-exposure dark frames are
    // acquired asynchronously; getDarkCalibration() reports completion/failure.
    bool startDarkCalibration();
    DarkCalibration getDarkCalibration() const { return darkCalibration; }
    uint8_t getDarkCalibrationSamples() const { return darkSamples; }
    // Assign a known or estimated magnitude to the latest valid sky reading.
    // Uncover and allow a new sky acquisition after changing dark calibration.
    bool calibrateSky(float referenceMagnitude);
    Calibration getCalibration() const { return calibration; }
    bool isActive() const { return active; }
    // Application-owned persistence keeps the sensor library independent of NV.
    // A failed save rejects a new calibration and preserves the previous one.
    void setCalibrationSaver(CalibrationSaver saver) { saveCalibration = saver; }
    bool restoreCalibration(const Calibration &saved);

  private:
    bool launch();
    void pollDarkCalibration();
    bool active = false;

    bool acquiring = false;
    uint32_t nextStartAt = 0;
    uint32_t acquisitionStartedAt = 0;
    uint8_t sensitivity = 8, attempts = 0;
    Calibration calibration;
    CalibrationSaver saveCalibration = nullptr;
    DarkCalibration darkCalibration = DarkCalibration::Idle;
    uint8_t darkSamples = 0;
    double darkSum0 = 0, darkSum1 = 0;
    float lastWhiteIrradiance = NAN;
    uint32_t lastCapturedAt = 0;
};

extern Tsl2591w tsl2591w;

#endif
