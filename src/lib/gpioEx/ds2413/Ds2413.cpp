// -----------------------------------------------------------------------------------
// Dallas/Maxim 1-Wire DS2413 device support

#include "Ds2413.h"

#if defined(GPIO_DEVICE) && GPIO_DEVICE == DS2413

#include "../../1wire/1Wire.h"

#include <DallasGPIO.h>               // my DallasGPIO library https://github.com/hjd1964/Arduino-DS2413GPIO-Control-Library
DallasGPIO DS2413GPIO(&oneWire);

#include "../../tasks/OnTask.h"

void ds2413Wrapper() { gpio.poll(); }

// scan for a DS2413 device on the 1-wire bus
bool GpioDs2413::init() {
  if (found) return true;

  // scan the 1-wire bus and record the devices found
  deviceCount = 0;
  oneWire.reset_search();

  #if DEBUG == VERBOSE
    bool detected = false;
  #endif

  VLF("*********************************************");
  VLF("MSG: Dallas/Maxim 1-wire DS2413 device s/n's:");

  uint8_t addressFound[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };
  while (oneWire.search(addressFound)) {
    if (oneWire.crc8(addressFound, 7) == addressFound[7]) {
      if (addressFound[0] == 0x3A || addressFound[0] == 0xBA) {
        #if DEBUG == VERBOSE
          VF("DS2413: 0x");
          for (int i = 0; i < 8; i++) {
            V("0123456789ABCDEF"[addressFound[i] >> 4]);
            V("0123456789ABCDEF"[addressFound[i] & 0x0F]);
          }
          if (deviceCount < DS2413_MAX_DEVICES) {
            VF(" allocated to GPIO("); V(deviceCount*2); VF(") and GPIO("); V(deviceCount*2 + 1); VLF(")");
          } else { VLF(" not assigned"); }

          detected = true;
        #endif

        if (deviceCount < DS2413_MAX_DEVICES) {
          for (int i = 0; i < 8; i++) address[deviceCount][i] = addressFound[i];
          deviceCount++;
        }

      }
    }
  }

  #if DEBUG == VERBOSE
    if (!detected) { VLF("No DS2413 devices found"); }
  #endif

  VLF("*********************************************");

  if (deviceCount > 0) {
    VF("MSG: GPIO, start DS2413 monitor task (rate 100ms priority 7)... ");
    found = tasks.add(100, 0, true, 7, ds2413Wrapper, "ds2413") != 0;
    if (found) { VLF("success"); } else { VLF("FAILED!"); DLF("ERR: DS2413, monitor task failed"); }
  } else found = false;

  lastValidPin = deviceCount*2 - 1;

  return found;
}

// set GPIO pin mode for INPUT or OUTPUT (both pins of any device must be in the same mode)
void GpioDs2413::pinMode(int pin, int mode) {
  if (found && pin >= 0 && pin <= lastValidPin) {
    if (mode == INPUT_PULLUP) mode = INPUT;
    if (mode != INPUT && mode != OUTPUT) return;
    if (this->mode[pin/2] != mode) {
      this->mode[pin/2] = mode;
      // A previous output confirmation is no longer valid after changing modes.
      lastState[(pin/2)*2] = INVALID;
      lastState[(pin/2)*2 + 1] = INVALID;
      goodUntil[pin/2] = millis();
    }
  }
}

// get GPIO pin state
int GpioDs2413::digitalRead(int pin) {
  if (found && pin >= 0 && pin <= lastValidPin && (long)(millis() - goodUntil[pin/2]) < 0) {
    return state[pin];
  } else return -1;
}

// set GPIO pin state
void GpioDs2413::digitalWrite(int pin, int value) {
  if (found && pin >= 0 && pin <= lastValidPin) state[pin] = value;
}

// update the DS2413
void GpioDs2413::poll() {
  if (found) {
    // loop to get/set the GPIO
    // tasks.yield() during the 1-wire command sequence is ok since:
    //   1. only higher priority level tasks are allowed to run during a yield 
    //   2. all 1-wire task polling is run at the lowest priority level
    for (int index = 0; index < deviceCount; index++) {
      bool success = true;
      if (mode[index] == INPUT) {
        for (int i = 0; i < 22; i++) {
          success = DS2413GPIO.getStateByAddress(address[0 + index], &state[0 + index*2], &state[1 + index*2], true);
          if (success) break; else tasks.yield(2);
        }
      } else
      if (mode[index] == OUTPUT) {
        if (lastState[0 + index*2] != state[0 + index*2] || lastState[1 + index*2] != state[1 + index*2] ||
            (long)(millis() - goodUntil[index]) >= 0) {
          // Keep the values actually sent, even if a command changes state during a yield.
          uint8_t state0 = state[0 + index*2];
          uint8_t state1 = state[1 + index*2];
          for (int i = 0; i < 22; i++) {
            success = DS2413GPIO.setStateByAddress(address[0 + index], state0, state1, true);
            if (success) {
              lastState[0 + index*2] = state0;
              lastState[1 + index*2] = state1;
              break;
            } else tasks.yield(2);
          }
        } else continue; // Keep the existing deadline until another transfer succeeds.
      }
      if (success) {
        goodUntil[index] = millis() + 5000;
      } else {
        goodUntil[index] = millis();
        DF("ERR: DS2413 0x");
        for (int i = 0; i < 8; i++) {
          D("0123456789ABCDEF"[address[index][i] >> 4]);
          D("0123456789ABCDEF"[address[index][i] & 0x0F]);
        }
        DLF(" GPIO comms failure");
      }
    }
  }
}

GpioDs2413 gpio;

#endif
