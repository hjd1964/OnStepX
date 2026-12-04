# Legacy SPI driver status

The shared-library TMC2130 and TMC5160 drivers can configure a module without
MISO. In that arrangement, SPI status monitoring is unavailable. Connect MISO
and assign its pin to use status feedback.

An all-zero SPI response leaves the previously reported status unchanged.
Consequently, a healthy status does not confirm that communication is still
working; loss of the return signal can leave an old healthy indication.

These two drivers are not currently selectable for OCS dome axes. The separate
TMC2240 driver requires MISO and checks for loss of communication.
