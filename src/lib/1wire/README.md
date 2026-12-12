# Shared 1-Wire bus

[1Wire.h](1Wire.h) declares the global `oneWire` bus; [1Wire.cpp](1Wire.cpp)
constructs it on `ONE_WIRE_PIN`. It is compiled when DS1820 devices are present
or `GPIO_DEVICE` selects DS2413.

This section wraps the external OneWire library identified in the header. It
does not implement probe discovery, temperature conversion, or GPIO semantics.
Those belong to the temperature consumer and [DS2413 adapter](../gpioEx/ds2413/Ds2413.cpp).

All consumers share the same physical bus and object. Coordinate transactions
in the application's normal execution context; this wrapper provides no task,
arbitration, timeout policy, or independent device-health flag. Device addresses
and results must be checked by the consumer.

For OnStepX probe selection, wiring, and discovery, use
[Weather and temperature setup](../../../docs/setup/weather.md#add-a-focuser-or-dew-heater-probe).
