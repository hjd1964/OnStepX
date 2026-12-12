# Use accessory outputs and dew heaters

A supporting website or hand controller can operate accessories configured
on your controller. Available controls depend on the fitted hardware.

## Check a switchable or adjustable output

1. Identify the output by its configured name and physical connector.
2. Check the accessory's power requirement against the controller's specification.
3. Start with the output off, connect with power removed, then restart.
4. Test on/off or a low adjustable level before normal operation.
5. Check what happens after restarting the controller.

An adjustable output level is a control setting, not a measurement of watts or
current. A saved on-state can switch equipment on again after restart.

## Configure a new accessory

A builder assigns an unused feature slot, its displayed name, operating purpose,
and startup state in [Config.h](../../Config.h). Keep unused slots off and
disable remembered state while checking the installation.

Use a board output and switching circuit rated for the accessory.
For custom electrical assignments and adjustable-output settings, follow the
[auxiliary configuration reference](../reference/input-output.md#auxiliary-output-configuration).

## STM32 cover servos and adjustable outputs

On some STM32 core board variants, the Arduino Servo library used by
`COVER_SWITCH` and SoftwareSerial used for GPS or motor-driver UART reserve the
same timer. This can prevent either library from working. Check the
[STM32 timer reservations](../../src/lib/tasks/BACKENDS.md#stm32-library-and-pwm-conflicts)
before combining them; a hardware GPS UART alone does not remove the linked
SoftwareSerial timer object.

On the deprecated FYSETC S6/S6 v2, hardware PWM on AUX1, AUX2, or AUX6 shares
TIM1 with OnTask and can disrupt motor timing. Use ordinary digital on/off
switching on those outputs, or choose an output that avoids the timer conflict.

## Dew heaters and remote boards

Verify plausible ambient temperature and humidity before relying on dew-point
control. If a separate surface probe is fitted, confirm that warming that
physical probe changes the correct displayed reading. Follow
[temperature-sensor checks](weather.md).

Test a modest heater output and check the actual heater and power supply.
The displayed control level alone does not confirm that heat reaches the optic.

If the accessory lives on another controller, complete
[remote accessory checks](can-peripherals.md) as well.

Before unattended operation, [check saved settings](../maintain/settings.md)
and confirm the intended restart behavior.

[Documentation home](../README.md)
