// Platform setup ------------------------------------------------------------------------------------
#pragma once

// This is for fast processors with hardware FP
#define HAL_FAST_PROCESSOR

// Base rate for critical task timing (0.0095s = 0.14", 0.2 sec/day)
#define HAL_FRACTIONAL_SEC 105.2631579F

// Analog read and write
#ifndef HAL_VCC
  #define HAL_VCC 3.3F
#endif
#ifndef ANALOG_READ_RANGE
  #define ANALOG_READ_RANGE 1023
#endif
#ifndef ANALOG_WRITE_RANGE
  #define ANALOG_WRITE_RANGE 255
#endif
#ifndef ANALOG_WRITE_FREQUENCY
  #define ANALOG_WRITE_FREQUENCY 1000U
#endif

// Use one shared PWM configuration, set before any pins are attached.
inline void analogWriteResolution(uint8_t bits) { analogWriteResolution(0, bits); }
inline void analogWriteFrequency(uint32_t hz) { analogWriteFrequency(0, hz); }

#if defined(HAL_ALLOW_GLOBAL_PWM_RECONFIG) && HAL_ALLOW_GLOBAL_PWM_RECONFIG
  #error "ESP32 3.x PWM settings can only be changed at startup."
#endif

// analog read/write capabilities
#define HAL_HAS_PER_PIN_PWM_RESOLUTION 0
#define HAL_HAS_PER_PIN_PWM_FREQUENCY 0
#define HAL_HAS_GLOBAL_PWM_RESOLUTION 1
#define HAL_HAS_GLOBAL_PWM_FREQUENCY 1
#define HAL_PWM_HZ_MAX 200000U

#define HAL_HAS_GLOBAL_ADC_RESOLUTION 1

#define HAL_PWM_BITS_MAX 16
#define HAL_ADC_BITS_MAX 12

// Lower limit (fastest) step rate in us for this platform (in SQW mode) and width of step pulse
#if CAN_PLUS != OFF
  #define HAL_MAXRATE_LOWER_LIMIT 60
#else
  #define HAL_MAXRATE_LOWER_LIMIT 40
#endif
#define HAL_PULSE_WIDTH 200 // in ns, measured 1/18/22 (ESP32 v2.0.0)

// New symbol for the default I2C port -------------------------------------------------------------
#include <Wire.h>
#ifndef HAL_WIRE
  #define HAL_WIRE Wire
#endif
#ifndef HAL_WIRE_CLOCK
  #define HAL_WIRE_CLOCK 100000
#endif

// Non-volatile storage ----------------------------------------------------------------------------
#if NV_DRIVER == NV_DEFAULT
  #undef NV_DRIVER
  #define NV_DRIVER NV_ESP
#endif

//--------------------------------------------------------------------------------------------------
// Internal MCU temperature (in degrees C)
// Correction for ESP32's internal temperture sensor
#ifndef INTERNAL_TEMP_CORRECTION
  #define INTERNAL_TEMP_CORRECTION 0
#endif
#define HAL_TEMP() ( temperatureRead() + INTERNAL_TEMP_CORRECTION )

//--------------------------------------------------------------------------------------------------
// General purpose initialize for HAL, optionally also early init of SERIAL_SIP/PIP or SERIAL_BT
#ifndef SERIAL_BT_MODE
  #define SERIAL_BT_MODE OFF
#endif
#if SERIAL_BT_MODE != OFF
  #include <BluetoothSerial.h>
  extern BluetoothSerial bluetoothSerial;
  #define SERIAL_BT bluetoothSerial
#endif
#if SERIAL_BT_MODE == SLAVE
  #ifdef SERIAL_BT_PASSKEY
    #define SERIAL_BT_BEGIN() if (strlen(SERIAL_BT_PASSKEY) != 0) SERIAL_BT.setPin(SERIAL_BT_PASSKEY, strlen(SERIAL_BT_PASSKEY)); SERIAL_BT.begin(SERIAL_BT_NAME)
  #else
    #define SERIAL_BT_BEGIN() SERIAL_BT.begin(SERIAL_BT_NAME)
  #endif
#else
  #define SERIAL_BT_BEGIN()
#endif

//--------------------------------------------------------------------------------------------------
// General purpose initialize for HAL

#define HAL_INIT() { \
  SERIAL_BT_BEGIN(); \
  HAL_FAST_TICKS_INIT(); \
}

// MCU reset
#define HAL_RESET() ESP.restart()

//---------------------------------------------------------------------------------------------------
// Misc. includes to support this processor's operation
