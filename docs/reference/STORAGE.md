# Storage Layers and Commit Behavior

Use [Saved settings](../NV_NOTES.md) for backup, upgrade, reset, and platform
defaults. This page describes the storage architecture behind those operations.

## Device, shim, volume, and records

`nv()` owns the selected device plus any cache/delayed-commit shim. `device()`
accesses the raw backend; `active()` accesses the shimmed interface used by
the volume manager. Named partitions hold general KV records and feature data
such as the PEC table. `NV_USE_KV32` selects the KV16 or KV32 record layout;
application code uses the common `KvPartition` interface.

I2C EEPROM/FRAM normally uses the cache shim; emulated EEPROM normally uses
the delayed-commit shim. Native AVR EEPROM normally has no shim. Backend
selection and record layout are separate choices; changing either does not
migrate another device's contents or translate its records automatically.

## Delayed commit and busy gate

The emulated backend buffers writes in RAM. The delayed shim schedules commit
after a quiet period (`NV_WAIT_MS`, normally 5000 ms), with a default hard
latency bound of three hours for a continuing write burst. A zero delay means
commit on the next poll, not immediate persistence during the write call.

The library's `nv().setGate(&busy)` can suspend background servicing. OnStepX
does not currently install that gate, so a delay alone does not prevent flash
commit during motion. Flash erase/program pauses execution. The raw Pico
backend's commit is synchronous; unchanged data does not cause a flash write.
An explicit commit is a barrier attempt rather than another delayed request.

A failed delayed commit is retried twice, one second apart. After the third
failed attempt, automatic commits stop while buffered work remains pending.
New writes do not reset that retry budget. An explicit successful commit clears
failure/pending state. `commitDone()` is false while work remains scheduled or
failed; successful RAM writes alone do not prove persistence.

Coordinate-memory records have their own validity/authority requirements;
see [position sources](MOUNT_CONTROL.md#position-sources-and-trust).
PEC separates control settings from its explicitly saved table; see
[PEC persistence](PEC_PROCESSING.md#buffer-and-persistence).

## Sources

- [Nv.h](../../src/lib/nv/Nv.h), [Nv.cpp](../../src/lib/nv/Nv.cpp), and
  [NvConfig.h](../../src/lib/nv/NvConfig.h)
- [Delayed shim](../../src/lib/nv/device/ShimDelayedCommit.h) and
  [Pico backend](../../src/lib/nv/device/EepromEmuPico.h)
- [Shared library notes](../../src/lib/nv/README.md)

[Advanced topics](README.md)
