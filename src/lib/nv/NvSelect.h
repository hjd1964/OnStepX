// Resolve storage after the HAL and pinmap have supplied their defaults.
#pragma once

#ifndef NV_DRIVER
  #error "NV_DRIVER must be defined before selecting storage"
#endif

#if NV_DRIVER == NV_DEFAULT
  #undef NV_DRIVER
  #if defined(PINMAP_NV_DRIVER_DEFAULT)
    #define NV_DRIVER PINMAP_NV_DRIVER_DEFAULT
  #elif defined(HAL_NV_DRIVER_DEFAULT)
    #define NV_DRIVER HAL_NV_DRIVER_DEFAULT
    #ifdef HAL_NV_E2END_DEFAULT
      #undef E2END
      #define E2END HAL_NV_E2END_DEFAULT
    #endif
  #else
    // A ZS-042 RTC/EEPROM module is the fallback for platforms without storage.
    #define NV_DRIVER NV_AT24C32
  #endif
#endif

#if NV_DRIVER == NV_DEFAULT
  #error "The selected storage default must name a concrete NV driver"
#endif
