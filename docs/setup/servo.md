# Check and tune a servo drive

A servo uses an encoder to report position while OnStepX controls the motor.
Use the configuration supplied for the motor, encoder, and controller.
For a new custom drive, complete the
[technical configuration procedure](../../src/lib/axis/motor/servo/CONFIGURATION.md)
before powered testing.

## Verify scale and both directions

Test one axis at a time with a way to remove drive power.

1. With drive power limited or disabled as the mechanism permits, compare a
   known physical movement with the reported angle or focuser travel.
2. Check that the reported direction agrees with the physical movement.
3. Make a very brief low-speed powered move and check the direction.
4. Test Stop, reversal, and stationary holding.
5. Stop and remove drive power if movement runs away or becomes unstable.

Motor direction and encoder direction are separate settings. Correct those
and the travel scale before tuning. Absolute encoders also need a known
[physical origin](../operate/startup.md#first-time-origin-setup).

## Set output limits and tune

Keep the initial speed and output limits conservative. Tune one setting at a
time, recording the starting value so it can be restored. The common feedback
controls are P, I, and D; their displayed names depend on the client.

| Observation | Check after scale and direction are correct |
| --- | --- |
| Weak correction or large lag | Available drive output and a cautious increase in P |
| Repeated hunting | Excess P or I, mechanical play, and noisy feedback |
| Small settled offset | A small amount of I |
| Ringing after stopping | Reduce P; consider a small amount of D while watching noise |
| Abrupt tiny corrections | Minimum drive output and mechanical breakaway behavior |

Drive output limits are not measurements of current, torque, or watts.
Saved runtime tuning can override firmware defaults; check the active values.

## Controller speed and timing

Check short and long moves, reversals, slow tracking, Stop, and stable holding
with the expected load and normal communications active. Check fitted home and
limit switches before normal use. Use [speed checks](platform.md) when raising
the slew rate.

A faster controller cannot correct an incorrectly scaled encoder, insufficient
encoder resolution, or a delayed feedback connection.

## Optional calibration and advanced tuning

These tasks come after stable basic operation. Read their complete procedures
before enabling a feature that can start test motion.

| Task | Procedure |
| --- | --- |
| Measure DC drive breakaway and holding behavior | [DC calibration](../../src/lib/axis/motor/servo/README.md#calibrate-one-dc-servo) |
| Check measured encoder speed | [Velocity checks](../../src/lib/axis/motor/servo/CONFIGURATION.md#verify-encoder-velocity) |
| Enable an inner DC velocity loop | [Velocity PI setup](../../src/lib/axis/motor/servo/README.md#optional-dc-velocity-pi) |
| Evaluate experimental encoder learning | [Learning checks](../../src/lib/axis/motor/servo/CONFIGURATION.md#evaluate-encoder-learning) |

Continue with [startup](../operate/startup.md), then
[a nearby goto](../operate/goto.md) and [park/restart checks](../operate/park.md).

[Documentation home](../README.md)
