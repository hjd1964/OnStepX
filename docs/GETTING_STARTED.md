# Controller Setup

Use this guide to upload OnStepX, connect a client, and prepare for the first
motion tests. Configure the mount and accessories using the linked guides.

## Match the controller

Open `OnStepX.ino` in the Arduino IDE. Select the processor board and upload
port matching the actual controller, then set `PINMAP` in
[Config.h](../Config.h). The pinmap selects connector and peripheral assignments;
the IDE board selection selects the processor and core. Both must match.

The checked-in configuration may describe an existing installation. Review
its board, driver models, axis scales, and enabled features for your hardware.
Leave unused accessories and unconnected inputs OFF.

Use [Platform setup](PLATFORM_NOTES.md) to check timer/PIO support. For Pico
PIO use the Arduino-Pico core; Mbed builds do not provide that backend.
Install libraries required by the selected drivers, clock, and sensors.
Keep copies of both configuration files before changing an existing controller.

## Configure the connected motors

- For step/dir mount axes, follow [Mount axes](MOUNT_SETUP.md).
- For encoder-feedback drives, follow [Servo setup](SERVO_SETUP.md).
- For accessories, follow [Rotator and focusers](ROTATOR_FOCUSER_SETUP.md) or
  [Auxiliary features](AUXILIARY_SETUP.md).

Check logic levels, common grounds, power-stage wiring, and the actual pinmap
before powering a drive. Driver enable and direction levels must match the
connected module. Motor current comes from its power stage, not controller GPIO.

## Make the first connection

Start with the normal command port, usually USB, and match
`SERIAL_A_BAUD_DEFAULT` in the client. Use an OnStep-compatible client or a
serial terminal. A terminal query `:GVP#` should return the product name;
`:GVN#` returns the firmware version. See [Serial setup](SERIAL_NOTES.md).

`DEBUG` output may share the command port. Turn it OFF for normal client use,
or use a separate debug port. Unrelated debug text can prevent a client from
recognizing otherwise valid command replies.

Network setup depends on whether the controller supplies WiFi/Ethernet itself
or uses a separate SmartWebServer. Configure the correct device. For native
ESP32 radio operation, `SERIAL_RADIO` selects the supported radio mode; a
SmartWebServer has its own firmware and network settings. A working website
connection does not by itself confirm that its serial link to OnStepX works.

## Set clock, site, and position

1. Choose `TIME_LOCATION_SOURCE` for an installed RTC, GPS, or supported network
   clock, or supply date/time from the connected client.
2. Check the displayed date, time, UTC offset, latitude, and longitude before
   commanding a goto. Use the client's direction/sign conventions.
3. Check an RTC's battery and saved clock after power-off. A GPS needs a valid
   fix and its stabilization wait; see [GPS setup](SERIAL_NOTES.md#connect-a-gps-receiver).
4. Establish the mount's physical starting reference. The workflow depends on
   clutches, home switches, absolute encoders, coordinate memory, and saved park.
   Follow [Startup and position reference](STARTUP_AUTHORITY_NOTES.md).

A displayed coordinate is not evidence that the mount is physically there.
Do not reset home at an arbitrary orientation or reuse a parked reference after
independent movement of the axes.

## Upload and check

1. Verify the sketch and resolve the first configuration/compiler error.
2. Upload, reconnect, and check startup status before moving.
3. With room to stop, make short moves at low speed. Check direction, scale,
   sensor indications, and Stop in both directions.
4. Confirm startup readiness, then try a nearby reachable target using
   [Goto setup](GOTO_NOTES.md).
5. Check restart behavior and any saved runtime settings before normal use.

| Problem | Check first |
| --- | --- |
| Build fails | IDE board/core, pinmap, required libraries, and the first error. |
| No client connection | Correct device/port, baud, debug output, and network-to-controller link. |
| Goto or unpark is rejected | Date/time, site, coordinate trust, parked state, limits, and driver faults. |
| Motion direction or distance is wrong | Axis scale, microsteps, reversal, and saved runtime overrides. |
| A changed default has no effect | Active runtime settings and [storage behavior](NV_NOTES.md). |

[All setup guides](README.md)
