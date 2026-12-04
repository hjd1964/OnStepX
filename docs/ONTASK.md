# Timing Checks and Troubleshooting

Use this guide when movement becomes irregular under communications, guiding,
encoder, or accessory load. Start with the configured step-rate and platform
limits in [Platform setup](PLATFORM_NOTES.md).

## Make a useful comparison

1. Establish repeatable low-speed movement with a known scale and working Stop.
2. Increase one load at a time: the second motor, network traffic, guiding,
   encoder polling, or accessories.
3. Note whether the problem follows speed, a particular device, a communication
   event, or saving settings.
4. Check driver faults and physical STEP/DIR or PWM timing before adjusting
   control gains to compensate for a scheduling problem.

## Use the profiler

Set `DEBUG PROFILER` in `Extended.config.h`, choose the debug port/baud, rebuild,
and capture the output during the failing condition. Debug output can share a
command port; use a separate connection or stop the normal client while testing.

Task runtime and arrival statistics help locate expensive or late callbacks.
Hardware statistics cover interrupt-wrapper work, sometimes including software
prescaling interrupts; they do not measure the actual STEP pulse waveform.
Confirm pulse width and cadence with a scope or logic analyzer when validating
high rates.

Hardware timer allocation can fail, leaving a task in software. Inspect startup
messages and platform resource use if performance changed after enabling a
feature. Software task timing depends on callbacks yielding regularly;
interrupt callbacks must remain short and must not yield.

Return DEBUG to the intended normal setting after testing. Scheduler APIs,
priorities, timer allocation, backend resolution, and fallback behavior are in
the [OnTask reference](reference/ONTASK.md).

[All setup guides](README.md)
