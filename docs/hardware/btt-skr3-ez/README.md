# BIGTREETECH SKR 3 EZ

OnStepX now has a provisional selection for the **SKR 3 EZ v1.0** with either
STM32H743 or STM32H723. Firmware builds and software tests pass; a physical
controller has not yet been tested. Keep that status in mind when planning a build.

This is a different board from SKR PRO. It provides five independent motor
drivers: two for the mount, one for a rotator, and two for focusers. The two Z
motor sockets share one driver. The initial configuration uses SPI TMC2240
drivers; TMC5160 is the other intended driver choice.

## Prepare the firmware

Read the main processor marking before building. The helper chooses these
STM32duino settings automatically:

| Setting | H743 processor | H723 processor |
| --- | --- | --- |
| Board | Generic STM32H7 Series | Generic STM32H7 Series |
| Board part number | Generic H743VITx | Generic H723VGTx |
| USB support | CDC, generic Serial | CDC, generic Serial |
| USB speed | Low/Full Speed | High Speed in Full Speed mode |

Install Arduino IDE 2 and **STM32 MCU based boards 2.12.0**, the version used
for the completed builds. Other core versions need separate validation.
Start with the [bench configuration](../../../examples/SKR3EZ/Config.h). It sets
`PINMAP BTT_SKR3_EZ` and uses the onboard saved-settings memory automatically.
Its gearing, travel, and current values are examples; configure those for your
equipment before operating a mount.

From the repository directory, run the appropriate Windows PowerShell command:

```powershell
.\examples\SKR3EZ\build.ps1 -Processor H743
# Or, for the H723 processor:
.\examples\SKR3EZ\build.ps1 -Processor H723
```

The helper uses an isolated build directory and keeps your root `Config.h`
intact. To build your adjusted configuration, add `-Config path\to\Config.h`.
The file must select `BTT_SKR3_EZ`. If Arduino CLI is installed elsewhere, pass
its executable path with `-Cli`.

The result is `build/skr3ez-H743/firmware.bin` or
`build/skr3ez-H723/firmware.bin`. The helper sets the original BTT bootloader's
reserved space, chooses the crystal clock, and checks the linked image. Simply
selecting the generic board in the IDE does not set the bootloader reserve.

## First bench test

Use the original BTT SD-card bootloader and the manufacturer's power and
driver-jumper instructions. This procedure still needs confirmation on hardware.

1. Begin with motors and accessory loads disconnected. Match the processor
   marking to the built image and select USB on the board's USB/CAN switch.
2. With power off, place the matching `firmware.bin` on the SD card. Power on
   and confirm that the bootloader accepts it before proceeding.
3. Check USB communication and [the controller connection](../../setup/connections.md).
   Confirm that the controller identifies as SKR 3 EZ.
4. Change a harmless saved setting, turn power completely off, and check that
   it is retained after restarting. Recheck it after several restarts.
5. With power off, connect one motor and its matching driver. Test the X, Y,
   Z, E0, and E1 sockets individually at low speed. Check driver communication,
   direction, current, and Stop using [mount setup](../../setup/mount.md).
6. Check home/limit switches and the guide interface before enabling automatic
   movements. Follow [input setup](../../setup/inputs.md); do not leave driver
   diagnostic jumpers connected to sockets being used for physical switches.
7. Test each accessory output separately, then compare tracking timing against
   a known reference over a longer run. Check operation after a cold start.

Construction details and custom connections are in the
[technical pinmap and validation notes](../../../src/pinmaps/SKR3EZ.md).
For the board's electrical limits and jumper drawings, use
[BTT's hardware documentation](https://github.com/bigtreetech/SKR-3/tree/master/Hardware%20%28SKR%203%20EZ%29).

[All controller guides](../README.md)
