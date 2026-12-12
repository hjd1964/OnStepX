// Register framing only. Chip register addresses and bit layouts live in each driver.
#pragma once

#include <Arduino.h>
#include <SPI.h>

namespace onstep { namespace tmc {

class Transport {
  public:
    virtual ~Transport() {}
    virtual bool write(uint8_t address, uint32_t value) = 0;
    virtual bool read(uint8_t address, uint32_t &value) = 0;
    virtual bool canRead() const = 0;
    virtual bool exchange(uint8_t address, uint32_t outgoing, uint32_t &reply) {
      (void)address; (void)outgoing; (void)reply; return false;
    }
};

class SpiTransport : public Transport {
  public:
    // Hardware SPI uses the selected bus's configured pins. MISO < 0 disables reads.
    bool begin(int16_t mosi, int16_t sck, int16_t cs, int16_t miso,
               SPIClass *hardware = nullptr, uint32_t frequency = 2000000, bool datagram20 = false);
    bool write(uint8_t address, uint32_t value) override;
    bool read(uint8_t address, uint32_t &value) override;
    bool canRead() const override { return ready && miso >= 0; }
    bool exchange(uint8_t address, uint32_t outgoing, uint32_t &reply) override;

  private:
    void select();
    void deselect();
    uint8_t transfer(uint8_t value);
    uint32_t frame(uint8_t address, uint32_t value);
    SPIClass *hardware = nullptr;
    int16_t mosi = -1, sck = -1, cs = -1, miso = -1;
    uint32_t frequency = 2000000;
    bool shortFrame = false, ready = false;
};

class UartTransport : public Transport {
  public:
    enum class ReadResult : uint8_t { NotRead, Success, Unavailable, DrainLimit, WriteFailed, ReplyTimeout };
    struct ReadDiagnostics {
      ReadResult result = ReadResult::NotRead;
      uint8_t node = 0, reg = 0, attempts = 0, tailSize = 0, tail[8] = {};
      uint16_t received = 0, discarded = 0, crcErrors = 0;
      uint32_t elapsed = 0, value = 0;
    };
    const ReadDiagnostics &lastRead() const { return diagnostics; }
    const char *lastReadResultName() const;
    bool begin(Stream &serial, uint32_t baud, uint8_t address, bool readback);
    bool write(uint8_t address, uint32_t value) override;
    bool read(uint8_t address, uint32_t &value) override;
    bool canRead() const override { return serial && readback; }
    static uint8_t crc(const uint8_t *bytes, uint8_t length);

  private:
    bool readDatagram(uint8_t address, uint32_t &value);
    ReadDiagnostics diagnostics;
    Stream *serial = nullptr;
    uint32_t baud = 115200;
    uint8_t slave = 0;
    bool readback = false;
};

} }

