// TSL2591 sky-quality source, serviced in short OnTask callbacks.
#include "SkyQTsl2591.h"
#include "../../Source.h"
#if WEATHER_SENSOR_SKYQ_TSL2591 != OFF
#include "../../../tasks/OnTask.h"
#include "../../tsl2591/Tsl2591Wire.h"
using namespace onstep::environment;
#ifndef WEATHER_SKY_QUAL_ZERO
  #define WEATHER_SKY_QUAL_ZERO 0.0F
#endif
#ifndef WEATHER_SKY_QUAL_SCALE
  #define WEATHER_SKY_QUAL_SCALE 1.0F
#endif
#ifndef WEATHER_SKY_QUAL_DARK_CH0
  #define WEATHER_SKY_QUAL_DARK_CH0 0.0F
#endif
#ifndef WEATHER_SKY_QUAL_DARK_CH1
  #define WEATHER_SKY_QUAL_DARK_CH1 0.0F
#endif
static Source sourceSkyQTsl2591Outdoor(Slot::Outdoor, capability(Metric::SkyQuality), "AMS TSL2591");
static Tsl2591Wire tsl2591Sensor(HAL_WIRE);
void tsl2591Wrapper() { tsl2591w.poll(); }

// Approximate readings of DS000338 v3-00 Figure 14, normalized to 25 C.
// The -10 C point is our estimate extending the 5..25 C slopes, rounded to
// three decimals. Clamp finite temperatures to -10..50 C. These are typical
// response factors plus a cold estimate, not guaranteed sensor trims.
static double tsl2591TemperatureResponse(float temperature, bool infrared) {
  if (!isfinite(temperature)) return 1.0;
  if (temperature < -10.0F) temperature = -10.0F;
  if (temperature > 50.0F) temperature = 50.0F;
  const float temperatures[] = {-10.0F, 5.0F, 25.0F, 50.0F};
  const double ch0[] = {0.970, 0.983, 1.000, 1.017};
  const double ch1[] = {1.070, 1.040, 1.000, 0.952};
  uint8_t upper = 1;
  while (upper < 3 && temperature > temperatures[upper]) upper++;
  const double fraction = (temperature - temperatures[upper - 1])/
                          (temperatures[upper] - temperatures[upper - 1]);
  const double *response = infrared ? ch1 : ch0;
  return response[upper - 1] + fraction*(response[upper] - response[upper - 1]);
}

// Our two-source estimate, derived from DS000338 v3-00 ALS Characteristics.
// Normalize both channels to High gain / 100 ms, then solve the two response
// equations for white-LED-equivalent irradiance W and 850 nm irradiance I:
//   C0 = 264.1 W + 257.5 I; C1 = 34.9 W + 154.1 I (uW/cm^2).
// This is an approximate spectral model, not a lux or absolute sky calibration.
static float estimateWhiteIrradiance(const Tsl2591::Reading &adcReading, float temperature,
                                    float dark0, float dark1) {
  const uint8_t gain = (uint8_t)adcReading.gain;
  if (gain > 3 || adcReading.integrationMs < 100 || adcReading.integrationMs > 600 ||
      adcReading.integrationMs%100 != 0 || adcReading.saturated ||
      !isfinite(dark0) || !isfinite(dark1) || dark0 < 0 || dark1 < 0) return NAN;
  const double gain0[] = {1.0, 24.5, 400.0, 9200.0};
  const double gain1[] = {1.0, 24.5, 400.0, 9900.0};
  double c0 = adcReading.channel0*40000.0/(gain0[gain]*adcReading.integrationMs) - dark0;
  double c1 = adcReading.channel1*40000.0/(gain1[gain]*adcReading.integrationMs) - dark1;
  // Subtract the electronic/dark signal before optical temperature correction.
  // Negative residual counts contain no measured light; do not amplify them.
  if (c0 < 0) c0 = 0;
  if (c1 < 0) c1 = 0;
  c0 /= tsl2591TemperatureResponse(temperature, false);
  c1 /= tsl2591TemperatureResponse(temperature, true);
  // Integer-scaled response coefficients avoid rounding the two reference
  // spectra differently, particularly when an IR-only signal cancels to zero.
  const double whiteIrradiance = 10.0*(1541.0*c0 - 2575.0*c1)/(2641.0*1541.0 - 349.0*2575.0);
  return isfinite(whiteIrradiance) && whiteIrradiance > 0 ? (float)whiteIrradiance : NAN;
}
static float skyMagnitudeFromFlux(float whiteIrradiance, float zeroPoint) {
  const float scale = WEATHER_SKY_QUAL_SCALE;
  if (!isfinite(whiteIrradiance) || whiteIrradiance <= 0 || !isfinite(scale) || scale <= 0) return NAN;
  // Instrumental magnitude relative to 1 uW/cm^2. ZERO supplies the measured
  // optical zero point required to report an estimated mag/arcsec^2 value.
  // Add logarithms rather than multiplying first: valid finite scales can
  // otherwise overflow or underflow the flux even when its magnitude fits.
  const float magnitude = zeroPoint - 2.5F*(log10f(whiteIrradiance) + log10f(scale));
  return isfinite(magnitude) ? magnitude : NAN;
}
static float estimateSkyMagnitude(const Tsl2591::Reading &adcReading, float temperature = NAN,
                                  float dark0 = WEATHER_SKY_QUAL_DARK_CH0,
                                  float dark1 = WEATHER_SKY_QUAL_DARK_CH1,
                                  float zeroPoint = WEATHER_SKY_QUAL_ZERO, float *whiteIrradiance = nullptr) {
  const float flux = estimateWhiteIrradiance(adcReading, temperature, dark0, dark1);
  if (whiteIrradiance) *whiteIrradiance = flux;
  return skyMagnitudeFromFlux(flux, zeroPoint);
}

