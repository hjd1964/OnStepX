// Serial bridge encoder

#include "SerialBridge.h"
#include <errno.h>
#include <stdlib.h>

#if (AXIS1_ENCODER == SERIAL_BRIDGE || AXIS2_ENCODER == SERIAL_BRIDGE || AXIS3_ENCODER == SERIAL_BRIDGE || \
     AXIS4_ENCODER == SERIAL_BRIDGE || AXIS5_ENCODER == SERIAL_BRIDGE || AXIS6_ENCODER == SERIAL_BRIDGE || \
     AXIS7_ENCODER == SERIAL_BRIDGE || AXIS8_ENCODER == SERIAL_BRIDGE || AXIS9_ENCODER == SERIAL_BRIDGE) && defined(SERIAL_ENCODER)

bool _serial_bridge_initialized = false;

#if SERIAL_ENCODER == HardSerial
  #undef SERIAL_ENCODER
  HardwareSerial HWSerialEncoder(SERIAL_ENCODER_RX, SERIAL_ENCODER_TX);
  #define SERIAL_ENCODER HWSerialEncoder
  #define SERIAL_ENCODER_RXTX_SET
#endif

SerialBridge::SerialBridge(int16_t axis) {
  if (axis < 1 || axis > 9) return;
  
  this->axis = axis;

  this->channel[0] = '0' + axis;
}

bool SerialBridge::init() {
  if (ready) return true;
  if (!Encoder::init()) return false;

  ready = true;
  return true;
}

int32_t SerialBridge::read() {
  if (!ready) return ENCODER_POSITION_INVALID;

  const unsigned long now = millis();
  if (now - lastReadMillis > 10U) {
    int32_t position;
    if (getCount(position)) {
      count = position;

      #if ENCODER_VELOCITY == ON
        velNoteSampledCount(count);
      #endif
    }

    lastReadMillis = now;
  }

  if (count == ENCODER_POSITION_INVALID) return ENCODER_POSITION_INVALID;
  const int64_t position = (int64_t)count + index;
  return position <= INT32_MIN || position > INT32_MAX ? ENCODER_POSITION_INVALID : (int32_t)position;
}

void SerialBridge::write(int32_t position) {
  if (!ready || position == ENCODER_POSITION_INVALID) return;

  int32_t newCount;
  if (getCount(newCount) && newCount != ENCODER_POSITION_INVALID) {
    const int64_t offset = (int64_t)position - newCount;
    if (offset <= INT32_MIN || offset > INT32_MAX) return;
    count = newCount;
    index = (int32_t)offset;
    lastReadMillis = millis();
  }
}

bool SerialBridge::getCount(int32_t &position) {
  if (!_serial_bridge_initialized) {
    #if defined(SERIAL_ENCODER_RX) && defined(SERIAL_ENCODER_TX) && !defined(SERIAL_ENCODER_RXTX_SET)
      SERIAL_ENCODER.begin(SERIAL_ENCODER_BAUD, SERIAL_8N1, SERIAL_ENCODER_RX, SERIAL_ENCODER_TX);
    #else
      SERIAL_ENCODER.begin(SERIAL_ENCODER_BAUD);
    #endif
    delay(100);
    _serial_bridge_initialized = true;
  }

  // Discard leftover data before requesting this axis's next count.
  while (SERIAL_ENCODER.available() > 0) { if (SERIAL_ENCODER.read() < 0) break; }
  SERIAL_ENCODER.print(channel);
  
  char result[32] = "";
  int i = 0;
  bool complete = false;
  bool valid = true;
  unsigned long start = millis();
  while (millis() - start < 4U) {
    if (!SERIAL_ENCODER.available()) continue;
    int c = SERIAL_ENCODER.read();
    if (c < 0) continue;
    if (c == '\r') { complete = true; break; }
    if (!((c >= '0' && c <= '9') || (i == 0 && (c == '-' || c == '+')))) valid = false;
    if (i >= (int)sizeof(result) - 1) { valid = false; continue; }
    result[i++] = (char)c;
    result[i] = 0;
  }

  if (complete && valid && i > 0) {
    char *end;
    errno = 0;
    long value = strtol(result, &end, 10);
    if (end != result && *end == 0 && errno != ERANGE && value >= INT32_MIN && value <= INT32_MAX &&
        (int32_t)value != ENCODER_POSITION_INVALID) {
      position = (int32_t)value;
      errorDetected = false;
      return true;
    }
  }

  DLF("WRN: SerialBridge getCount(), invalid or incomplete reply!");
  errorDetected = true;
  error++;
  return false;
}

#endif
