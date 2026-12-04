# Advanced Topics and Technical Reference

Use the [setup guides](../README.md) for installation, configuration, testing,
and operation. Follow their links here when you need to understand a specific
algorithm, state transition, timing constraint, or protocol detail.

## Motion and feedback

| Topic | Details |
| --- | --- |
| [Mount state and motion](MOUNT_CONTROL.md) | Position authority, goto routing/rebasing, home resets, park electrical phase, brake fault sequencing. |
| [Servo control](SERVO_CONTROL.md) | Feed-forward, inner velocity PI, DC calibration, parameter layout, and encoder/PWM budgets. |
| [Encoder velocity](ENCODER_VELOCITY.md) | Timing sources, count/period blending, starts/reversals, fallback, and tick limits. |
| [Encoder learning](ENCODER_LEARNING.md) | Sinusoidal fit, spatial sampling, confidence limits, analysis cost, and validation evidence. |
| [PEC processing](PEC_PROCESSING.md) | Table/index state, guide integration, repeat averaging, and circular playback filtering. |
| [StallGuard load model](STALLGUARD.md) | TMCStepper load measurements, learned bins, trip calculation, ramp allowances, and compile-time controls. |

## Timing, interfaces, and storage

| Topic | Details |
| --- | --- |
| [Platform timing and PIO](PLATFORM_NOTES.md) | Hardware resources/resolution, configured rate limits, pulse-engine calculations, edge accounting, and fault handling. |
| [OnTask contracts](ONTASK.md) | Cooperative priorities, scheduling modes, interrupt callbacks, allocation failure, and profiler interpretation. |
| [Input/output internals](INPUT_OUTPUT.md) | Sense registration/state transitions, ADC units, and PWM resource sharing. |
| [Stepper driver wiring](STEPPER_DRIVER_WIRING.md) | STEP/DIR/enable, mode-pin mapping, UART addressing, SPI readback, and fault connections. |
| [Transport behavior](CONNECTIONS.md) | Serial/library ownership, runtime transaction cost, CAN dispatch, and heartbeat presence. |
| [Storage](STORAGE.md) | Device/shim/volume layers, delayed commits, busy gates, and failure handling. |
| [Command protocol](COMMAND_REFERENCE.md) | Frames, replies, error codes, command tables, and remote variants. |

[All setup guides](../README.md)
