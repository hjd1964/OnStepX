# Use and set up OnStepX

OnStepX controls the mount and any fitted focusers, rotator, or other accessories.
Operate it through a compatible hand controller, website, or computer app.

## Use an assembled controller

1. [Connect your computer, hand controller, or website](setup/connections.md).
2. [Check time, location, and the mount's starting position](operate/startup.md).
3. [Go to an object and align](operate/goto.md).
4. [Park before switching off, then resume next time](operate/park.md).

If home switches are fitted, use [Find home](operate/home.md) during startup.
For a problem, go directly to [Troubleshooting](maintain/troubleshoot.md).
An already configured controller does not need a firmware upload to begin using it.

## Build, install, or update a controller

1. [Identify your board and follow its illustrated guide](hardware/README.md).
2. [Prepare and upload firmware](setup/controller.md), or
   [back up an existing installation before updating](maintain/settings.md).
3. [Set up the mount motors](setup/mount.md) and
   [check their connections](setup/driver-wiring.md).
   Use the [servo guide](setup/servo.md) for drives with encoder feedback.
4. [Test fitted home and limit switches](setup/inputs.md).
5. Complete the startup, goto, and park checks above before normal use.

Board guides incorporate the OnStep Wiki's practical instructions and store
their illustrations here. Firmware settings are checked against this source
tree; older OnStep examples may use different settings or libraries.

## Add equipment or improve operation

| Task | Guide |
| --- | --- |
| Add a focuser or rotator | [Travel, direction, and temperature compensation](setup/rotator-focuser.md) |
| Use a switchable output or dew heater | [Accessory setup](setup/accessories.md) |
| Add weather or temperature sensing | [Sensors and reading checks](setup/weather.md) |
| Add GPS time and location | [GPS setup](setup/connections.md#connect-a-gps-receiver) |
| Use accessories on another controller | [Remote accessories over CAN](setup/can-peripherals.md) |
| Set up mount brakes | [Brake release and restart checks](setup/brakes.md) |
| Use an equatorial tracker without a Dec motor | [Tracker mode](setup/tracker.md) |
| Reduce periodic tracking error | [Record and save PEC](operate/pec.md) |
| Choose a reliable movement speed | [Speed and load checks](setup/platform.md) |
| Tune a servo | [Feedback and tuning checks](setup/servo.md#set-output-limits-and-tune) |
| Use load-based stall detection | [StallGuard setup](setup/stallguard.md) |

## Find a technical detail

[Application and command reference](reference/README.md) describes detailed
behavior and protocol commands. [Library documentation](../src/lib/README.md)
and [board connection definitions](../src/pinmaps/README.md) are for developers
and custom hardware builders.
