#include "Config.h"
#include "../gpioEx/GpioEx.h"

namespace onstep { namespace tmc {
bool beginSpi(SpiTransport &spi, uint8_t axis, int16_t mosi, int16_t sck,
              int16_t cs, int16_t miso, bool datagram20) {
  (void)axis;
  static bool prepared = false;
  if (!prepared) {
    // Deselect every configured SPI socket before the first clock transition.
    #if (AXIS1_DRIVER_MODEL >= TMC_DRIVER_FIRST && AXIS1_DRIVER_MODEL < TMC_UART_DRIVER_FIRST) || AXIS1_DRIVER_MODEL == TMC2240 || AXIS1_DRIVER_MODEL == SERVO_TMC2130_DC || AXIS1_DRIVER_MODEL == SERVO_TMC5160_DC || AXIS1_DRIVER_MODEL == SERVO_TMC5160 || AXIS1_DRIVER_MODEL == SERVO_TMC2240_PIO || AXIS1_DRIVER_MODEL == SERVO_TMC5160_PIO
      pinModeEx2(AXIS1_M2_PIN, OUTPUT, HIGH);
    #endif
    #if (AXIS2_DRIVER_MODEL >= TMC_DRIVER_FIRST && AXIS2_DRIVER_MODEL < TMC_UART_DRIVER_FIRST) || AXIS2_DRIVER_MODEL == TMC2240 || AXIS2_DRIVER_MODEL == SERVO_TMC2130_DC || AXIS2_DRIVER_MODEL == SERVO_TMC5160_DC || AXIS2_DRIVER_MODEL == SERVO_TMC5160 || AXIS2_DRIVER_MODEL == SERVO_TMC2240_PIO || AXIS2_DRIVER_MODEL == SERVO_TMC5160_PIO
      pinModeEx2(AXIS2_M2_PIN, OUTPUT, HIGH);
    #endif
    #if (AXIS3_DRIVER_MODEL >= TMC_DRIVER_FIRST && AXIS3_DRIVER_MODEL < TMC_UART_DRIVER_FIRST) || AXIS3_DRIVER_MODEL == TMC2240 || AXIS3_DRIVER_MODEL == SERVO_TMC2130_DC || AXIS3_DRIVER_MODEL == SERVO_TMC5160_DC || AXIS3_DRIVER_MODEL == SERVO_TMC5160 || AXIS3_DRIVER_MODEL == SERVO_TMC2240_PIO || AXIS3_DRIVER_MODEL == SERVO_TMC5160_PIO
      pinModeEx2(AXIS3_M2_PIN, OUTPUT, HIGH);
    #endif
    #if (AXIS4_DRIVER_MODEL >= TMC_DRIVER_FIRST && AXIS4_DRIVER_MODEL < TMC_UART_DRIVER_FIRST) || AXIS4_DRIVER_MODEL == TMC2240 || AXIS4_DRIVER_MODEL == SERVO_TMC2130_DC || AXIS4_DRIVER_MODEL == SERVO_TMC5160_DC || AXIS4_DRIVER_MODEL == SERVO_TMC5160 || AXIS4_DRIVER_MODEL == SERVO_TMC2240_PIO || AXIS4_DRIVER_MODEL == SERVO_TMC5160_PIO
      pinModeEx2(AXIS4_M2_PIN, OUTPUT, HIGH);
    #endif
    #if (AXIS5_DRIVER_MODEL >= TMC_DRIVER_FIRST && AXIS5_DRIVER_MODEL < TMC_UART_DRIVER_FIRST) || AXIS5_DRIVER_MODEL == TMC2240 || AXIS5_DRIVER_MODEL == SERVO_TMC2130_DC || AXIS5_DRIVER_MODEL == SERVO_TMC5160_DC || AXIS5_DRIVER_MODEL == SERVO_TMC5160 || AXIS5_DRIVER_MODEL == SERVO_TMC2240_PIO || AXIS5_DRIVER_MODEL == SERVO_TMC5160_PIO
      pinModeEx2(AXIS5_M2_PIN, OUTPUT, HIGH);
    #endif
    #if (AXIS6_DRIVER_MODEL >= TMC_DRIVER_FIRST && AXIS6_DRIVER_MODEL < TMC_UART_DRIVER_FIRST) || AXIS6_DRIVER_MODEL == TMC2240 || AXIS6_DRIVER_MODEL == SERVO_TMC2130_DC || AXIS6_DRIVER_MODEL == SERVO_TMC5160_DC || AXIS6_DRIVER_MODEL == SERVO_TMC5160 || AXIS6_DRIVER_MODEL == SERVO_TMC2240_PIO || AXIS6_DRIVER_MODEL == SERVO_TMC5160_PIO
      pinModeEx2(AXIS6_M2_PIN, OUTPUT, HIGH);
    #endif
    #if (AXIS7_DRIVER_MODEL >= TMC_DRIVER_FIRST && AXIS7_DRIVER_MODEL < TMC_UART_DRIVER_FIRST) || AXIS7_DRIVER_MODEL == TMC2240 || AXIS7_DRIVER_MODEL == SERVO_TMC2130_DC || AXIS7_DRIVER_MODEL == SERVO_TMC5160_DC || AXIS7_DRIVER_MODEL == SERVO_TMC5160 || AXIS7_DRIVER_MODEL == SERVO_TMC2240_PIO || AXIS7_DRIVER_MODEL == SERVO_TMC5160_PIO
      pinModeEx2(AXIS7_M2_PIN, OUTPUT, HIGH);
    #endif
    #if (AXIS8_DRIVER_MODEL >= TMC_DRIVER_FIRST && AXIS8_DRIVER_MODEL < TMC_UART_DRIVER_FIRST) || AXIS8_DRIVER_MODEL == TMC2240 || AXIS8_DRIVER_MODEL == SERVO_TMC2130_DC || AXIS8_DRIVER_MODEL == SERVO_TMC5160_DC || AXIS8_DRIVER_MODEL == SERVO_TMC5160 || AXIS8_DRIVER_MODEL == SERVO_TMC2240_PIO || AXIS8_DRIVER_MODEL == SERVO_TMC5160_PIO
      pinModeEx2(AXIS8_M2_PIN, OUTPUT, HIGH);
    #endif
    #if (AXIS9_DRIVER_MODEL >= TMC_DRIVER_FIRST && AXIS9_DRIVER_MODEL < TMC_UART_DRIVER_FIRST) || AXIS9_DRIVER_MODEL == TMC2240 || AXIS9_DRIVER_MODEL == SERVO_TMC2130_DC || AXIS9_DRIVER_MODEL == SERVO_TMC5160_DC || AXIS9_DRIVER_MODEL == SERVO_TMC5160 || AXIS9_DRIVER_MODEL == SERVO_TMC2240_PIO || AXIS9_DRIVER_MODEL == SERVO_TMC5160_PIO
      pinModeEx2(AXIS9_M2_PIN, OUTPUT, HIGH);
    #endif
    prepared = true;
  }
  return spi.begin(mosi, sck, cs, DRIVER_TMC_SPI_WRITE_ONLY == ON ? OFF : miso,
                   DRIVER_TMC_SPI_BUS(axis), DRIVER_TMC_SPI_FREQUENCY, datagram20);
}
} }

