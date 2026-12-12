#include "Ds3231Rtc.h"

namespace onstep { namespace rtc {
namespace {
constexpr uint8_t ADDRESS = 0x68;
constexpr uint8_t REG_TIME = 0x00;
constexpr uint8_t REG_CONTROL = 0x0E;
constexpr uint8_t REG_STATUS = 0x0F;
constexpr uint8_t OSCILLATOR_DISABLE = 0x80;
constexpr uint8_t OSCILLATOR_STOPPED = 0x80;
constexpr uint8_t BATTERY_SQUARE_WAVE = 0x40;
constexpr uint8_t RATE_SELECT = 0x18;
constexpr uint8_t INTERRUPT_CONTROL = 0x04;
constexpr uint8_t ALARM_FLAGS = 0x03;
constexpr uint8_t ALARM_INTERRUPTS = 0x03;

bool decodeBcd(uint8_t value, int &decoded) {
  if ((value & 15) > 9 || (value >> 4) > 9) return false;
  decoded = (value >> 4) * 10 + (value & 15);
  return true;
}

uint8_t encodeBcd(int value) {
  return (uint8_t)((value / 10) * 16 + value % 10);
}

bool leapYear(int year) {
  return year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
}

// 1 = Monday, matching the previous RTC implementation.
uint8_t dayOfWeek(const DateTime &dateTime) {
  static const uint8_t monthOffset[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
  const int year = dateTime.year - (dateTime.month < 3 ? 1 : 0);
  const int sundayZero = (year + year / 4 - year / 100 + year / 400 +
                         monthOffset[dateTime.month - 1] + dateTime.day) % 7;
  return sundayZero == 0 ? 7 : sundayZero;
}
}

bool Ds3231Rtc::readBytes(uint8_t reg, uint8_t *data, uint8_t length) {
  wire.beginTransmission(ADDRESS);
  const bool queued = wire.write(reg) == 1;
  const uint8_t result = wire.endTransmission();
  if (!queued || result != 0) return false;
  if (wire.requestFrom((int)ADDRESS, (int)length) != length) return false;
  for (uint8_t i = 0; i < length; i++) {
    const int value = wire.read();
    if (value < 0) return false;
    data[i] = (uint8_t)value;
  }
  return true;
}

bool Ds3231Rtc::writeBytes(uint8_t reg, const uint8_t *data, uint8_t length) {
  wire.beginTransmission(ADDRESS);
  const bool queued = wire.write(reg) == 1 && wire.write(data, length) == length;
  // Always finish the transaction: some cores hold a bus lock until this call.
  const uint8_t result = wire.endTransmission();
  return queued && result == 0;
}

bool Ds3231Rtc::begin() {
  uint8_t control;
  if (!readBytes(REG_CONTROL, &control, 1)) return false;
  if (control & OSCILLATOR_DISABLE) {
    control &= (uint8_t)~OSCILLATOR_DISABLE;
    if (!writeBytes(REG_CONTROL, &control, 1)) return false;
    if (!readBytes(REG_CONTROL, &control, 1)) return false;
  }
  return (control & OSCILLATOR_DISABLE) == 0;
}

bool Ds3231Rtc::validDateTime(const DateTime &dateTime) {
  // Two-digit year plus the century bit, with 2000 as the base century.
  if (dateTime.year < 2000 || dateTime.year > 2199 ||
      dateTime.month < 1 || dateTime.month > 12 || dateTime.day < 1 ||
      dateTime.hour < 0 || dateTime.hour > 23 ||
      dateTime.minute < 0 || dateTime.minute > 59 ||
      dateTime.second < 0 || dateTime.second > 59) return false;
  static const uint8_t monthDays[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  const int maxDay = monthDays[dateTime.month - 1] +
                     (dateTime.month == 2 && leapYear(dateTime.year) ? 1 : 0);
  return dateTime.day <= maxDay;
}

bool Ds3231Rtc::readDateTime(DateTime &dateTime) {
  uint8_t data[7], flags[2];
  // One burst uses the chip's snapshot registers across second/day rollover.
  if (!readBytes(REG_TIME, data, sizeof(data)) ||
      !readBytes(REG_CONTROL, flags, sizeof(flags))) return false;
  if ((flags[0] & OSCILLATOR_DISABLE) || (flags[1] & OSCILLATOR_STOPPED)) return false;
  DateTime next;
  if (!decodeBcd(data[0], next.second) || !decodeBcd(data[1], next.minute) ||
      !decodeBcd(data[4], next.day) || !decodeBcd(data[5] & 0x7F, next.month) ||
      !decodeBcd(data[6], next.year) || (data[2] & 0x80)) return false;
  if (data[2] & 0x40) {
    int hour12;
    if (!decodeBcd(data[2] & 0x1F, hour12) || hour12 < 1 || hour12 > 12) return false;
    next.hour = hour12 % 12 + ((data[2] & 0x20) ? 12 : 0);
  } else if (!decodeBcd(data[2], next.hour)) return false;
  next.year += (data[5] & 0x80) ? 2100 : 2000;
  // Day-of-week is not used for astronomical time, as in the previous driver.
  if (!validDateTime(next)) return false;
  dateTime = next;
  return true;
}

bool Ds3231Rtc::writeDateTime(const DateTime &dateTime) {
  if (!validDateTime(dateTime) || !begin()) return false;
  const uint8_t data[] = {
    encodeBcd(dateTime.second), encodeBcd(dateTime.minute), encodeBcd(dateTime.hour),
    dayOfWeek(dateTime), encodeBcd(dateTime.day),
    (uint8_t)(encodeBcd(dateTime.month) | (dateTime.year >= 2100 ? 0x80 : 0)),
    encodeBcd(dateTime.year % 100)
  };
  if (!writeBytes(REG_TIME, data, sizeof(data))) return false;
  uint8_t status;
  if (!readBytes(REG_STATUS, &status, 1)) return false;
  // Clear lost-time only after the entire date/time write succeeds. Alarm
  // flags are write-zero-to-clear: write ones to preserve even a new alarm.
  status = (status & (uint8_t)~OSCILLATOR_STOPPED) | ALARM_FLAGS;
  return writeBytes(REG_STATUS, &status, 1);
}

bool Ds3231Rtc::enableOneHertz() {
  uint8_t control;
  if (!readBytes(REG_CONTROL, &control, 1)) return false;
  // Keep battery-backed SQW behavior; leave conversion/oscillator bits alone.
  control &= (uint8_t)~(RATE_SELECT | INTERRUPT_CONTROL | ALARM_INTERRUPTS);
  control |= BATTERY_SQUARE_WAVE;
  return writeBytes(REG_CONTROL, &control, 1);
}

} }
