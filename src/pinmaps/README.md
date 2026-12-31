# Board wiring and resource notes

Use [Board definitions](BOARDS.md) to select the controller revision,
`PINMAP`, and processor family. The linked pinmap headers own the individual pin
assignments; this page explains board-specific choices and shared connections.
Numbers in those headers identify MCU pins, not connector contact numbers.
Match the PCB revision and its schematic before wiring an accessory.

## MiniPCB and Teensy MaxPCB

MaxPCB v3/v3.5 and v3.6 were experimental designs with limited use, superseded
by v4. Their mappings are retained for existing controllers.

| Board family | Wiring and configuration notes |
| --- | --- |
| [MiniPCB](Pins.MiniPCB.h) | Serial B uses Serial1; Serial C is unsupported and must remain OFF. The v1.3 selection changes the ESP8266 GPIO0 assignment to the Axis2 DIR connection. Check this before using add-on firmware flashing. |
| [MaxPCB v1/v2](Pins.MaxPCB.h) | Teensy 3.5/3.6 maps Serial B to Serial1 and Serial C to Serial4. AUX5/AUX6 also serve motor-enable roles; check the selected motor sockets before assigning auxiliary outputs. |
| [MaxPCB v3/v3.5](Pins.MaxPCB3.h) | Uses the Teensy 3.5/3.6 mapping. ESP8266 GPIO0 shares Axis2 DIR; AUX1/AUX2 also have driver SPI/fault roles. |
| [MaxPCB v3.6](Pins.MaxPCB36.h) | Select `MaxPCB3` with Teensy 4.1. Serial B becomes Serial2 and Serial C becomes Serial1. AUX5/AUX6 are also Serial1 TX/RX; AUX2 is PPS. |
| [MaxPCB v4](Pins.MaxPCB4.h) | Requires Teensy 4.1. Configured TMC UART drivers use shared Serial8 with the pinmap's address mapping. AUX1 is also the driver's MISO/UART RX connection. Default OneWire is AUX5, which also carries Serial1 TX. |

The MaxPCB v1-v3.6 headers note a 0.1 uF capacitor on the default AUX4 OneWire
connection that must be removed for OneWire operation. Check the fitted revision
before modifying hardware. The v4 map moves default OneWire to AUX5. Home,
reticle, serial, and temperature functions can compete for these AUX connections;
an alias in a pinmap does not create a separate physical pin.

## MaxESP and MaxSTM

| Board family | Wiring and configuration notes |
| --- | --- |
| [MaxESP v3](Pins.MaxESP3.h) | Home inputs on GPIO21/22 share the default I2C bus pins. AUX2 has add-on reset, driver MISO, and Axis4 enable uses. GPIO25 combines default OneWire, status/reticle LED, and buzzer roles. Mount driver enables share GPIO12. |
| [MaxESP v4](Pins.MaxESP4.h) | Home moves to GPIO14/13. TMC UART uses RX GPIO39 and default TX GPIO4. The status LED is active HIGH on GPIO12; OneWire remains on GPIO25. Drivers use the shared-enable arrangement defined in the pinmap. |
| [MaxSTM v3](Pins.MaxSTM.h) | Uses STM32F401/F411 with separate `MaxSTM3` and onboard-MCU `MaxSTM3I` selections. With `NV_DEFAULT`, `MaxSTM3I` selects its fitted 8 KiB M24C64 at `0x50`; `MaxSTM3` falls back to a ZS-042 AT24C32 at `0x57`. Explicit `NV_DRIVER` selections take priority. Serial C and default GPS use PA10/PA9, so plan their ownership together. Default OneWire shares AUX4/home and carries the capacitor note in the header. |

Classic ESP32 GPIO34-39 are input-only and have no internal pull resistors.
Provide the required external bias for switches on those inputs. Board outputs
and boot-strapping connections must retain the levels required at reset.
For shared driver direction/enable arrangements, use the selected pinmap rather
than assuming every socket has independent control.

## Adapted motion-controller boards

