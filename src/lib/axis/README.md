# Axis motion control

[Axis](Axis.h) combines a supplied [Motor](motor/Motor.h), coordinate scale,
software bounds, home/limit inputs, acceleration, and automatic motion.
It is built when `MOTOR_PRESENT` is defined. Construct with an axis number
1-9, persistent pin/settings objects, a measure type, and arrival tolerance.
Call `init(motor)` and check its result before issuing motion. Successful
initialization is retained; later calls must use the same motor object.

## Coordinates and motion

Public measure-based positions/rates use the constructor's radians, degrees,
or microns; `Steps` methods use the motor's tracking-coordinate step scale.
`stepsPerMeasure` converts between them. Keep motor position, index offset,
instrument coordinate, and target distinct. Setting an instrument coordinate
changes its reference; `resetPositionSteps()` also resets target/backlash/index
state through the motor. Absolute-encoder initialization has additional authority
constraints in the servo implementation.

Configure slew rates and acceleration before `autoGoto()`, `autoSlew()`, or
`autoSlewHome()`. Check returned `CommandError`. Stop uses normal deceleration;
abort uses the separately configured abort rate. `motionCompleted()` distinguishes
normal arrival/search completion from merely having no active slew. `poll()`
services motion state through OnTask; motor pulse generation and servo feedback
have separate timing paths. Initialization allocates tasks and Sense entries.

## Inputs, limits, and power

Home/min/max use [Sense](../sense/README.md). `setHomeReverse()` changes home
interpretation above the electrical filter. A shared min/max pin is marked
`commonMinMaxSense`; `LIMIT_SENSE_STRICT` changes how such nondirectional input
blocks movement. Software coordinate limits and sensed limits are separate
checks. `motionError()` also considers motor status. Enabling motion and
standstill power management ultimately call the motor's driver interface.

## Motor implementations

| Component | Technical reference |
| --- | --- |
| Timer and PIO STEP/DIR | [Step/dir motors](motor/stepDir/README.md) |
| Encoder feedback and DC/TMC servo control | [Servo motors](motor/servo/README.md) |
| Native TMC chip/register access | [TMC drivers](../tmc/README.md) |
| Learned TMC load detection | [StallGuard model](motor/stepDir/tmc/STALLGUARD.md) |
| External drives | [ODrive](motor/oDrive/ODrive.h), [ODrive new protocol](motor/oDrive/ODriveNew.h), [KTech](motor/kTech/KTech.h) |

Axis parameters combine axis scale/bounds with motor-specific parameters; use
the runtime parameter interface rather than assuming an index layout.
Persistence uses [NV](../nv/README.md). Tests include
[axis brake checks](../../../tests/check_axis_brake.py) and application motion
checks under `tools`; physical direction, stopping distance, and fault inputs
still require checks on the mechanism.

Mount-level startup trust, home resets, goto routing, and park behavior belong
in [Mount control](../../../docs/reference/mount-control.md). Begin installation
with [Mount setup](../../../docs/setup/mount.md) or
[Rotator/focuser setup](../../../docs/setup/rotator-focuser.md).
