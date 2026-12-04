# Nonvolatile storage

`NV_DRIVER NV_DEFAULT` selects the platform's normal storage backend. On RP2040
and RP2350 with Earle Philhower's Arduino-Pico core, this is `NV_PICO`: 4096 bytes
of flash EEPROM emulation. Arduino Mbed builds retain the external AT24C32
default. An explicit `NV_DRIVER` selection overrides these defaults.

The EEPROM library is bundled with the core:
https://github.com/earlephilhower/arduino-pico/tree/master/libraries/EEPROM

`NV_PICO` buffers writes in RAM and defaults to `NV_SHIM_DELAYED`, with a
5000 ms `NV_WAIT_MS`. Allow pending commits to finish before removing power.
Flash erase/program pauses execution. Applications can use `nv().setGate(&busy)`
to suspend background storage servicing while their `busy` flag is true. The raw
backend's `commit()` is synchronous. Unchanged data does not cause a flash write.

Selecting a different backend does not transfer saved settings between devices.
