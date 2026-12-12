# CRC helpers

[Crc.h](Crc.h) supplies stateless incremental `init()`, `updateByte()`,
`update()`, and `compute()` operations. CRC32 also exposes `final()`; its
incremental state must be finalized once after the last update.

| Class | Algorithm |
| --- | --- |
| `Crc8` | CRC-8/ATM, polynomial 0x07, initial zero, no reflection or final XOR. |
| `Crc16` | CRC-16/CCITT-FALSE, polynomial 0x1021, initial 0xFFFF. |
| `Crc24` | CRC-24/OPENPGP, polynomial 0x864CFB, initial 0xB704CE, 24-bit result. |
| `Crc32` | Reflected IEEE CRC32, polynomial 0xEDB88320, initial 0xFFFFFFFF, complemented result. |

Byte-array lengths are uint16. The caller owns the buffers and must provide
valid storage for that length. Salted ASCII helpers concatenate their arguments
without separators; null strings are treated as empty. Choose unambiguous input
boundaries where concatenated names form identifiers.

CRC8/16/32 block updates call `tasks.yield()` every `CRC_YIELD_BYTES` (default
64); zero disables that behavior. They can therefore allow other cooperative
work to run and must not be used from ISR context with yielding enabled.
The table-driven CRC24 block update does not yield. Its table is stored in AVR
program memory where applicable and defined in [Crc.cpp](Crc.cpp).

No initialization task or dynamic allocation is needed. A matching checksum
detects the errors covered by that algorithm; it is not authentication.
