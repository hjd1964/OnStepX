// Native TMC integration with OnStepX's existing UART and SPI options.
#pragma once
#include "../../Common.h"
#include "Transport.h"

// The configuration unit is also compiled independently of motor headers.
#ifndef SERIAL_TMC
  #define SERIAL_TMC SoftSerial
#endif
#ifndef SERIAL_TMC_BAUD
  #define SERIAL_TMC_BAUD 115200
#endif
#ifndef SERIAL_TMC_ADDRESS_MAP
  #define SERIAL_TMC_ADDRESS_MAP(axis) (0)
#endif
#ifndef SERIAL_TMC_RX_DISABLE
  #define SERIAL_TMC_RX_DISABLE true
#endif
#ifndef SERIAL_TMC_INVERT
  #define SERIAL_TMC_INVERT OFF
#endif

#if defined(DRIVER_TMC_STEPPER_HW_SPI) && !defined(DRIVER_TMC_HW_SPI)
  #define DRIVER_TMC_HW_SPI
#endif
#ifndef DRIVER_TMC_SPI_BUS
  #ifdef DRIVER_TMC_HW_SPI
    #define DRIVER_TMC_SPI_BUS(axis) (&SPI)
  #else
    #define DRIVER_TMC_SPI_BUS(axis) nullptr
  #endif
#endif
#ifndef DRIVER_TMC_SPI_FREQUENCY
  #define DRIVER_TMC_SPI_FREQUENCY 2000000UL
#endif
#ifndef DRIVER_TMC_SPI_WRITE_ONLY
  #define DRIVER_TMC_SPI_WRITE_ONLY OFF
#endif
#ifndef DRIVER_TMC_UART_WRITE_ONLY
  #define DRIVER_TMC_UART_WRITE_ONLY OFF
#endif
#ifndef DRIVER_TMC_STEPPER_AUTOGRAD
  #define DRIVER_TMC_STEPPER_AUTOGRAD true
#endif

namespace onstep { namespace tmc {
bool beginSpi(SpiTransport &spi, uint8_t axis, int16_t mosi, int16_t sck,
              int16_t cs, int16_t miso, bool datagram20 = false);
} }

#if defined(STEP_DIR_TMC_UART_PRESENT) || defined(SERVO_TMC2209_PRESENT)
  #if !defined(SERIAL_TMC_HARDWARE_UART) && SERIAL_TMC == SoftSerial
    #include <SoftwareSerial.h>
  #endif
namespace onstep { namespace tmc {
class UartConnection {
  public:
    enum class Readback : uint8_t { Configured, Required };
    ~UartConnection();
    bool begin(uint8_t axis, int16_t m0, int16_t m1, int16_t tx, int16_t rx, bool addressable, Readback mode = Readback::Configured);
    void listen();
    UartTransport transport;
  private:
    bool ready = false;
    #if !defined(SERIAL_TMC_HARDWARE_UART) && SERIAL_TMC == SoftSerial
      SoftwareSerial *software = nullptr;
    #endif
};
} }
#endif
