# MaxPCB v3 and v3.5

This was an experimental generation used in a small number of controllers.
Development moved on to [v4](../v4/README.md). These brief notes are for
existing owners.

This generation is [deprecated for new builds](../../deprecated.md).

## Identify the controller

Use `PINMAP MaxPCB3` and select the fitted Teensy 3.5 or 3.6 in the IDE.
For a Teensy 4.1 installation, use the [v3.6 guide](../v3.6/README.md).

The v3 design extends the v2 arrangement with configurable SPI motor drivers
on all four axes. The original design announcement describes TMC2130/TMC5160
drivers and the network-module programming arrangement:
[MaxPCB version 3, Howard Dutton](https://onstep.groups.io/g/main/topic/the_maxpcb_version_3/76009988).

## Install or update OnStepX

1. Keep the assembly, power, and cable specifications for the actual revision.
2. Back up the working configuration and active motor settings.
3. Select `MaxPCB3` and the actual Teensy model; configure each fitted driver.
4. Follow [Teensy uploading](../../../setup/controller.md#teensy-controllers).
5. Check [motor direction, travel, current, and Stop](../../../setup/mount.md).
6. Verify [switches](../../../setup/inputs.md), then
   [time, location, and starting position](../../../operate/startup.md).

## Assembly documentation

Full construction documentation is not maintained here for this experimental
generation. Use the documents supplied with an existing controller. The complete
[v2](../v2/README.md) and [v4](../v4/README.md) Wiki guides describe their own
boards; their driver and accessory wiring must not be assumed to describe v3.

The current source definition is [Pins.MaxPCB3.h](../../../../src/pinmaps/Pins.MaxPCB3.h).

[MaxPCB family](../README.md) · [All controllers](../../README.md)
