#include "Transport.h"

namespace onstep { namespace tmc {

bool SpiTransport::begin(int16_t mosi, int16_t sck, int16_t cs, int16_t miso,
                         SPIClass *hardware, uint32_t frequency, bool datagram20) {
  ready = false;
  if (cs < 0 || (!hardware && (mosi < 0 || sck < 0)) || frequency == 0) return false;
  this->mosi = mosi;
  this->sck = sck;
  this->cs = cs;
  this->miso = miso;
  this->hardware = hardware;
  this->frequency = frequency;
  shortFrame = datagram20;
  digitalWrite(cs, HIGH);
  pinMode(cs, OUTPUT);
  if (hardware) hardware->begin();
  else {
    digitalWrite(sck, HIGH);
    pinMode(sck, OUTPUT);
    digitalWrite(mosi, LOW);
    pinMode(mosi, OUTPUT);
    if (miso >= 0) pinMode(miso, INPUT_PULLUP);
  }
  ready = true;
  return true;
}

void SpiTransport::select() {
  if (hardware) hardware->beginTransaction(SPISettings(frequency, MSBFIRST, SPI_MODE3));
  else digitalWrite(sck, HIGH);
  digitalWrite(cs, LOW);
  delayMicroseconds(1);
}

void SpiTransport::deselect() {
  digitalWrite(cs, HIGH);
  delayMicroseconds(1);
  if (hardware) hardware->endTransaction();
}

uint8_t SpiTransport::transfer(uint8_t value) {
  if (hardware) return hardware->transfer(value);
  uint8_t reply = 0;
  for (uint8_t mask = 0x80; mask; mask >>= 1) {
    digitalWrite(sck, LOW);
    digitalWrite(mosi, (value & mask) ? HIGH : LOW);
    delayMicroseconds(1);
    digitalWrite(sck, HIGH);
    reply = (reply << 1) | (miso >= 0 && digitalRead(miso) ? 1 : 0);
    delayMicroseconds(1);
  }
  return reply;
}

uint32_t SpiTransport::frame(uint8_t address, uint32_t value) {
  uint32_t reply = 0;
  select();
  if (shortFrame) {
    // TMC2660: transmit 20 bits in the low bits of a 24-clock transfer.
    const uint32_t packet = ((uint32_t)(address & 7) << 17) | (value & 0x1FFFF);
    reply = transfer(packet >> 16);
    reply = (reply << 8) | transfer(packet >> 8);
    reply = (reply << 8) | transfer(packet);
    reply >>= 4;
  } else {
    transfer(address);
    for (int8_t shift = 24; shift >= 0; shift -= 8)
      reply = (reply << 8) | transfer(value >> shift);
  }
  deselect();
  return reply;
}

bool SpiTransport::write(uint8_t address, uint32_t value) {
  if (!ready) return false;
  frame(shortFrame ? address : (address | 0x80), value);
  return true;
}

bool SpiTransport::read(uint8_t address, uint32_t &value) {
  if (!canRead()) return false;
  if (shortFrame) return false; // TMC2660 uses exchange(), not register reads.
  frame(address & 0x7F, 0);    // response is pipelined by one datagram
  value = frame(address & 0x7F, 0);
  return true;
}

uint8_t UartTransport::crc(const uint8_t *bytes, uint8_t length) {
  uint8_t result = 0;
  for (uint8_t i = 0; i < length; i++) {
    uint8_t byte = bytes[i];
    for (uint8_t bit = 0; bit < 8; bit++) {
      const bool feedback = ((result >> 7) ^ byte) & 1;
      result <<= 1;
      if (feedback) result ^= 0x07;
      byte >>= 1;
    }
  }
  return result;
}

bool SpiTransport::exchange(uint8_t address, uint32_t outgoing, uint32_t &reply) {
  if (!canRead() || !shortFrame) return false;
  frame(address, outgoing);
  reply = frame(address, outgoing);
  return true;
}

bool UartTransport::begin(Stream &serial, uint32_t baud, uint8_t address, bool readback) {
  this->serial = nullptr;
  this->readback = false;
  if (!baud || address > 3) return false;
  this->serial = &serial;
  this->baud = baud;
  slave = address;
  this->readback = readback;
  return true;
}

bool UartTransport::write(uint8_t address, uint32_t value) {
  if (!serial) return false;
  const uint8_t reg = address | 0x80;
  uint8_t packet[8] = {0x05, slave, reg, (uint8_t)(value >> 24), (uint8_t)(value >> 16),
                       (uint8_t)(value >> 8), (uint8_t)value, 0};
  packet[7] = crc(packet, 7);
  if (serial->write(packet, sizeof(packet)) != sizeof(packet)) return false;
  // Also works for software streams whose flush() discards receive data.
  serial->flush();
  // Preserve the inter-command timing from the modified legacy TMC2209 driver.
  delayMicroseconds((16000000UL + baud - 1) / baud);
  return true;
}

bool UartTransport::read(uint8_t address, uint32_t &value) {
  diagnostics = ReadDiagnostics{};
  diagnostics.node = slave;
  diagnostics.reg = address & 0x7F;
  if (!canRead()) { diagnostics.result = ReadResult::Unavailable; return false; }
  const uint32_t started = micros();
  diagnostics.attempts = 1;
  const bool success = readDatagram(address, value);
  diagnostics.elapsed = micros() - started;
  return success;
}

const char *UartTransport::lastReadResultName() const {
  switch (diagnostics.result) {
    case ReadResult::Success: return "valid reply";
    case ReadResult::Unavailable: return "no RX";
    case ReadResult::DrainLimit: return "RX drain limit";
    case ReadResult::WriteFailed: return "request write failed";
    case ReadResult::ReplyTimeout: return "reply timeout";
    default: return "not read";
  }
}

bool UartTransport::readDatagram(uint8_t address, uint32_t &value) {
  diagnostics.tailSize = 0;
  // Discard old echoes/replies before this request. Bound the byte count,
  // not elapsed time: motor interrupts can delay draining a normal backlog.
  const uint16_t drainLimit = 1024;
  while (serial->available()) {
    if (diagnostics.discarded >= drainLimit) {
      diagnostics.result = ReadResult::DrainLimit;
      return false;
    }
    if (serial->read() < 0) break;
    diagnostics.discarded++;
  }
  uint8_t request[4] = {0x05, slave, (uint8_t)(address & 0x7F), 0};
  request[3] = crc(request, 3);
  if (serial->write(request, sizeof(request)) != sizeof(request)) {
    diagnostics.result = ReadResult::WriteFailed;
    return false;
  }

  // Scan through local echo and noise. Accept only a complete, addressed,
  // CRC-checked reply; failed reads never masquerade as zero register values.
  uint8_t reply[8] = {};
  uint8_t count = 0;
  const uint32_t started = micros();
  const uint32_t timeout = 10000UL + 200000000UL / baud;
  while ((uint32_t)(micros() - started) < timeout) {
    if (!serial->available()) { delayMicroseconds(10); continue; }
    const int byte = serial->read();
    if (byte < 0) continue;
    if (diagnostics.received < 65535) diagnostics.received++;
    if (count == sizeof(reply)) {
      for (uint8_t i = 1; i < sizeof(reply); i++) reply[i - 1] = reply[i];
      count--;
    }
    reply[count++] = byte;
    if (count != sizeof(reply) || reply[0] != 0x05 || reply[1] != 0xFF ||
        reply[2] != (address & 0x7F)) continue;
    if (reply[7] != crc(reply, 7)) {
      if (diagnostics.crcErrors < 65535) diagnostics.crcErrors++;
      continue;
    }
    value = ((uint32_t)reply[3] << 24) | ((uint32_t)reply[4] << 16) |
            ((uint32_t)reply[5] << 8) | reply[6];
    // The node still drives PDN_UART for four bit times after its last stop
    // bit. Leave margin, as the old driver did, before any node transmits again.
    delayMicroseconds((32000000UL + baud - 1) / baud);
    diagnostics.result = ReadResult::Success;
    diagnostics.value = value;
    return true;
  }
  diagnostics.result = ReadResult::ReplyTimeout;
  diagnostics.tailSize = count;
  for (uint8_t i = 0; i < count; i++) diagnostics.tail[i] = reply[i];
  return false;
}

} }

