# Connect a remote accessory controller

A compatible CAN connection lets OnStepX operate a focuser, rotator, or other
accessory on another controller. This peripheral feature is experimental;
test the complete installation before relying on it.

## Connect compatible equipment

Use controllers and a cable specified for the same CAN connection.
Check which device supplies power before connecting them. These connectors
can carry power and are not interchangeable with Ethernet or ordinary
hand-controller connections.

Switch off before making connections. Start with the main controller and one
remote accessory. Follow the equipment's instructions for end-of-cable
termination and any separate accessory supply.

## Check the accessory

1. Connect the client normally to the main controller.
2. Confirm the remote accessory appears.
3. Test a short movement at low speed, or a low output level.
4. Check direction, travel units, and Stop.
5. Test the expected behavior after loss of remote power or communication.
6. Check reconnection before adding another accessory.

A discovered accessory can still have an incorrect travel scale or limit.
Complete [focuser/rotator checks](rotator-focuser.md) or
[output checks](accessories.md) for each device.

## Configure a new build

The main controller forwards commands; the remote controller operates the
equipment. Configure the feature on the remote controller and select the matching
remote role on the main one. Avoid duplicate assignments and check focuser
numbering.

Interface selection, wiring, roles, and matching communication rates are in the
[CAN configuration guide](../../src/lib/canTransport/CONFIGURATION.md).
Use that guide when building the interconnect rather than inferring cable wiring
from connector shape.

[Documentation home](../README.md)