| Controller | Wiring and configuration notes |
| --- | --- |
| [FYSETC E4](Pins.FYSETC_E4.h) | This ESP32 map changes TMC UART routing depending on whether Serial A is enabled. With Serial A OFF, the driver UART uses the USB-adapter pins; the header describes the jumper change needed to upload firmware. Home inputs use GPIO34/35. |
| [FYSETC S6](Pins.FYSETC_S6.h) | Match the v1.2/v2.0 selector and STM32F446 processor. Fans and heater outputs map to auxiliary features; temperature inputs include their board pull-ups/filtering. Default GPS uses PA3/PA2 on end-stop connections. |
| [BTT SKR PRO v1.2](Pins.SKR_PRO.h) | Uses STM32F407. Serial B maps to the ESP-01 connector, Serial C to TFT, and default GPS to SERIAL3. I2C uses PB7 SDA/PB6 SCL. Check the heater/fan output circuitry before treating an AUX assignment as a logic connection. |
| [BTT Octopus Pro v1.1](Pins.OctopusPro.h) | This map targets STM32H723. Serial B uses PD9/PD8 and Serial C PD6/PD5. I2C is PB9 SDA/PB8 SCL. Auxiliary assignments include heater/bed/fan outputs and therefore retain those connectors' power-stage behavior. |
| [CNC v3 shield with D1 R32](Pins.CNC3.h) | Uses ESP32. Home inputs share default I2C GPIO21/22; GPIO23 combines default OneWire/status/reticle roles. Optional TMC SPI needs the additional connections described in the header. |

A printer-board heater or fan connection can be a switched supply output.
Use its schematic to distinguish MCU logic from the power terminal. Select
driver model, motor current, UART addressing, and physical straps using
[Stepper driver wiring](../../docs/setup/driver-wiring.md).

## Other dedicated designs

| Controller | Wiring and configuration notes |
| --- | --- |
| [STM32 Bluepill](Pins.STM32B.h) | The map accepts STM32F103xB or STM32F303xC. Serial A uses PA10/PA9 through the serial adapter; Serial B uses PB11/PB10. The RTC/EEPROM I2C connections are PB7 SDA/PB6 SCL. Match storage configuration to the installed device. |
| [JTWSTM rev 2.1](Pins.JTWPCB2.h) | Uses STM32F401/F411. Serial A is PA10/PA9 and Serial B PA3/PA2; AUX5/AUX6 also name the Serial A pins. PPS defaults to PC14 and the buzzer to PC15. |
| [JTW MANTICORE](Pins.Manticore.h) | Uses separate ESP32 controller/SWS processors and onboard MB85RC64 FRAM. Leave `NV_DRIVER` undefined or set it to `NV_DEFAULT` to select the FRAM. The pinmap selects `GPIO_DEVICE SWS` automatically; leave the setting undefined or set it to `OFF`. Pin initialization checks which MCU received the firmware and stops with a diagnostic if OnStepX is on the SWS MCU. The controller link uses RX GPIO39/TX GPIO18; driver UART uses GPIO17/16. |
| [SAL-XB1](Pins.SAL_XB1.h) | Uses ESP32 and onboard MB85RC64 FRAM. Leave `NV_DRIVER` undefined or set it to `NV_DEFAULT` to select the FRAM. Serial B uses GPIO16/17 and TMC UART uses RX GPIO39/TX GPIO4. AUX5/AUX6 also name the USB serial-adapter pins GPIO1/3. Default OneWire uses GPIO25. |
| [MicroScope v0.2](Pins.MicroScope.h) | Experimental ESP32 map. Default OneWire is GPIO26; status and reticle use GPIO25. The add-on programming control pins are OFF in the map. |

## Provisional board ports

The [SKR 3 EZ pinmap and STM32duino setup](SKR3EZ.md) cover `BTT_SKR3_EZ` on
H743VI/H723VG. Full firmware builds pass; physical-board validation is pending.

## Check the installation

1. Match the processor, PCB revision, and pinmap before uploading.
2. List the fitted drivers, command links, sensors, and auxiliary devices; check
   their shared pins before enabling them together.
3. Verify supplies, logic levels, input bias, and connector orientation against
   the board schematic.
4. Follow [Controller setup](../../docs/setup/controller.md), then test input indications
   and short low-speed moves with a working Stop.

Use [Serial setup](../../docs/setup/connections.md), [Sense inputs](../../docs/setup/inputs.md),
[Analog/PWM setup](../lib/sense/CONFIGURATION.md#analog-thresholds), and [Weather setup](../../docs/setup/weather.md)
for feature configuration. Shared driver APIs, timing, and failure contracts
are maintained in the [Library index](../lib/README.md).

[All setup guides](../../docs/README.md)
