# SKR 3 EZ pinmap and STM32duino bring-up

**BIGTREETECH SKR 3 EZ v1.0** is selectable as `PINMAP BTT_SKR3_EZ`.
The [pinmap](Pins.SKR3_EZ.h), onboard EEPROM transport, and crystal clock routine
are implemented. Full five-axis firmware builds for H743VI and H723VG pass with
STM32duino 2.12.0. This is a provisional port awaiting physical-board validation.
Use the [board setup and bench procedure](../../docs/hardware/btt-skr3-ez/README.md)
for the user workflow; this page owns the technical assignments and build details.

## STM32duino selection comes first

There is no SKR 3 EZ preset in the upstream STM32duino 3.1.0 board list.
The local compile check uses the installed **STM32 MCU based boards 2.12.0**.
Read the processor marking on the board: H743VI and H723VG need different builds.

| Setting | STM32H743VIT6 | STM32H723VGT6 |
| --- | --- | --- |
| Board | Generic STM32H7 Series | Generic STM32H7 Series |
| Board part number | Generic H743VITx | Generic H723VGTx |
| FQBN part | `GENERIC_H743VITX` | `GENERIC_H723VGTX` |
| USB support | CDC (generic Serial supersedes U(S)ART) | Same |
| USB speed | Low/Full Speed (`FS`) | High Speed in Full Speed mode (`HSFS`) |
| Application offset | `0x20000` | `0x20000` |
| Linker application flash | 1966080 bytes | 917504 bytes |

[Skr3ezClock.cpp](../HAL/stm32/Skr3ezClock.cpp) overrides the generic preset's
weak `SystemClock_Config`: both chips use the onboard 25 MHz HSE crystal for a
480 MHz CPU, 240 MHz AHB, 120 MHz APB, and 48 MHz USB clock. No LSE crystal is
requested. This avoids the HSI default and the extra LSE dependency in the
WeAct H723 preset. Select the generic part matching the processor marking.
The pinmap rejects the wrong processor profile, USB mode, or vector offset.

For a retained BTT bootloader, `build.flash_offset=0x20000` must reach both
`VECT_TAB_OFFSET` and the linker's `LD_FLASH_OFFSET`. Defining only one of these
is insufficient. The installed generic linker script subtracts this offset
from the board's physical flash size to obtain the application region above.
Do not subtract the offset from `upload.maximum_size` as well, or the linker
will subtract it twice. Arduino's size summary still reports the physical total;
the helper validates the actual linked application region separately.

The [build helper](../../examples/SKR3EZ/build.ps1) selects the part and USB mode,
sets the offset and LDO supply option, and exports `firmware.bin` for the original
BTT SD bootloader. For H723 it also limits `RAM_D1` to its physical 320 KiB;
the 2.12.0 generic preset incorrectly supplies total SRAM as that bank's length.
Neither the core installation nor the user's root `Config.h` is modified.
Direct DFU/SWD programming and a replaced bootloader are outside this workflow.

## Motor sockets

| OnStepX role | Socket | STEP | DIR | ENABLE | SPI CS |
| --- | --- | --- | --- | --- | --- |
| Axis1, RA/Azm | X | PD4 | PD3 | PD6 | PD5 |
| Axis2, Dec/Alt | Y | PA15 | PA8 | PD1 | PD0 |
| Axis3, rotator | Z | PE2 | PE3 | PE0 | PE1 |
| Axis4, focuser 1 | E0 | PD15 | PD14 | PC7 | PC6 |
| Axis5, focuser 2 | E1 | PD11 | PD10 | PD13 | PD12 |

All five use **MOSI PE13, SCK PE14, MISO PE15**. In OnStepX these are M0,
M1, and M3 respectively; M2 is each socket's CS. Use the existing software SPI
transport. The board labels ZAM/ZBM identify two parallel motor connectors on
the same Z driver, not a sixth independent axis.

The port targets SPI TMC2240/TMC5160 modules. Check the actual module format,
SPI jumpers, current-sense/reference components, cooling, and supply rating.
The shared PE13/PE14/PE15 signals must not be reassigned as accessories.

## Proposed telescope connections

