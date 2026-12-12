// Channel mapping shared by environment sources in either application.
#pragma once
#include "../../Common.h"
#include "../analog/Analog.h"
namespace onstep { namespace environment {
inline int senseInputPin(int channel) {
  switch (channel) {
    #ifdef SENSE1_PIN
      case 1: return SENSE1_PIN;
    #endif
    #ifdef SENSE2_PIN
      case 2: return SENSE2_PIN;
    #endif
    #ifdef SENSE3_PIN
      case 3: return SENSE3_PIN;
    #endif
    #ifdef SENSE4_PIN
      case 4: return SENSE4_PIN;
    #endif
    #ifdef SENSE5_PIN
      case 5: return SENSE5_PIN;
    #endif
    #ifdef SENSE6_PIN
      case 6: return SENSE6_PIN;
    #endif
    #ifdef SENSE7_PIN
      case 7: return SENSE7_PIN;
    #endif
    #ifdef SENSE8_PIN
      case 8: return SENSE8_PIN;
    #endif
    default: return OFF;
  }
}
// Match OCS channel settings; other applications may provide just the pin.
inline int senseInputInit(int channel) {
  (void)channel;
  #ifdef SENSE1_INIT
    if (channel == 1) return SENSE1_INIT;
  #endif
  #ifdef SENSE2_INIT
    if (channel == 2) return SENSE2_INIT;
  #endif
  #ifdef SENSE3_INIT
    if (channel == 3) return SENSE3_INIT;
  #endif
  #ifdef SENSE4_INIT
    if (channel == 4) return SENSE4_INIT;
  #endif
  #ifdef SENSE5_INIT
    if (channel == 5) return SENSE5_INIT;
  #endif
  #ifdef SENSE6_INIT
    if (channel == 6) return SENSE6_INIT;
  #endif
  #ifdef SENSE7_INIT
    if (channel == 7) return SENSE7_INIT;
  #endif
  #ifdef SENSE8_INIT
    if (channel == 8) return SENSE8_INIT;
  #endif
  return INPUT_PULLUP;
}
inline int32_t senseInputTrigger(int channel) {
  (void)channel;
  #ifdef SENSE1_ON_STATE
    if (channel == 1) return SENSE1_ON_STATE;
  #endif
  #ifdef SENSE2_ON_STATE
    if (channel == 2) return SENSE2_ON_STATE;
  #endif
  #ifdef SENSE3_ON_STATE
    if (channel == 3) return SENSE3_ON_STATE;
  #endif
  #ifdef SENSE4_ON_STATE
    if (channel == 4) return SENSE4_ON_STATE;
  #endif
  #ifdef SENSE5_ON_STATE
    if (channel == 5) return SENSE5_ON_STATE;
  #endif
  #ifdef SENSE6_ON_STATE
    if (channel == 6) return SENSE6_ON_STATE;
  #endif
  #ifdef SENSE7_ON_STATE
    if (channel == 7) return SENSE7_ON_STATE;
  #endif
  #ifdef SENSE8_ON_STATE
    if (channel == 8) return SENSE8_ON_STATE;
  #endif
  return LOW;
}
inline int analogInputPin(int channel) {
  switch (channel) {
    #ifdef ASENSE1_PIN
      case 1: return ASENSE1_PIN;
    #endif
    #ifdef ASENSE2_PIN
      case 2: return ASENSE2_PIN;
    #endif
    #ifdef ASENSE3_PIN
      case 3: return ASENSE3_PIN;
    #endif
    #ifdef ASENSE4_PIN
      case 4: return ASENSE4_PIN;
    #endif
    #ifdef ASENSE5_PIN
      case 5: return ASENSE5_PIN;
    #endif
    #ifdef ASENSE6_PIN
      case 6: return ASENSE6_PIN;
    #endif
    #ifdef ASENSE7_PIN
      case 7: return ASENSE7_PIN;
    #endif
    #ifdef ASENSE8_PIN
      case 8: return ASENSE8_PIN;
    #endif
    #ifdef ASENSE9_PIN
      case 9: return ASENSE9_PIN;
    #endif
    #ifdef ASENSE10_PIN
      case 10: return ASENSE10_PIN;
    #endif
    #ifdef ASENSE11_PIN
      case 11: return ASENSE11_PIN;
    #endif
    #ifdef ASENSE12_PIN
      case 12: return ASENSE12_PIN;
    #endif
    #ifdef ASENSE13_PIN
      case 13: return ASENSE13_PIN;
    #endif
    #ifdef ASENSE14_PIN
      case 14: return ASENSE14_PIN;
    #endif
    #ifdef ASENSE15_PIN
      case 15: return ASENSE15_PIN;
    #endif
    #ifdef ASENSE16_PIN
      case 16: return ASENSE16_PIN;
    #endif
    default: return OFF;
  }
}
inline float readAnalogInput(int channel) {
  const int pin = analogInputPin(channel);
  return pin < 0 ? NAN : analog.readV(pin)/HAL_VCC;
}
} }
