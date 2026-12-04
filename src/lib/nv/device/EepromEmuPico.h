// Arduino-Pico RP2040/RP2350 flash EEPROM emulation
#pragma once

#include "NvDeviceBase.h"

#if (!defined(ARDUINO_ARCH_RP2040) && !defined(ARDUINO_ARCH_RP2350)) || defined(__MBED__)
  #error "NV_PICO requires Earle Philhower's Arduino-Pico RP2040/RP2350 core."
#endif

#include <EEPROM.h> // bundled with Arduino-Pico: https://github.com/earlephilhower/arduino-pico/tree/master/libraries/EEPROM

class NvDeviceEepromEmuPico : public NvDevice {
public:
  bool init() override {
    VLF("MSG: NvDevice, using 4KB flash EEPROM via Arduino-Pico core library");
    EEPROM.begin(sizeBytes());
    // begin() returns void; use the const accessor to avoid dirtying the buffer.
    return EEPROM.length() == sizeBytes() && EEPROM.getConstDataPtr() != nullptr;
  }

  uint32_t sizeBytes() const override { return 4096u; }
  Endurance endurance() const override { return Endurance::Low; }

  IoStatus read(uint16_t addr, void* dst, uint16_t len) override {
    if (!dst || (uint32_t)addr + len > sizeBytes()) return IoStatus::OutOfRange;
    uint8_t* out = (uint8_t*)dst;
    for (uint16_t i = 0; i < len; i++) out[i] = EEPROM.read((int)(addr + i));
    return IoStatus::Ok;
  }

  IoStatus write(uint16_t addr, const void* src, uint16_t len) override {
    if (!src || (uint32_t)addr + len > sizeBytes()) return IoStatus::OutOfRange;
    if (!isWritable()) return IoStatus::ReadOnly;
    const uint8_t* in = (const uint8_t*)src;
    for (uint16_t i = 0; i < len; i++) EEPROM.write((int)(addr + i), in[i]);
    return IoStatus::Ok;
  }

  bool hasCommit() const override { return true; }
  IoStatus commit() override {
    VLF("MSG: Nv, commit");
    return EEPROM.commit() ? IoStatus::Ok : IoStatus::IoError;
  }
  bool commitDone() const override { return true; } // synchronous in Arduino-Pico
};
