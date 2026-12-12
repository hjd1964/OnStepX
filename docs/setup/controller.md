# Install or update OnStepX firmware

Use this guide when building a controller or replacing its firmware.
For a working assembled controller, start with [Connect and check](connections.md).

## Prepare the configuration

1. Identify the [board revision and processor](../hardware/boards.md).
2. Keep copies of the working [Config.h](../../Config.h) and
   [Extended.config.h](../../Extended.config.h), and record settings changed
   through the website or hand controller. Follow [backup steps](../maintain/settings.md).
3. Open `OnStepX.ino` in the Arduino IDE. Keep the project files and `src`
   folder together in the OnStepX sketch folder.
4. Set `PINMAP` to the board selection and select the fitted processor in the IDE.
5. Set the mount type, fitted motor drivers, motor current, and axis scales using
   [Mount setup](mount.md), or [Servo setup](servo.md) for encoder-feedback drives.

The configuration shipped in this checkout may describe another installation.
Keep unused accessories off while checking a new build.

## Install the needed software

Install the Arduino IDE and the board support package for your processor.
The procedures below adapt the Wiki's OnStepX upload instructions. IDE menu
labels depend on the installed board package; these instructions do not establish
that every newer package version has been tested with this checkout.

Current OnStepX includes the TMC motor drivers, GPS NMEA parser, DS3231 driver,
and supported ambient-sensor drivers. Their older external libraries are no
longer prerequisites. Other selected features can still need libraries:

| Selected feature | Additional library |
| --- | --- |
| Teensy onboard clock | Time (`TimeLib.h`) |
| DS18B20 temperature probes | Howard's [DallasTemperature](https://github.com/hjd1964/Arduino-DS1820-Temperature-Library) and its specified OneWire library |
| Other drives, expanders, or feedback options | Libraries identified by the selected source's include comments |

Compile with **Verify** before connecting for upload. Resolve the first error;
installing every library listed in an older Wiki example is unnecessary.

## Teensy controllers

Install Teensy support through Boards Manager using
`https://www.pjrc.com/teensy/package_teensy_index.json` in the additional board
URLs. Select the actual Teensy model and its upload connection, then Upload.
On boards with separate OnStepX and network processors, use the USB connector
belonging to the OnStepX processor.

For a new assembly, complete the board guide's USB-power isolation steps before
combining USB and controller power.
Source: [Teensy OnStepX uploading](https://onstep.groups.io/g/main/wiki/32777).

## ESP32 controllers

Install Espressif's ESP32 board support. The Wiki procedure uses **ESP32 Dev
Module**, **240 MHz**, and **Huge App** for its classic ESP32 builds; match these
to the actual controller. Use its USB data connection and select its computer
port in the IDE. Upload, then restart normally. If upload cannot begin, check
the board's boot/reset procedure and that no connected accessory is interfering
with programming.

This source tree includes Arduino-ESP32 2.x and 3.x support. The older Wiki
statement that 3.x is unsupported does not describe the current HAL. Verify
your selected feature configuration with the installed package before uploading.

On an E4, preserve the USB-enabled jumper arrangement shown in the
[local E4 guide](../hardware/fysetc-e4/v1.0/README.md).
Source: [ESP32 OnStepX uploading](https://onstep.groups.io/g/main/wiki/32776).

## STM32 controllers

Install STM32 board support and STM32CubeProgrammer. The board-package URL is
`https://github.com/stm32duino/BoardManagerFiles/raw/main/package_stmicroelectronics_index.json`.

| Controller | IDE processor selection | Upload arrangement |
| --- | --- | --- |
| MaxSTM Blackpill | Generic STM32F4; fitted F401CC or F411CE | STM32CubeProgrammer DFU over processor USB |
| MaxSTM onboard processor | Match its fitted STM32 and supplier configuration | Board BOOT0/reset controls |
| FYSETC S6 | 3D printer boards; FYSETC S6 | Board USB, with the matching bootloader |
| SKR PRO v1.2 | Generic STM32F4; F407ZGTx | STM32CubeProgrammer DFU over board USB |

For DFU, use the board's BOOT0 control while resetting or powering up. Upload,
switch off, restore the normal run setting, and restart. For USB command control,
the Wiki setups enable USB CDC; preserve the appropriate serial-support selection
for that board.

**S6 bootloader:** the Wiki procedure uses an application start at `0x08010000`
and describes a compatible older bootloader for v2.1 boards. Verify the installed
bootloader and upload address before writing. A mismatched address can overwrite
the bootloader. Do not copy an old tool-script edit into a different core setup
without checking its upload configuration.

Sources: [MaxSTM](https://onstep.groups.io/g/main/wiki/32787),
[S6](https://onstep.groups.io/g/main/wiki/32781), and
[SKR PRO](https://onstep.groups.io/g/main/wiki/36096) OnStepX upload guides.

## Bluepill controllers

Use the carrier's USB-to-serial adapter. Select the actual F103/F303 processor,
enable the serial interface, and leave processor USB support off for the Wiki
assembly. Put BOOT0 into upload mode, upload using STM32CubeProgrammer's serial
method, then switch off and restore BOOT0 to run mode.

Start with a minimal configuration on F103: program-memory capacity can prevent
a current build with optional features from fitting.
Source: [Bluepill OnStepX uploading](https://onstep.groups.io/g/main/wiki/32784).

## Check the result

1. Reconnect through your normal [computer or hand-controller connection](connections.md).
2. Confirm the displayed firmware version and clear any startup error before motion.
3. Check active motor settings: saved settings can override firmware defaults.
4. Check [time, location, and physical starting position](../operate/startup.md).
5. Test short low-speed movements, direction, travel, and Stop.
6. [Test park and restart](../operate/park.md) before normal use.

SmartWebServer, a separate hand controller, and an encoder bridge have their
own firmware. Update those only through the procedure for that device.

[Documentation home](../README.md)
