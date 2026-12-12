// -------------------------------------------------------------------------------------------------
// Pinmap for BIGTREETECH SKR 3 EZ v1.0 (STM32H743VI / STM32H723VG).
// Source: https://github.com/bigtreetech/SKR-3/tree/master/Hardware%20(SKR%203%20EZ)
// See SKR3EZ.md for STM32duino selection, storage, and pending physical validation.
#pragma once

#if defined(STM32H743xx) || defined(STM32H723xx)

#if !defined(ARDUINO_GENERIC_H743VITX) && !defined(ARDUINO_GENERIC_H723VGTX)
  #error "SKR 3 EZ: select Generic H743VITx or Generic H723VGTx to match the fitted chip."
#endif
#if !defined(USBCON) || !defined(USBD_USE_CDC) || defined(DISABLE_GENERIC_SERIALUSB)
  #error "SKR 3 EZ: select USB CDC (generic Serial supersedes U(S)ART)."
#endif
#if VECT_TAB_OFFSET != 0x20000
  #error "SKR 3 EZ: use the supplied SD-bootloader build profile (128 KiB offset)."
#endif
#if defined(STM32H723xx)
  #if !defined(USE_USB_HS) || !defined(USE_USB_HS_IN_FS)
    #error "SKR 3 EZ H723: select USB High Speed in Full Speed mode."
  #endif
#elif defined(USE_USB_HS)
  #error "SKR 3 EZ H743: select Low/Full Speed USB."
#endif

// Private onboard AT24C32 bus; do not redirect HAL_WIRE to SWD pins.
// Intended NV_DEFAULT storage: NV_2432 (fitted 4 KiB EEPROM at 0x50).
#define PINMAP_NV_DRIVER_DEFAULT NV_2432
#define NV_SOFT_I2C_SDA_PIN      PA13
#define NV_SOFT_I2C_SCL_PIN      PA14
#ifndef NV_I2C_ADDRESS
  #define NV_I2C_ADDRESS        0x50
#endif
#if NV_DRIVER != NV_DEFAULT && NV_DRIVER != NV_2432 && NV_DRIVER != NV_AT24C32 && NV_DRIVER != OFF
  #error "SKR 3 EZ onboard EEPROM: select NV_DEFAULT, NV_2432, or NV_AT24C32 (4 KiB)."
#endif

// Native USB CDC. Select USB CDC explicitly in STM32duino; Serial must not name TFT UART1.
#if SERIAL_A_BAUD_DEFAULT != OFF
  #define SERIAL_A              Serial
#endif
// WiFi socket: STM32 RX=PD9 receives ESP TX; STM32 TX=PD8 drives ESP RX.
#if SERIAL_B_BAUD_DEFAULT != OFF
  #define SERIAL_B              HardSerial
  #define SERIAL_B_RX           PD9
  #define SERIAL_B_TX           PD8
#endif
// TFT connector, UART1.
#if SERIAL_C_BAUD_DEFAULT != OFF
  #define SERIAL_C              HardSerial
  #define SERIAL_C_RX           PA10
  #define SERIAL_C_TX           PA9
#endif
#ifndef ADDON_GPIO0_PIN
  #define ADDON_GPIO0_PIN       PB10
#endif
#ifndef ADDON_RESET_PIN
  #define ADDON_RESET_PIN       PC14
#endif

// Low-side MOSFET outputs, not logic-level accessory pins.
#define AUX1_PIN                PB3              // HE0
#define AUX2_PIN                PB4              // HE1
#define AUX3_PIN                PD7              // BED

// Thermistor inputs. Use the 4.7k pullup jumper position for standard NTC thermistors.
#ifndef FEATURE1_TEMPERATURE_PIN
  #define FEATURE1_TEMPERATURE_PIN PA2            // TH0
#endif
#ifndef FEATURE2_TEMPERATURE_PIN
  #define FEATURE2_TEMPERATURE_PIN PA3            // TH1
#endif
#ifndef FOCUSER_TEMPERATURE_PIN
  #define FOCUSER_TEMPERATURE_PIN PA1             // THB
#endif

// Proposed telescope accessory assignments; these need external cabling.
// FAN0/FAN1 are switched-power outputs, not bare LED or logic connections.
#ifndef STATUS_LED_PIN
  #define STATUS_LED_PIN       PB7              // FAN0
#endif
#ifndef MOUNT_LED_PIN
  #define MOUNT_LED_PIN        PB7              // FAN0, shared with status
