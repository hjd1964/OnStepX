# Back up, update, and restore settings

Keep the working firmware configuration and record settings changed through
the website or client. Uploading firmware does not necessarily replace saved
values with the defaults in the configuration files.

## Back up before a change

Keep copies of [Config.h](../../Config.h) and
[Extended.config.h](../../Extended.config.h). Record or capture the active
motor settings, site, tuning, accessory settings, and any origin/calibration
information needed to restore the installation. Note the firmware version
and controller revision.

| Setting | Check after updating or restarting |
| --- | --- |
| Motors | Direction, travel scale, current, microsteps, and tuning |
| Time and site | Date, time, UTC offset, latitude, and longitude |
| Home and park | Reference matches the physical mount; saved park is still valid |
| Absolute encoders or coordinate memory | Valid origin and accepted recovered position |
| PEC | Recording has been saved explicitly or by the configured park policy |
| Accessories | Expected startup states, positions, and temperature sources |

## Before and after updating

1. Stop movement and tracking; record the current physical position and reference.
2. Review the new configuration against the working one.
3. Follow the [upload instructions](../setup/controller.md) for the exact board.
4. Reconnect and inspect active settings. Saved values may explain why an edited
   firmware default appears to have no effect.
5. Follow [startup](../operate/startup.md), then test brief movements and Stop.
6. Check park and restart behavior before normal use.

Changing a memory device or storage format does not transfer its saved settings.
Expect to restore the setup and establish required origins again.

## Allow settings to finish saving

Make configuration changes while stopped and allow pending saves to complete
before moving or removing power. Some flash-backed controllers delay a save by
several seconds, and writing flash can pause execution. A changed display alone
does not prove the save has completed.

Follow your controller's save procedure. PEC also needs an
[explicit table save](../operate/pec.md#record-and-save).
Memory devices and timing details are in the
[technical storage reference](../../src/lib/nv/README.md).

## Deliberately reset settings

Reset only when required for the change or diagnosed fault. It can remove park,
origins, calibration, and other data needed to use the mount.

1. Stop motion and back up the settings you need.
2. Set `NV_WIPE ON` in `Extended.config.h`, upload, and let startup finish.
   Wait the minute or two directed in that file before switching off.
3. Set `NV_WIPE OFF` and upload again before normal use.
4. Restore settings and establish the required origins, home, and park reference.

A reset does not repair faulty memory hardware. Resolve a reported storage
fault before relying on retained coordinates.

[Documentation home](../README.md)
