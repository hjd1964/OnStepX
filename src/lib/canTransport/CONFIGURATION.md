# Connect and test CAN peripherals

Use CAN to connect a remote rotator, focuser, or auxiliary feature board to the
main controller. Configure and test one feature family and one node first.
This peripheral interconnect remains experimental; verify the complete system.

## Plan the feature roles

| Build | Setting for the selected family | What it does |
| --- | --- | --- |
| Main controller | `CAN_ROTATOR ON`, `CAN_FOCUSER ON`, or `CAN_FEATURES ON` | Provides the client-facing control and proxies it over CAN. |
| Remote board | The corresponding setting `REMOTE` | Hosts and serves the actual local feature. |

On the main controller, do not also configure a local implementation of a
feature family selected as a CAN proxy. A remote board must configure the
local motor/output it serves. Remote focusers need the appropriate
`CAN_FOCUSER_NUMBER`; avoid conflicting feature/node assignments.

## Wire the bus

Use the actual controller's CAN interface and a compatible transceiver.
Daisy-chain CAN_H, CAN_L, and the required ground/reference. Terminate the
physical bus at its two ends, normally with 120 ohms at each end, rather than
adding termination at every node.

Verify the pinout at both ends before attaching a modular cable. The telescope
CAN connector can also carry power; it is not an Ethernet interface. Connector
pin numbering and orientation must match the actual boards. Existing interconnects
use RJ12 or GX12-6 with this six-pin signal order:

| Pin | Signal |
| --- | --- |
| 1 | GND |
| 2 | +12V |
| 3 | CAN_L |
| 4 | CAN_H |
| 5 | +12V |
| 6 | GND |

Use suitable twisted-pair cable for the CAN pair. Check connector/cable current
ratings and the power arrangement of every board before joining supplies.

## Configure matching interfaces and rates

Each controller needs the `CAN_PLUS` selection appropriate to its board.
The existing examples use `CAN2_TEENSY4` on a Teensy 4.x ST4 interface; do not
copy that interface selection onto a different processor.

A matching example rate/pacing setup is:

```cpp
#define CAN_BAUD 250000
#define CAN_SEND_RATE_MS 2
#define CAN_RECV_RATE_MS 10
```

Use the same bus baud on all nodes. Set only the feature role needed on each
board, then configure its actual local driver, scale, limits, or output pins.

## Check one node at a time

1. Check each remote motor/output locally at low speed or power first.
2. Connect the main controller and one node with correct termination.
3. Confirm discovery/presence through the normal client interface.
4. Test a short move/output change and Stop, including the expected direction
   and units.
5. Check behavior when a node loses power or the cable is removed, then test
   reconnection before adding more nodes.

If a feature is missing, check power, interface selection, baud, role, local
feature configuration, and focuser numbering. Intermittent presence suggests
wiring/termination or timing/load problems. A discovered node is not proof
that its scale, limits, or stop behavior is correct.

For command forwarding, heartbeat presence, and runtime latency, see
[CAN transport behavior](../../../docs/reference/transports.md#can-proxy-dispatch-and-heartbeats).

## Continue

After one node works, add the remaining nodes one at a time and repeat
[rotator/focuser](../../../docs/setup/rotator-focuser.md) or [output](../../../docs/setup/accessories.md) checks for each feature.

[Documentation home](../../../docs/README.md)
