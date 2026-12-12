# Storage Layers and Commit Behavior

Use the application's saved-settings guide for backup, upgrade, and reset
procedures. This page owns the shared storage architecture and persistence contract.

## Device, shim, volume, and records

Call `nv().init()` and check its result, then mount/configure the volume and
bind `nv().kv()` to its named partition before accessing records. Backend
initialization alone does not establish a valid application record layout.
The [Nv.h](Nv.h) usage example shows that sequence; `NV_DRIVER OFF` fails
initialization. Background servicing uses a priority-7 OnTask callback by default.

`nv()` owns the selected device plus any cache/delayed-commit shim. `device()`
accesses the raw backend; `active()` accesses the shimmed interface used by
the volume manager. Named partitions hold general KV records and feature data
such as the PEC table. `NV_USE_KV32` selects the KV16 or KV32 record layout;
application code uses the common `KvPartition` interface.

I2C EEPROM/FRAM normally uses the cache shim; emulated EEPROM normally uses
the delayed-commit shim. Native AVR EEPROM normally has no shim. Backend
selection and record layout are separate choices; changing either does not
migrate another device's contents or translate its records automatically.

## Delayed commit and busy gate

The emulated backend buffers writes in RAM. The delayed shim schedules commit
after a quiet period (`NV_WAIT_MS`, normally 5000 ms), with a default hard
latency bound of three hours for a continuing write burst. A zero delay means
commit on the next poll, not immediate persistence during the write call.

The library's `nv().setGate(&busy)` can suspend background servicing. The flag
must remain alive while registered. Flash erase/program pauses execution. The raw Pico
backend's commit is synchronous; unchanged data does not cause a flash write.
An explicit commit is a barrier attempt rather than another delayed request.

A failed delayed commit is retried twice, one second apart. After the third
failed attempt, automatic commits stop while buffered work remains pending.
New writes do not reset that retry budget. An explicit successful commit clears
failure/pending state. `commitDone()` is false while work remains scheduled or
failed; successful RAM writes alone do not prove persistence.

## Sources

- [Nv.h](Nv.h), [Nv.cpp](Nv.cpp), and
  [NvConfig.h](NvConfig.h)
- [Delayed shim](device/ShimDelayedCommit.h) and
  [Pico backend](device/EepromEmuPico.h)

## Backend selection

Storage selection is resolved by [NvSelect.h](NvSelect.h) after the HAL and
pinmap load. An explicit `NV_DRIVER` selection, including `OFF`, takes priority.
With `NV_DEFAULT`, the order is:

1. The pinmap's `PINMAP_NV_DRIVER_DEFAULT` for a fitted board EEPROM.
2. The HAL's `HAL_NV_DRIVER_DEFAULT` for platform EEPROM or emulation.
3. `NV_AT24C32`, the 4 KiB EEPROM at `0x57` on a ZS-042 RTC module.

| Pinmap/platform | Default device |
| --- | --- |
| `MaxSTM3I` | `NV_2464`, 8 KiB at `0x50` |
| `FYSETC_S6` | `NV_2416`, 2 KiB at `0x50` |
| `FYSETC_S6_2` | `NV_2432`, 4 KiB at `0x50` |
| `BTT_SKR3_EZ` | `NV_2432`, 4 KiB at `0x50`, private software I2C bus |
| OCS1/OCS2/LEGACY, OCS3/OCS4 | `NV_EEPROM`, AVR/Teensy core EEPROM |
| OCS_ESP1/OCS_ESP2 | `NV_ESP`, ESP32 flash EEPROM emulation |
| W5500_EVB_PICO | `NV_PICO`, Arduino-Pico 4096-byte flash EEPROM emulation |
| AVR, Teensy, UNO R4 | `NV_EEPROM`, core/native EEPROM backend |
| ESP32/ESP8266 | `NV_ESP`, flash EEPROM emulation |
| SAMD/M0 | `NV_M0`, flash storage |
| Arduino-Pico RP2040/RP2350 | `NV_PICO`, 4096-byte flash EEPROM emulation |
| Other boards/platforms without a supplied default, including STM32 and RP Mbed | `NV_AT24C32`, ZS-042 fallback |

`MaxSTM3` uses the ZS-042 fallback; select `MaxSTM3I` for the onboard-MCU/M24C64
version, or explicitly select the storage fitted to a custom board. Generic H7
builds also use the ZS-042 fallback; a separate 32 KiB EEPROM requires an explicit
`NV_24256` selection. The Pico EEPROM implementation is bundled with its core.

The SKR 3 EZ defaults to a 4 KiB 24C32 at `0x50` on its private software I2C
bus. `NV_SOFT_I2C_SDA_PIN` and `NV_SOFT_I2C_SCL_PIN` select that transport for
24xx EEPROM devices; both pins are required. The [software transport](device/SoftwareI2C.h)
supports the Wire operations used by [the 24xx backend](device/24xxI2C.h), with
bounded clock stretching, recovery clocks, and released HIGH lines using pullups.
The normal `TwoWire` backend API and FRAM's hardware bus are unchanged.
