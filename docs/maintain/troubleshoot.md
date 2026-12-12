# Diagnose a problem and recover

Stop unexpected motion before investigating it. Record the symptom and active
settings before changing configuration.

## Find the next check

| What you see | Start here |
| --- | --- |
| Firmware will not build or upload | [Board and firmware setup](../setup/controller.md) |
| No computer connection or a disconnected website | [Connection checks](../setup/connections.md#if-the-connection-fails) |
| GPS never sets time | [GPS checks](../setup/connections.md#connect-a-gps-receiver) |
| Wrong movement direction or travel | [Mount checks](../setup/mount.md#check-movement-and-reference) or [servo checks](../setup/servo.md#verify-scale-and-both-directions) |
| Goto, sync, or unpark is rejected | [Startup readiness](../operate/startup.md), then [goto rejection](../operate/goto.md#if-a-goto-is-rejected-or-stops) |
| Home searches the wrong way or fails | [Home checks](../operate/home.md#if-home-fails) and [switch indications](../setup/inputs.md#test-before-relying-on-the-input) |
| A motor, encoder, or memory fault is reported | [Fault recovery](#recover-after-a-fault) |
| Movement becomes irregular | [Compare the conditions](#investigate-irregular-motion) |
| Servo hunts or lags | [Tuning checks](../setup/servo.md#set-output-limits-and-tune), after scale and direction |
| Temperature or humidity is missing | [Sensor checks](../setup/weather.md#check-ambient-readings) |
| A changed firmware setting appears ignored | [Check active saved settings](settings.md) |
| Positions do not survive restart | [Saved settings](settings.md), then [park/reference checks](../operate/park.md#position-accuracy-and-faults) |

## Recover after a fault

Clearing an error does not prove the mount still knows its physical position.
Resolve the cause, restart, and complete the normal
[starting-position procedure](../operate/startup.md) before goto, sync, or unpark.

### Settings-memory faults

A memory fault can make saved origins, positions, or park information unusable.
Back up what can be recovered before resetting settings. Repair or replace faulty
hardware where needed; wiping settings does not repair a failed memory device.
After repair, restore the setup and establish the required origins again.

### Motor or encoder faults

With power off, check cables and connectors, then resolve the reported driver
or encoder problem. A fault can invalidate the position reference even if the
mount was parked or disabled at the time.

After loss of motor/driver power, restore that supply and restart OnStepX.
Do not reset just the motor supply while leaving the controller running:
motor and encoder initialization may need to run again.

A limit stop or StallGuard stop alone is different from a motor/encoder fault.
Inspect the cause and physical position before resuming.

## Gather a useful fault log

Record the controller model/revision, firmware version, displayed error, starting
position, and exact operation that failed. Include whether the problem follows
an update or hardware change.

If more detail is needed, capture startup diagnostics through the failed
operation. Builders can use [debug capture instructions](../../src/lib/debug/README.md#capture-onstepx-diagnostics).
Return diagnostic output to its normal setting after testing so it does not
interfere with client communication.

## Investigate irregular motion

1. Reduce speed and check brief repeatable movements with a working Stop.
2. Check power, mechanical resistance, motor current, and driver temperature.
3. Add one condition at a time: the second motor, network traffic, guiding,
   or another accessory.
4. Note whether the problem follows speed, a device, communication, or saving settings.
5. Use [speed checks](../setup/platform.md) and repeat under the expected load.

Report the repeatable conditions before changing servo gains to compensate.
If controller timing needs investigation, the
[profiler instructions](../../src/lib/debug/README.md#capture-onstepx-diagnostics)
and [scheduler reference](../../src/lib/tasks/README.md) are for the builder.

After resolving the cause, repeat the failed task's checks. Reestablish the
starting position whenever its reference was lost.

[Documentation home](../README.md)