#endif
#ifndef RETICLE_LED_PIN
  #define RETICLE_LED_PIN      PB6              // FAN1
#endif
#ifdef STATUS_LED_ON_STATE
  #undef STATUS_LED_ON_STATE
#endif
#define STATUS_LED_ON_STATE     HIGH
#ifdef MOUNT_LED_ON_STATE
  #undef MOUNT_LED_ON_STATE
#endif
#define MOUNT_LED_ON_STATE      HIGH
#ifndef STATUS_BUZZER_PIN
  #define STATUS_BUZZER_PIN    PC5              // EXP1 BEEPER signal
#endif
#ifndef PEC_SENSE_PIN
  #define PEC_SENSE_PIN        PC13             // PROBE
#endif
#ifndef PPS_SENSE_PIN
  #define PPS_SENSE_PIN        PC4              // EXP2 SD_DETECT
#endif
#ifndef LIMIT_SENSE_PIN
  #define LIMIT_SENSE_PIN      PC0              // Z-STOP; remove Z-DIAG jumper
#endif

// TMC SPI is a software SPI bus: MOSI=PE13, SCK=PE14, MISO=PE15.
// Select SPI jumpers/module mode; targets TMC2240 and TMC5160.
// Axis1 RA/Azm, X driver socket.
#define AXIS1_ENABLE_PIN        PD6
#define AXIS1_STEP_PIN          PD4
#define AXIS1_DIR_PIN           PD3
#define AXIS1_M0_PIN            PE13
#define AXIS1_M1_PIN            PE14
#define AXIS1_M2_PIN            PD5              // CS
#define AXIS1_M3_PIN            PE15
#ifndef AXIS1_SENSE_HOME_PIN
  #define AXIS1_SENSE_HOME_PIN  PC1              // X-STOP; remove X-DIAG jumper
#endif

// Axis2 Dec/Alt, Y driver socket.
#define AXIS2_ENABLE_PIN        PD1
#define AXIS2_STEP_PIN          PA15
#define AXIS2_DIR_PIN           PA8
#define AXIS2_M0_PIN            PE13
#define AXIS2_M1_PIN            PE14
#define AXIS2_M2_PIN            PD0              // CS
#define AXIS2_M3_PIN            PE15
#ifndef AXIS2_SENSE_HOME_PIN
  #define AXIS2_SENSE_HOME_PIN  PC3_C            // Y-STOP; generic H7 variants name this pad PC3_C
#endif

// Axis3 rotator, Z driver socket. ZAM and ZBM are parallel outputs of this one driver.
#define AXIS3_ENABLE_PIN        PE0
#define AXIS3_STEP_PIN          PE2
#define AXIS3_DIR_PIN           PE3
#define AXIS3_M0_PIN            PE13
#define AXIS3_M1_PIN            PE14
#define AXIS3_M2_PIN            PE1              // CS
#define AXIS3_M3_PIN            PE15

// Axis4 focuser1, E0 driver socket.
#define AXIS4_ENABLE_PIN        PC7
#define AXIS4_STEP_PIN          PD15
#define AXIS4_DIR_PIN           PD14
#define AXIS4_M0_PIN            PE13
#define AXIS4_M1_PIN            PE14
#define AXIS4_M2_PIN            PC6              // CS
#define AXIS4_M3_PIN            PE15

// Axis5 focuser2, E1 driver socket.
#define AXIS5_ENABLE_PIN        PD13
#define AXIS5_STEP_PIN          PD11
#define AXIS5_DIR_PIN           PD10
#define AXIS5_M0_PIN            PE13
#define AXIS5_M1_PIN            PE14
#define AXIS5_M2_PIN            PD12             // CS
#define AXIS5_M3_PIN            PE15

// Proposed ST4 wiring on EXP1; no display may share these connections.
#define ST4_RA_W_PIN            PE12
#define ST4_DEC_S_PIN           PE11
#define ST4_DEC_N_PIN           PE10
#define ST4_RA_E_PIN            PE9

// PA13/PA14 are the onboard AT24C32 software-I2C bus, shared with SWD.
// Do not use the PA13 status LED: that would conflict with EEPROM SDA.
// CAN PB8/PB9 and the remaining display/WiFi/SD connections are left unassigned.

#else
  #error "SKR 3 EZ requires STM32H743 or STM32H723; match the fitted processor."
#endif
