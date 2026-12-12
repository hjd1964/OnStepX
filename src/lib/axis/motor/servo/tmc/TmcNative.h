#pragma once
#include "../../../../tmc/Config.h"
#include "../../../../tmc/Driver.h"
#include "../../Drivers.h"

inline bool nativeTmcReadStatus(DriverStatus &status, onstep::tmc::Driver &driver, bool bothPhases = true) {
  onstep::tmc::Status next;
  status.communicationError = driver.hasWriteError() || !driver.readStatus(next);
  if (status.communicationError) return false;
  status.outputA.shortToGround = next.shortA;
  status.outputA.openLoad = next.openA;
  status.outputB.shortToGround = bothPhases && next.shortB;
  status.outputB.openLoad = bothPhases && next.openB;
  status.overTemperatureWarning = next.temperatureWarning;
  status.overTemperature = next.temperatureShutdown;
  status.standstill = next.standstill;
  return true;
}

inline bool nativeTmcEnable(DriverStatus &status, onstep::tmc::Driver &driver, bool state) {
  driver.setEnabled(state);
  if (!driver.hasWriteError()) return true;
  driver.setEnabled(false);
  status.communicationError = true;
  return false;
}
