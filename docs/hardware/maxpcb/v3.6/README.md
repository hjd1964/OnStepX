# MaxPCB v3.6

This was an experimental design used in a small number of controllers.
Development moved on to [v4](../v4/README.md). These brief notes are for
existing owners.

This generation is [deprecated for new builds](../../deprecated.md).

## Identify the controller

Use `PINMAP MaxPCB3` and select **Teensy 4.1** in the IDE. OnStepX selects
the v3.6 connection definition from that processor choice. The earlier
[v3/v3.5](../v3/README.md) uses Teensy 3.5/3.6.

## Install or update OnStepX

1. Retain this revision's assembly and cable specifications.
2. Back up configuration files and active settings.
3. Select `MaxPCB3`, Teensy 4.1, and the actual fitted drivers.
4. Follow [Teensy uploading](../../../setup/controller.md#teensy-controllers).
5. Test [motor direction, travel, current, and Stop](../../../setup/mount.md),
   [switch indications](../../../setup/inputs.md), and
   [startup position](../../../operate/startup.md).

## Assembly documentation

Full construction documentation is not maintained here for this experimental
revision. Use the documents supplied with an existing controller. The
[v4 guide](../v4/README.md) contains its complete Wiki article, but v4's driver
and accessory arrangement differs and is not a v3.6 wiring diagram.

The current source definition is [Pins.MaxPCB36.h](../../../../src/pinmaps/Pins.MaxPCB36.h).

[MaxPCB family](../README.md) · [All controllers](../../README.md)
