# Find your controller and generation

Choose the board family, then the generation printed on the circuit board.
The enclosure alone may not identify what is inside. For a purchased controller,
retain the supplier's cable and power specifications.

The FYSETC E4 is a widely used OnStepX controller. Start with its full guide if
that is your board. For older hardware, check the [deprecated-board notes](deprecated.md)
before planning a new build.

| Board family | Generations and variants |
| --- | --- |
| [FYSETC E4](fysetc-e4/README.md) | [v1.0](fysetc-e4/v1.0/README.md) |
| [Teensy MaxPCB](maxpcb/README.md) | [v4](maxpcb/v4/README.md) |
| [MiniPCB](minipcb/README.md) | [v1.3](minipcb/v1/README.md), [v2](minipcb/v2/README.md) |
| [MaxESP](maxesp/README.md) | [v4](maxesp/v4/README.md) |

The [SKR 3 EZ port](btt-skr3-ez/README.md) is also available for software and
bench evaluation. Its H743/H723 firmware builds pass; hardware validation is pending.

## Deprecated boards: guides for existing controllers

These boards remain documented for owners. The Wiki and the project maintainer's
updated classifications advise other choices for new builds. See
[board status and firmware support](deprecated.md) before updating an older controller.

| Board family | Generations and variants |
| --- | --- |
| [Teensy MaxPCB](maxpcb/README.md) | [v1](maxpcb/v1/README.md), [v2](maxpcb/v2/README.md), [v3/v3.5](maxpcb/v3/README.md), [v3.6](maxpcb/v3.6/README.md) |
| [MaxESP](maxesp/README.md) | [v2 status notes](maxesp/v2/README.md), [v3](maxesp/v3/README.md) |
| [MiniPCB](minipcb/README.md) | [v1](minipcb/v1/README.md) only; v1.3 and v2 remain current |
| [MaxSTM](maxstm/README.md) | Entire series; [v3 Blackpill](maxstm/v3/README.md), [v3i onboard processor](maxstm/v3i/README.md) |
| [BTT SKR PRO](btt-skr-pro/README.md) | [v1.2](btt-skr-pro/v1.2/README.md); boards no longer sold |
| [FYSETC S6](fysetc-s6/README.md) | [v1.2/v2 guide](fysetc-s6/v1.2-v2/README.md) |
| [CNC shield](cnc/README.md) | [v3 on ESP32 D1 R32](cnc/v3/README.md) |
| [STM32 Bluepill](bluepill/README.md) | [v1.x carrier and processor variants](bluepill/v1/README.md) |

## About the guides

Each available Wiki board article is included in full, with its construction,
connector, component, and revision information. Illustrations are stored beside
the generation's guide. Current OnStepX setup notes come first; retained older
software procedures are labeled. See [source credits and import coverage](SOURCES.md).
The MaxPCB v3/v3.6 pages are brief notes for existing owners of those historical
experimental designs, which were superseded by v4.

## Connect an assembled controller

1. Switch power off before connecting motors or accessories.
2. Use the sockets and cables identified by your board guide or supplier.
3. Connect the specified supply, then your computer or hand controller.
4. [Check communication](../setup/connections.md), then
   [time, site, and starting position](../operate/startup.md).
5. Test brief movements at low speed with Stop available.

An RJ45-shaped motor socket is not an Ethernet connection. Connect only
accessories the controller was built and configured to support.

## Build or update a controller

Use the full guide for your generation, then [install firmware](../setup/controller.md).
The [board-selection table](boards.md) includes other supported designs.
Custom processor assignments are documented beside the [pinmaps](../../src/pinmaps/README.md).

[Documentation home](../README.md)