| Use | Pin(s) | Board connector and constraint |
| --- | --- | --- |
| USB command link | PA11/PA12 | Native USB; USB/CAN switch must select USB |
| SWS command link, Serial B | RX PD9, TX PD8 | WiFi socket; RX/TX here are from the STM32's perspective |
| SWS reset / boot control | PC14 / PB10 | WiFi reset / ESP IO0 |
| Serial C or separately configured GPS | RX PA10, TX PA9 | TFT; allocate to one purpose at a time |
| Home, Axis1 / Axis2 | PC1 / PC3 | X-STOP / Y-STOP |
| Global limit | PC0 | Z-STOP |
| PEC index | PC13 | PROBE |
| PPS | PC4 | EXP2 SD_DETECT; no display SD detection on this pin |
| ST4 west / south / north / east | PE12 / PE11 / PE10 / PE9 | EXP1; requires an external ST4 cable/interface |
| Buzzer signal | PC5 | EXP1 BEEPER |
| Auxiliary features 1 / 2 / 3 | PB3 / PB4 / PD7 | HE0 / HE1 / BED low-side MOSFET outputs |
| Feature 1 / 2 temperature | PA2 / PA3 | TH0 / TH1, standard NTC pullup selection |
| Focuser temperature | PA1 | THB |
| Status and mount indication | PB7 | FAN0, shared switched-power output |
| Reticle brightness | PB6 | FAN1, switched-power output |

Remove the X/Y/Z DIAG jumpers when using those endstop connectors for physical
home/limit switches. A jumper would connect the driver DIAG output to the same
signal. Heater/fan terminals switch a load supply; they are not logic headers
or ready-made LED connectors. These accessory allocations require appropriate
external wiring and electrical checks. E0-DET PC2, E1-DET PA0, FAN2 PB5, the
remaining EXP signals, CAN, and onboard SD are not allocated as telescope accessories.

FAN0/FAN1 MOSFETs turn on with a HIGH control signal. The header sets status
and mount indication to active HIGH; the proposed reticle connection also needs
`RETICLE_LED_INVERT ON` to match that polarity in OnStepX's brightness routine.

The selected generic H7 variants call the Y-STOP package pad **`PC3_C`**, not `PC3`.
The header uses that Arduino alias; the schematic's signal name remains PC3.

## Onboard storage

The schematic shows **AT24C32, 4 KiB**, at address **0x50**, with **SDA PA13**
and **SCL PA14**. Those pins are also SWD and the SDA net has the onboard
status LED. They are not hardware-I2C pins in the installed STM32duino H743
peripheral table. Merely setting `I2C_SDA_PIN` and `I2C_SCL_PIN` will not make
`Wire` drive the EEPROM.

For this board, `NV_DEFAULT` now selects `NV_2432` at `0x50`. The pinmap assigns
a private [software EEPROM bus](../lib/nv/device/SoftwareI2C.h) to PA13/PA14;
the [24xx backend](../lib/nv/device/24xxI2C.h) accepts that transport while retaining
`TwoWire` as the default type for existing boards. `HAL_WIRE` is not redirected.

The software bus only drives LOW and releases lines with internal pullups. It
runs at no more than 50 kHz, bounds clock stretching, sends a final read NACK,
and attempts recovery after an interrupted read. A stuck or missing device
fails initialization instead of hanging. The cache and EEPROM write-completion
handling remain in the existing NV layers.

PA13/PA14 remain reserved; do not independently drive the onboard status LED
or leave a debugger driving SWD while accessing the EEPROM. Bench validation
must check signal rise times and persistence across a complete power cycle.

## Evidence and validation

Sources checked 2026-12-11:

- [BTT hardware pin table](https://github.com/bigtreetech/SKR-3#skr-3--skr-3-ez-pinout-table).
- [BTT SKR 3 EZ v1.0 schematic and connector drawing](https://github.com/bigtreetech/SKR-3/tree/master/Hardware%20%28SKR%203%20EZ%29).
- [BTT example driver configuration](https://github.com/bigtreetech/SKR-3/blob/master/Firmware/Klipper/generic-bigtreetech-skr-3.cfg).
- [STM32duino 3.1.0 board definitions](https://github.com/stm32duino/Arduino_Core_STM32/blob/3.1.0/boards.txt).
- [ST's H723 memory architecture](https://www.st.com/en/microcontrollers-microprocessors/stm32h723vg.html)
  and the [upstream 2.12.0 RAM-size issue](https://github.com/stm32duino/Arduino_Core_STM32/issues/2936).
- Installed STM32duino 2.12.0 board definitions, WeAct/generic clock routines,
  H743 peripheral routing, and linker recipes.

The build helper compiles full five-axis firmware, checks native pin uniqueness
and reserved pins, compiles the original hardware-Wire backend API too, and
inspects the linked ELF/map for vectors at `0x08020000`, application flash
limits, and a strong board clock override. Native tests exercise the real EEPROM
transport against a pin-level AT24C32 model, including recovery and stuck-bus
faults. Clock tests verify both processor branches and crystal-derived rates.

Software checks are separate from hardware validation. Before
release, verify crystal-derived timing, USB enumeration, correct bootloader
entry, EEPROM persistence, every motor socket and driver readback, switch
inputs, and accessory output polarity on a real SKR 3 EZ.

[Board wiring references](README.md)
