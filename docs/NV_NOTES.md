# Saved Settings and Upgrades

Save copies of [Config.h](../Config.h) and
[Extended.config.h](../Extended.config.h), and record settings changed in the
client or website. Uploading firmware does not necessarily replace saved
runtime values with the defaults in those files.

## Check what is saved

| Setting | What to check after an update or restart |
| --- | --- |
| Runtime axis settings | Active scale, direction, driver current, microsteps, and other enabled runtime parameters. |
| Site and clock | Correct date, time, UTC offset, latitude, and longitude; check any fitted RTC battery. |
| Park and coordinate reference | Park state is separate from coordinate trust. A saved destination is not proof of the mount's physical position. |
| Absolute encoder origins / coordinate memory | The fitted position source must have a valid origin and accepted position. |
| PEC | A new correction table needs an explicit save; recording alone does not persist it. |
| Accessory memory | Remembered output states and positions can affect behavior immediately after restart. |

## Before and after updating

1. Stop motion and record active settings, park/reference state, and any origin
   or calibration information needed to restore the installation.
2. Keep the configuration files for the working build. Review changes before
   applying a configuration from another controller.
3. Upload, reconnect, and inspect active values. If an edited axis default
   appears ignored, check whether saved runtime axis settings are enabled.
4. Follow [Startup setup](STARTUP_AUTHORITY_NOTES.md) to confirm the physical
   coordinate reference before goto or unpark.
5. Test a short move and restart behavior before resuming normal operation.

Changing storage devices or formats does not transfer the old device's settings.
Expect to restore settings and establish origins/reference where required.

## Pico flash settings

With Arduino-Pico, `NV_DRIVER NV_DEFAULT` selects 4096 bytes of internal
flash-backed settings on RP2040/RP2350. No external EEPROM or separate EEPROM
library is needed for that default. An explicit `NV_DRIVER` overrides it;
Mbed builds retain the external AT24C32 default.

Flash writes use a delayed save, normally `NV_WAIT_MS 5000`. Allow pending
saves to finish before removing power. Make settings changes while stopped
and allow them to save before starting motion: flash commits pause execution.
The detailed commit behavior is in the [storage reference](reference/STORAGE.md).

Mount coordinate memory is a separate feature with its own FRAM and mechanical
requirements. Pico flash settings are not a replacement for that position
source; follow [Startup setup](STARTUP_AUTHORITY_NOTES.md).

## Deliberately reset settings

1. Stop motion and record settings you want to restore.
2. Set `NV_WIPE ON` in `Extended.config.h`, upload, and allow startup to finish.
   Wait a minute or two as directed in that file before switching off.
3. Set `NV_WIPE OFF` and upload again. Do not leave it enabled for normal use.
4. Restore settings and establish any required origins, home, and park reference
   before resuming motion.

Wiping can remove calibration, origins, park, and other saved data. Resolve a
reported storage fault before relying on retained coordinates; a reset of
settings is not a repair for faulty memory hardware.

[All setup guides](README.md)
