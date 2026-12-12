# Supported Boards

Set `PINMAP` in [Config.h](../../Config.h) to match the controller PCB and revision.
Select its processor board separately in the Arduino IDE. Use
[Controller setup](../../docs/setup/controller.md) for uploading and first connections, and
[HAL configuration](../HAL/CONFIGURATION.md) for processor/core and timer support.

The tables cover the documented established and historical pinmaps selected by
[Models.h](Models.h). Each source link contains the board's pin
assignments and processor conditions. [Board wiring notes](README.md)
explain revision differences and shared resources. Match the actual wiring when
adapting a common board or design.

These are firmware mappings, including older hardware. See the
[deprecated-board overview](../../docs/hardware/deprecated.md) for the Wiki and maintainer's
guidance on new builds and the distinction from unsupported older OnStep boards.

## OnStep controller designs

| Controller/design | `PINMAP` setting | Processor family | Pin assignments |
| --- | --- | --- | --- |
| MiniPCB v1 (deprecated) | `MiniPCB` | Teensy 3.0/3.1/3.2/4.0 | [MiniPCB](Pins.MiniPCB.h) |
| MiniPCB v1.3 | `MiniPCB13` | Teensy 3.0/3.1/3.2/4.0 | [MiniPCB](Pins.MiniPCB.h) |
| MiniPCB v2 | `MiniPCB2` | Teensy 3.0/3.1/3.2/4.0 | [MiniPCB](Pins.MiniPCB.h) |
| MaxPCB v1/v2 (deprecated) | `MaxPCB`, `MaxPCB2` | Teensy 3.5/3.6 | [MaxPCB](Pins.MaxPCB.h) |
| MaxPCB v3/v3.5 (deprecated experimental) | `MaxPCB3` | Teensy 3.5/3.6 | [MaxPCB3](Pins.MaxPCB3.h) |
| MaxPCB v3.6 (deprecated experimental) | `MaxPCB3` | Teensy 4.1 | [MaxPCB3.6](Pins.MaxPCB36.h) |
| MaxPCB v4 | `MaxPCB4` | Teensy 4.1 | [MaxPCB4](Pins.MaxPCB4.h) |
| MaxSTM v3, Blackpill or onboard MCU (deprecated series) | `MaxSTM3`, `MaxSTM3I` | STM32F401/F411 | [MaxSTM](Pins.MaxSTM.h) |
| MaxESP v3 (deprecated) | `MaxESP3` | ESP32 | [MaxESP3](Pins.MaxESP3.h) |
| MaxESP v4 | `MaxESP4` | ESP32 | [MaxESP4](Pins.MaxESP4.h) |

## Other controller boards

| Controller/design | `PINMAP` setting | Processor family | Pin assignments |
| --- | --- | --- | --- |
| FYSETC E4 v1.0 | `FYSETC_E4` | ESP32 | [FYSETC E4](Pins.FYSETC_E4.h) |
| BIGTREETECH SKR 3 EZ v1.0 (awaiting hardware validation) | `BTT_SKR3_EZ` | STM32H743VI/H723VG | [Pinmap](Pins.SKR3_EZ.h), [setup](SKR3EZ.md) |
| FYSETC S6 v1.2/v2.0 (deprecated) | `FYSETC_S6`, `FYSETC_S6_2` | STM32F446 | [FYSETC S6](Pins.FYSETC_S6.h) |
| BigTreeTech SKR PRO v1.2 (deprecated) | `BTT_SKR_PRO` | STM32F407 | [SKR PRO](Pins.SKR_PRO.h) |
| BigTreeTech Octopus Pro v1.1 | `BTT_OCTOPUS_PRO` | STM32H723 | [Octopus Pro](Pins.OctopusPro.h) |
| CNC v3 shield on ESP32 D1 R32 (deprecated) | `CNC3` | ESP32 | [CNC3](Pins.CNC3.h) |
| MicroScope v0.2 (experimental) | `MicroScope` | ESP32 | [MicroScope](Pins.MicroScope.h) |
| STM32 Bluepill controller (deprecated) | `STM32Blue` | STM32F103xB/F303xC | [STM32 Bluepill](Pins.STM32B.h) |
| JTWSTM rev 2.1 | `JTWSTM` | STM32F401/F411 | [JTWSTM](Pins.JTWPCB2.h) |
| JTW MANTICORE v1.0 | `MANTICORE` | ESP32 | [MANTICORE](Pins.Manticore.h) |
| SAL-XB1 | `SAL_XB1` | ESP32 | [SAL-XB1](Pins.SAL_XB1.h) |

The deprecated FYSETC S6/S6 v2 retains a shared TIM1 limitation: hardware PWM on
AUX1/FAN0, AUX2/FAN1, or AUX6/HEATER2 can disrupt OnTask motor timing. See
[STM32 timer conflicts](../lib/tasks/BACKENDS.md#stm32-library-and-pwm-conflicts)
for the affected pins and the separate cover-servo/SoftwareSerial reservations.

## Matching SmartWebServer to the controller

For a controller with a separate SmartWebServer, use the SWS configuration and
wiring instructions supplied for the installed controller. OnStepX and SWS
configure their own processors and pin assignments. Check the actual serial
RX/TX routing, baud rates, and any encoder or GPIO connections between them.
See [Serial setup](../../docs/setup/connections.md) for connection checks.
