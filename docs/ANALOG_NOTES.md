# Analog Input and PWM Setup

Use this guide when configuring analog threshold inputs, temperature sensors,
or adjustable outputs. Check the circuit's voltage range against the controller
before connecting it.

## Threshold inputs

OnStepX home/limit/park sensing can use an analog-capable pin with a threshold:

```cpp
#define AXIS1_SENSE_HOME (HIGH | THLD(512) | HYST(20))
```

The pin is assigned separately. Thresholds use the common 0-1023 scale. This
example becomes HIGH at 532 or more and LOW at 492 or less; inside the band it
keeps its previous state. With HIGH selected, HIGH means active. The hysteresis
here is input counts, not milliseconds. Follow [Sense setup](SENSING_NOTES.md)
to check the input before using it for movement control.

## Temperature measurements

Choose the supported sensor for `FOCUSER_TEMPERATURE` or `FEATUREn_TEMP` and
use the actual sensor identifier or thermistor choice. Compare the displayed
temperature with a known measurement, then check another temperature before
relying on compensation or heater control.

For sensor selection, wiring, and ambient measurements, follow
[Weather and temperature setup](WEATHER_SETUP.md).

## Adjustable outputs

`FEATUREn_PURPOSE ANALOG_OUT` accepts a logical value from 0 to 255. The
firmware maps it to the platform's PWM range. Check output behavior with the
actual load driver; PWM duty is not a measured voltage, current, or power.

PWM frequency and resolution are shared on some platforms. Changing a global
setting can affect other outputs, including servo PWM. Keep changes at startup
and use values accepted by configuration validation. Follow
[Auxiliary setup](AUXILIARY_SETUP.md) or [Servo setup](SERVO_SETUP.md) for the
connected equipment.

API units, ADC normalization, and PWM constraints are in the
[analog reference](reference/INPUT_OUTPUT.md).

[All setup guides](README.md)
