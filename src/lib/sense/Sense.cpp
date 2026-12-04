// -----------------------------------------------------------------------------------
// combined digital and analog threshold read, analog values normalized to 10 bits
// analog mode reads uses software schmitt trigger with threshold/hysteresis-band
// digital mode reads have basic hf EMI/RFI noise filtering

#include "Sense.h"

#include "../tasks/OnTask.h"
#include "../gpioEx/GpioEx.h"
#include "../analog/Analog.h"

static const int ANALOG_SENSE_RANGE = RANGE_FROM_BITS(10);

SenseInput::SenseInput(int pin, int initState, int32_t trigger) {
  this->pin = pin;

  activeState = (trigger & 0b0000000000000000000001);
  threshold   = (trigger & 0b0000000000011111111110) >> 1;
  hysteresis  = (trigger & 0b0111111111100000000000) >> 11;
  isAnalog    = threshold != 0;

  VF("pin="); V(pin); V(", ");
  VF("active="); V(activeState ? "HIGH" : "LOW"); V(", ");
  VF("ths="); V(threshold); V(", ");
  VF("hys="); VL(hysteresis);

  if (isAnalog) {
    analog.begin();

    if (threshold < 0) {
      threshold = 0;
      DF("WRN: SenseInput::SenseInput(), Threshold for pin "); D(pin); DLF(" is below Analog range setting to "); DL(threshold);
    } else
    if (threshold > ANALOG_SENSE_RANGE) {
      threshold = ANALOG_SENSE_RANGE;
      DF("WRN: SenseInput::SenseInput(), Threshold for pin "); D(pin); DF(" is above Analog range setting to "); DL(threshold);
    }
	  if (threshold - hysteresis < 0) {
      hysteresis = threshold;
      DF("WRN: SenseInput::SenseInput(), Threshold - Hysteresis for pin "); D(pin); DF(" is below Analog range setting Hysteresis to "); DL(hysteresis);
    }
    if (threshold + hysteresis > ANALOG_SENSE_RANGE) {
      hysteresis = ANALOG_SENSE_RANGE - threshold;
      DF("WRN: SenseInput::SenseInput(), Threshold + Hysteresis for pin "); D(pin); DF(" is above Analog range setting Hysteresis to "); DL(hysteresis);
    }
  }

  pinModeEx(pin, initState);

  reset();
}

int SenseInput::isOn() {
  poll();
  int value = reverseState ? !lastValue : lastValue;
  return value == activeState;
}

int SenseInput::changed() {
  poll();
  int value = reverseState ? !lastValue : lastValue;
  bool result = lastChangedValue != value;
  lastChangedValue = value;
  return result;
}

void SenseInput::poll() {
  int value = lastValue;
  if (isAnalog) {
    int sample = analog.read10(pin);
    if (sample >= threshold + hysteresis) value = HIGH;
    if (sample <= threshold - hysteresis) value = LOW;
  } else {
    int sample = digitalReadEx(pin);
    if (stableSample != sample) { stableStartMs = millis(); stableSample = sample; }
    long stableMs = (long)(millis() - stableStartMs);
    if (stableMs >= hysteresis) value = stableSample;
  }
  lastValue = value;
}

void SenseInput::reset() {
  if (isAnalog) {
    int sample = analog.read10(pin);
    if (sample > threshold) lastValue = HIGH; else lastValue = LOW;
  } else {
    lastValue = digitalReadEx(pin);
  }

  stableSample = lastValue;
  stableStartMs = millis();
}

// Manage sense pins

uint8_t Sense::add(int pin, int initState, int32_t trigger, bool force) {
  if ((pin == OFF || trigger == OFF) && !force) return 0;
  if (senseCount >= SENSE_MAX) {
    DF("WRN: Sense::add(), senseCount exceeded ignoring pin "); DL(pin);
    return 0;
  }
  // Forced entries retain their channel position even when disabled or invalid.
  if (force) senseInput[senseCount++] = nullptr;
  if (pin == OFF || trigger == OFF) return senseCount;
  if (trigger < 0 || trigger >= SENSE_MAX_TRIGGER) {
    DF("WRN: Sense::add(), trigger value invalid ignoring pin "); DL(pin);
    return 0;
  }
  if (initState != INPUT && initState != INPUT_PULLUP && initState != INPUT_PULLDOWN) {
    DF("WRN: Sense::add(), initState value invalid ignoring pin "); DL(pin);
    return 0;
  }
  VF("MSG: Sense"); V(senseCount); V(", init ");
  SenseInput* input = new SenseInput(pin, initState, trigger);
  if (input == nullptr) {
    DF("WRN: Sense::add(), allocation failed for pin "); DL(pin);
    return 0;
  }
  if (!force) senseCount++;
  senseInput[senseCount - 1] = input;
  return senseCount;
}

bool Sense::isValid(uint8_t handle) const {
  return handle != 0 && handle <= senseCount && senseInput[handle - 1] != nullptr;
}

int Sense::isOn(uint8_t handle) {
  if (!isValid(handle)) return false;
  return senseInput[handle - 1]->isOn();
}

long Sense::stableMillis(uint8_t handle) {
  if (!isValid(handle)) return 0;
  return senseInput[handle - 1]->stableMillis();
}

int Sense::changed(uint8_t handle) {
  if (!isValid(handle)) return false;
  return senseInput[handle - 1]->changed();
}

void Sense::reverse(uint8_t handle, bool state) {
  if (!isValid(handle)) return;
  senseInput[handle - 1]->reverse(state);
}

void Sense::poll() {
  for (int i = 0; i < senseCount; i++) { if (senseInput[i] != nullptr) senseInput[i]->poll(); Y; }
}

Sense sense;
