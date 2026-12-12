# Software SPI mode 3

[SoftSpi](SoftSpi.h) implements CPOL=1, CPHA=1, MSB-first transfers used by
motor-driver code. `init(mosi, sck, cs, miso)` stores assignments and returns
false if MOSI, SCK, or CS is OFF. MISO may be OFF for write-only operation;
`outOnly()` reports that choice and received bits then read as zero.

Call `begin()` to prepare the pins and assert CS, `transfer()` or `transfer32()`
for a complete byte/word, and `end()` to deassert CS. `pause()` cycles CS between
conversations. The implementation uses GPIO helpers and explicit 1 us delays;
actual throughput also includes GPIO/core overhead. It runs synchronously in
the caller and does not yield, allocate a task, or arbitrate access to shared pins.

Use the correct SPI mode for the device and serialize access to shared signals.
A write-only transfer cannot detect a missing device. This small helper is
separate from the native [TMC transport](../tmc/Transport.h) and the environment
drivers' SPI adapters; changes here do not automatically change those paths.

Implementation: [SoftSpi.cpp](SoftSpi.cpp). Pin/transport selection for OnStepX
motor modules belongs in [Stepper wiring](../../../docs/setup/driver-wiring.md).