bool Tsl2591w::init() {
  if (active) return true;
  if (!sourceSkyQTsl2591Outdoor.available()) return false;
  if (!isfinite((float)WEATHER_SKY_QUAL_ZERO) || !isfinite((float)WEATHER_SKY_QUAL_SCALE) ||
      (float)WEATHER_SKY_QUAL_SCALE <= 0 ||
      !isfinite((float)WEATHER_SKY_QUAL_DARK_CH0) || (float)WEATHER_SKY_QUAL_DARK_CH0 < 0 ||
      !isfinite((float)WEATHER_SKY_QUAL_DARK_CH1) || (float)WEATHER_SKY_QUAL_DARK_CH1 < 0) return false;
  HAL_WIRE.begin();
  #ifdef HAL_WIRE_CLOCK
    HAL_WIRE.setClock(HAL_WIRE_CLOCK);
  #endif
  const bool found = tsl2591Sensor.begin(WEATHER_SENSOR_SKYQ_TSL2591);
  #ifdef HAL_WIRE_RESET_AFTER_CONNECT
    HAL_WIRE.end();
    HAL_WIRE.begin();
  #endif
  #ifdef HAL_WIRE_CLOCK
    HAL_WIRE.setClock(HAL_WIRE_CLOCK);
  #endif
  if (!found) { DLF("WRN: Tsl2591w.init(), TSL2591 not found or invalid calibration"); return false; }
  if (!tasks.add(25, 0, true, 7, tsl2591Wrapper, "weaTsl")) {
    DLF("WRN: Tsl2591w.init(), monitor task failed"); return false;
  }
  sourceSkyQTsl2591Outdoor.attach();
  calibration.darkChannel0 = WEATHER_SKY_QUAL_DARK_CH0;
  calibration.darkChannel1 = WEATHER_SKY_QUAL_DARK_CH1;
  calibration.zeroPoint = WEATHER_SKY_QUAL_ZERO;
  nextStartAt = (uint32_t)millis();
  active = true;
  return true;
}
bool Tsl2591w::startDarkCalibration() {
  if (!active || darkCalibration == DarkCalibration::Running) return false;
  const bool stopped = tsl2591Sensor.stop();
  acquiring = false;
  lastWhiteIrradiance = NAN;
  darkSamples = 0;
  darkSum0 = darkSum1 = 0;
  sourceSkyQTsl2591Outdoor.publish(Metric::SkyQuality, NAN);
  if (!stopped) {
    darkCalibration = DarkCalibration::Failed;
    nextStartAt = (uint32_t)millis() + 30000UL;
    return false;
  }
  acquisitionStartedAt = (uint32_t)millis();
  darkCalibration = DarkCalibration::Running;
  return true;
}
void Tsl2591w::pollDarkCalibration() {
  const uint32_t now = (uint32_t)millis();
  bool failed = now - acquisitionStartedAt >= 20000UL;
  if (!failed && !acquiring) {
    acquiring = tsl2591Sensor.start(Tsl2591::Gain::Maximum, 600);
    if (acquiring) return;
    failed = true;
  }
  if (!failed) {
    Tsl2591::Reading dark;
    const auto result = tsl2591Sensor.poll(dark);
    if (result == Tsl2591::Result::Pending) return;
    acquiring = false;
    failed = result == Tsl2591::Result::Failed || dark.saturated;
    if (!failed) {
      darkSum0 += dark.channel0*40000.0/(9200.0*600.0);
      darkSum1 += dark.channel1*40000.0/(9900.0*600.0);
      if (++darkSamples < 16) return;
      Calibration updated = calibration;
      updated.darkChannel0 = (float)(darkSum0/16.0);
      updated.darkChannel1 = (float)(darkSum1/16.0);
      failed = saveCalibration && !saveCalibration(updated);
      if (!failed) { calibration = updated; darkCalibration = DarkCalibration::Complete; }
    }
  }
  if (failed) { tsl2591Sensor.stop(); darkCalibration = DarkCalibration::Failed; }
  acquiring = false;
  // A covered reading cannot become the sky reference. Wait one ordinary
  // interval before acquiring sky again, giving the user time to uncover it.
  nextStartAt = now + 30000UL;
}
bool Tsl2591w::calibrateSky(float referenceMagnitude) {
  if (!active || darkCalibration == DarkCalibration::Running ||
      !isfinite(referenceMagnitude) || !isfinite(lastWhiteIrradiance) ||
      !isfinite(environment.getSkyQuality())) return false;
  const float instrumental = skyMagnitudeFromFlux(lastWhiteIrradiance, 0);
  const float zeroPoint = referenceMagnitude - instrumental;
  if (!isfinite(instrumental) || !isfinite(zeroPoint)) return false;
  Calibration updated = calibration;
  updated.zeroPoint = zeroPoint;
  if (saveCalibration && !saveCalibration(updated)) return false;
  calibration = updated;
  // Reinterpret this sample without making its acquisition timestamp newer.
  sourceSkyQTsl2591Outdoor.publish(Metric::SkyQuality, referenceMagnitude, lastCapturedAt);
  return true;
}
bool Tsl2591w::restoreCalibration(const Calibration &saved) {
  if (!active || darkCalibration == DarkCalibration::Running ||
      !isfinite(saved.darkChannel0) || saved.darkChannel0 < 0 ||
      !isfinite(saved.darkChannel1) || saved.darkChannel1 < 0 || !isfinite(saved.zeroPoint)) return false;
  calibration = saved;
  lastWhiteIrradiance = NAN;
  sourceSkyQTsl2591Outdoor.publish(Metric::SkyQuality, NAN);
  return true;
}
bool Tsl2591w::launch() {
  attempts++;
  return tsl2591Sensor.start((Tsl2591::Gain)(sensitivity/6), (uint16_t)((sensitivity%6 + 1)*100));
}
void Tsl2591w::poll() {
  if (!active) return;
  if (darkCalibration == DarkCalibration::Running) { pollDarkCalibration(); return; }
  const uint32_t now = (uint32_t)millis();
  if (!acquiring) {
    if ((int32_t)(now - nextStartAt) < 0) return;
    nextStartAt = now + 30000UL;
    acquisitionStartedAt = now;
    attempts = 0;
    acquiring = launch();
    if (!acquiring) { lastWhiteIrradiance = NAN; sourceSkyQTsl2591Outdoor.publish(Metric::SkyQuality, NAN); }
    return;
  }
  if (now - acquisitionStartedAt >= 20000UL) {
    tsl2591Sensor.stop();
    acquiring = false;
    lastWhiteIrradiance = NAN;
    sourceSkyQTsl2591Outdoor.publish(Metric::SkyQuality, NAN);
    return;
  }
  Tsl2591::Reading adcReading;
  const auto result = tsl2591Sensor.poll(adcReading);
  if (result == Tsl2591::Result::Pending) return;
  acquiring = false;
  if (result == Tsl2591::Result::Failed) {
    lastWhiteIrradiance = NAN;
    sourceSkyQTsl2591Outdoor.publish(Metric::SkyQuality, NAN);
    return;
  }
  const uint8_t exposure = sensitivity;
  // Our exposure policy keeps the larger channel between 1/8 and 3/4 of the
  // ADC range. Either channel can limit headroom; low IR alone is not darkness.
  const uint16_t peak = adcReading.channel0 > adcReading.channel1 ? adcReading.channel0 : adcReading.channel1;
  const uint16_t limit = adcReading.integrationMs == 100 ? 36863 : 65535;
  if (peak > (uint32_t)limit*3/4 && sensitivity > 0) sensitivity--;
  else if (peak < limit/8 && sensitivity < 23) sensitivity++;
  if (adcReading.channel0 == 0 || adcReading.saturated) {
    lastWhiteIrradiance = NAN;
    if (sensitivity != exposure && attempts < 24 && launch()) { acquiring = true; return; }
    sourceSkyQTsl2591Outdoor.publish(Metric::SkyQuality, NAN);
    return;
  }
  const float magnitude = estimateSkyMagnitude(adcReading, environment.getTemperature(),
    calibration.darkChannel0, calibration.darkChannel1, calibration.zeroPoint, &lastWhiteIrradiance);
  lastCapturedAt = adcReading.capturedAt;
  sourceSkyQTsl2591Outdoor.publish(Metric::SkyQuality,
    magnitude, lastCapturedAt);
}
Tsl2591w tsl2591w;
#endif
