// Private, single-master EEPROM bus. Implements the Wire calls used by 24xxI2C.h.
// Lines are only driven LOW; INPUT_PULLUP releases them and supplies a weak pullup.
#pragma once
#include <Arduino.h>

class NvSoftwareI2C {
public:
  NvSoftwareI2C(int sda, int scl) : sda_(sda), scl_(scl) {}

  void begin() {
    active_ = false;
    error_ = 0;
    rxCount_ = rxOffset_ = 0;
    release_(sda_);
    release_(scl_);
    delayMicroseconds(halfPeriodUs_);
    // Recover a slave left transmitting by a reset during an EEPROM read.
    for (uint8_t i = 0; i < 9 && digitalRead(sda_) == LOW; ++i) {
      clockLow_();
      if (!clockHigh_()) { stop_(); return; }
    }
    stop_();
  }

  void beginTransmission(uint8_t address) {
    error_ = 0;
    if (!start_()) { error_ = 4; return; }
    if (!send_((uint8_t)(address << 1))) error_ = error_ ? error_ : 2;
  }

  size_t write(uint8_t value) {
    if (error_ || !active_) return 0;
    if (!send_(value)) { if (!error_) error_ = 3; return 0; }
    return 1;
  }

  uint8_t endTransmission(bool sendStop = true) {
    if (sendStop || error_) stop_();
    return error_;
  }

  uint8_t requestFrom(int address, int count) {
    rxCount_ = rxOffset_ = 0;
    error_ = 0;
    if (count <= 0 || count > (int)sizeof(rx_) || address < 0 || address > 127) {
      error_ = 4;
      stop_();
      return 0;
    }
    if (!start_() || !send_((uint8_t)((address << 1) | 1))) {
      if (!error_) error_ = 2;
      stop_();
      return 0;
    }
    for (int i = 0; i < count; ++i) {
      uint8_t value = 0;
      if (!receive_(value, i + 1 < count)) break;
      rx_[rxCount_++] = value;
    }
    stop_();
    if (error_) rxCount_ = 0;
    return rxCount_;
  }

  int available() const { return rxCount_ - rxOffset_; }
  int read() { return available() ? rx_[rxOffset_++] : -1; }

private:
  static constexpr uint32_t halfPeriodUs_ = 10;  // <=50 kHz, short onboard bus
  static constexpr uint32_t stretchTimeoutUs_ = 1000;

  void release_(int pin) { pinMode(pin, INPUT_PULLUP); }
  void low_(int pin) {
    digitalWrite(pin, LOW);  // set the latch before enabling the output
    pinMode(pin, OUTPUT);
  }
  void clockLow_() { low_(scl_); delayMicroseconds(halfPeriodUs_); }
  bool clockHigh_() {
    release_(scl_);
    const uint32_t start = micros();
    while (digitalRead(scl_) == LOW) {
      if ((uint32_t)(micros() - start) >= stretchTimeoutUs_) {
        error_ = 4;
        return false;
      }
    }
    delayMicroseconds(halfPeriodUs_);
    return true;
  }
  bool start_() {
    release_(sda_);
    if (!clockHigh_() || digitalRead(sda_) == LOW) { error_ = 4; return false; }
    low_(sda_);
    delayMicroseconds(halfPeriodUs_);
    clockLow_();
    active_ = true;
    return true;
  }
  void stop_() {
    clockLow_();
    low_(sda_);
    clockHigh_();
    release_(sda_);
    delayMicroseconds(halfPeriodUs_);
    active_ = false;
    if (digitalRead(sda_) == LOW) error_ = 4;
  }
  bool send_(uint8_t value) {
    for (uint8_t mask = 0x80; mask; mask >>= 1) {
      if (value & mask) release_(sda_); else low_(sda_);
      if (!clockHigh_()) return false;
      clockLow_();
    }
    release_(sda_);
    if (!clockHigh_()) return false;
    const bool ack = digitalRead(sda_) == LOW;
    clockLow_();
    return ack;
  }
  bool receive_(uint8_t& value, bool ack) {
    release_(sda_);
    for (uint8_t i = 0; i < 8; ++i) {
      if (!clockHigh_()) return false;
      value = (uint8_t)((value << 1) | (digitalRead(sda_) != LOW));
      clockLow_();
    }
    if (ack) low_(sda_); else release_(sda_);
    if (!clockHigh_()) return false;
    clockLow_();
    release_(sda_);
    return true;
  }

  int sda_, scl_;
  uint8_t error_ = 0, rxCount_ = 0, rxOffset_ = 0;
  uint8_t rx_[32] = {};
  bool active_ = false;
};