#if defined(STEP_DIR_TMC_UART_PRESENT) || defined(SERVO_TMC2209_PRESENT)
namespace onstep { namespace tmc {
UartConnection::~UartConnection() {
  #if !defined(SERIAL_TMC_HARDWARE_UART) && SERIAL_TMC == SoftSerial
    delete software;
  #endif
}

bool UartConnection::begin(uint8_t axis, int16_t m0, int16_t m1, int16_t tx, int16_t rx, bool addressable, Readback mode) {
  (void)axis; (void)tx; (void)rx; (void)mode;
  if (ready) return true;
  const int address = addressable ? SERIAL_TMC_ADDRESS_MAP(axis - 1) : 0;
  if (address < 0 || address > 3) return false;
  #if defined(SERIAL_TMC_HARDWARE_UART) || SERIAL_TMC != SoftSerial
    #if defined(SERIAL_TMC_TX) && SERIAL_TMC_TX == OFF
      return false;
    #endif
    #if defined(DEDICATED_MODE_PINS)
      pinModeEx2(m0, OUTPUT, address & 1);
      pinModeEx2(m1, OUTPUT, (address >> 1) & 1);
    #else
      pinModeEx2(m0, OUTPUT, addressable ? HIGH : LOW);
      pinModeEx2(m1, OUTPUT, addressable ? HIGH : LOW);
    #endif
    #if SERIAL_TMC == HardSerial
      static HardwareSerial port(SERIAL_TMC_RX, SERIAL_TMC_TX);
    #else
      auto &port = SERIAL_TMC;
    #endif
    static bool initialized = false;
    if (!initialized) {
      #if defined(SERIAL_TMC_RX) && SERIAL_TMC_RX != OFF
        pinModeEx(SERIAL_TMC_RX, INPUT_PULLUP);
      #endif
      #if (defined(ARDUINO_ARCH_RP2040) || defined(ARDUINO_ARCH_RP2350)) && !defined(__MBED__)
        #ifndef SERIAL_TMC_RXTX_SET
          #ifdef SERIAL_TMC_RX
            if (!port.setRX(SERIAL_TMC_RX == OFF ? UART_PIN_NOT_DEFINED : SERIAL_TMC_RX)) return false;
          #endif
          #ifdef SERIAL_TMC_TX
            if (!port.setTX(SERIAL_TMC_TX)) return false;
          #endif
        #endif
        port.setInvertRX(SERIAL_TMC_INVERT == ON);
        port.setInvertTX(SERIAL_TMC_INVERT == ON);
        port.begin(SERIAL_TMC_BAUD);
      #elif defined(ESP32)
        #if defined(SERIAL_TMC_RX) && defined(SERIAL_TMC_TX) && !defined(SERIAL_TMC_RXTX_SET)
          port.begin(SERIAL_TMC_BAUD, SERIAL_8N1, SERIAL_TMC_RX, SERIAL_TMC_TX, SERIAL_TMC_INVERT == ON);
        #else
          port.begin(SERIAL_TMC_BAUD, SERIAL_8N1, -1, -1, SERIAL_TMC_INVERT == ON);
        #endif
        // Requests/replies are only 4/8 bytes. Do not leave their delivery to
        // the default high-baud 120-byte FIFO threshold and idle timeout.
        #if DRIVER_TMC_UART_WRITE_ONLY != ON
          port.setRxFIFOFull(4);
          port.setRxTimeout(1);
        #endif
      #else
        port.begin(SERIAL_TMC_BAUD);
      #endif
      initialized = true;
    }
    bool readback = DRIVER_TMC_UART_WRITE_ONLY != ON;
    #if defined(SERIAL_TMC_RX) && SERIAL_TMC_RX == OFF
      readback = false;
    #endif
    ready = transport.begin(port, SERIAL_TMC_BAUD, address, readback);
  #else
    if (tx < 0) return false;
    pinModeEx2(m0, OUTPUT, address & 1);
    pinModeEx2(m1, OUTPUT, (address >> 1) & 1);
    if ((mode != Readback::Required && SERIAL_TMC_RX_DISABLE) || DRIVER_TMC_UART_WRITE_ONLY == ON) rx = OFF;
    if (!software) software = new SoftwareSerial(rx, tx, SERIAL_TMC_INVERT == ON);
    if (!software) return false;
    software->begin(SERIAL_TMC_BAUD);
    ready = transport.begin(*software, SERIAL_TMC_BAUD, address, rx >= 0);
  #endif
  return ready;
}

void UartConnection::listen() {
  #if !defined(SERIAL_TMC_HARDWARE_UART) && SERIAL_TMC == SoftSerial
    if (software && transport.canRead()) software->listen();
  #endif
}
} }
#endif
