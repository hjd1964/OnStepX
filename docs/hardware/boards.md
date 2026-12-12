# Select the board when installing firmware

Skip this page if your controller is configured and you only want to
[connect and use it](../setup/connections.md).

Two choices must match: `PINMAP` in [Config.h](../../Config.h) identifies the
controller design; the Arduino IDE board selection identifies its processor.

Availability in this table does not imply a recommendation for a new build.
See [deprecated boards and current support](deprecated.md) for the Wiki and
maintainer's classifications. The FYSETC E4 is widely used and is not deprecated.

| Board/revision | `PINMAP` | Processor | Local guide |
| --- | --- | --- | --- |
| MiniPCB v1, deprecated | `MiniPCB` | Fitted Teensy model | [MiniPCB v1](minipcb/v1/README.md) |
| MiniPCB v1.3 / v2 | `MiniPCB13` / `MiniPCB2` | Fitted Teensy model | [MiniPCB](minipcb/README.md) |
| MaxPCB v1 / v2, deprecated | `MaxPCB` / `MaxPCB2` | Teensy 3.5/3.6 | [MaxPCB](maxpcb/README.md) |
| MaxPCB v3 / v3.5, deprecated experimental | `MaxPCB3` | Teensy 3.5/3.6 | [MaxPCB](maxpcb/v3/README.md) |
| MaxPCB v3.6, deprecated experimental | `MaxPCB3` | Teensy 4.1 | [MaxPCB](maxpcb/v3.6/README.md) |
| MaxPCB v4 | `MaxPCB4` | Teensy 4.1 | [MaxPCB](maxpcb/v4/README.md) |
| MaxESP v3, deprecated | `MaxESP3` | ESP32 | [MaxESP v3](maxesp/v3/README.md) |
| MaxESP v4 | `MaxESP4` | ESP32 | [MaxESP v4](maxesp/v4/README.md) |
| MaxSTM v3 Blackpill / onboard processor, deprecated series | `MaxSTM3` / `MaxSTM3I` | STM32F401/F411 | [MaxSTM](maxstm/README.md) |
| FYSETC E4 v1.0 | `FYSETC_E4` | ESP32 | [FYSETC E4](fysetc-e4/v1.0/README.md) |
| BIGTREETECH SKR 3 EZ v1.0, awaiting hardware validation | `BTT_SKR3_EZ` | STM32H743VI/H723VG | [SKR 3 EZ setup](btt-skr3-ez/README.md) |
| FYSETC S6 v1.2 / v2.0, deprecated | `FYSETC_S6` / `FYSETC_S6_2` | STM32F446 | [Printer boards](fysetc-s6/v1.2-v2/README.md) |
| BTT SKR PRO v1.2, deprecated | `BTT_SKR_PRO` | STM32F407 | [Printer boards](btt-skr-pro/v1.2/README.md) |
| CNC v3 shield on ESP32 D1 R32, deprecated | `CNC3` | ESP32 | [CNC controller](cnc/v3/README.md) |
| STM32 Bluepill controller, deprecated | `STM32Blue` | STM32F103xB/F303xC | [Bluepill controller](bluepill/v1/README.md) |

## Other designs

These selections exist in this source tree. Use the supplier's instructions for
assembly, connections, power, and uploading. Illustrated Wiki guides have not
been integrated here for these designs.

| Board | `PINMAP` | Processor |
| --- | --- | --- |
| BigTreeTech Octopus Pro v1.1 | `BTT_OCTOPUS_PRO` | STM32H723 |
| JTWSTM rev 2.1 | `JTWSTM` | STM32F401/F411 |
| JTW MANTICORE v1.0 | `MANTICORE` | ESP32 |
| SAL-XB1 | `SAL_XB1` | ESP32 |
| MicroScope v0.2, experimental | `MicroScope` | ESP32 |

On a controller with two processors, identify which connection updates OnStepX
and which updates SmartWebServer or an encoder bridge. Their firmware and
configuration are separate.

[Controller guides](README.md) · [Install firmware](../setup/controller.md)
