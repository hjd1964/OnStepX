// Four-wire SPI transport, with hardware transactions or software mode 3.
#pragma once
#include "Environment.h"
#include <SPI.h>

namespace onstep { namespace environment {

template <class Sensor>
class Bosch280Spi : public Sensor {
  public:
    using Wait = typename Sensor::Wait;
    Bosch280Spi(SPIClass &spi, int16_t cs, Wait wait) :
      Sensor(this, read, write, wait), spi(&spi), cs(cs) {}
    Bosch280Spi(int16_t cs, int16_t mosi, int16_t miso, int16_t sck, Wait wait) :
      Sensor(this, read, write, wait), cs(cs), mosi(mosi), miso(miso), sck(sck) {}
    bool begin() {
      if (cs < 0 || (!spi && (mosi < 0 || miso < 0 || sck < 0))) return false;
      digitalWrite(cs, HIGH);
      pinMode(cs, OUTPUT);
      if (spi) spi->begin();
      else {
        digitalWrite(sck, HIGH);
        pinMode(sck, OUTPUT);
        digitalWrite(mosi, LOW);
        pinMode(mosi, OUTPUT);
        pinMode(miso, INPUT);
      }
      return Sensor::begin();
    }

  private:
    void select() {
      if (spi) spi->beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE3));
      digitalWrite(cs, LOW);
    }
    void deselect() {
      digitalWrite(cs, HIGH);
      if (spi) spi->endTransaction();
    }
    uint8_t transfer(uint8_t value) {
      if (spi) return spi->transfer(value);
      uint8_t received = 0;
      for (uint8_t mask = 0x80; mask; mask >>= 1) {
        digitalWrite(sck, LOW);
        digitalWrite(mosi, (value & mask) ? HIGH : LOW);
        delayMicroseconds(1);
        digitalWrite(sck, HIGH);
        received = (uint8_t)((received << 1) | (digitalRead(miso) ? 1 : 0));
        delayMicroseconds(1);
      }
      return received;
    }
    static bool read(void *context, uint8_t reg, uint8_t *data, uint8_t length) {
      Bosch280Spi &device = *static_cast<Bosch280Spi *>(context);
      device.select();
      device.transfer(reg | 0x80);
      for (uint8_t i = 0; i < length; i++) data[i] = device.transfer(0);
      device.deselect();
      return true;
    }
    static bool write(void *context, uint8_t reg, uint8_t value) {
      Bosch280Spi &device = *static_cast<Bosch280Spi *>(context);
      device.select();
      device.transfer(reg & 0x7F);
      device.transfer(value);
      device.deselect();
      return true;
    }
    SPIClass *spi = nullptr;
    int16_t cs, mosi = -1, miso = -1, sck = -1;
};

} }
