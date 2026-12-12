# Command framing and channel wrappers

[Buffer](BufferCmds.h) accepts a byte stream and exposes command, parameter,
and sequence C strings. Feed bytes through `add()` and consume completed frames
before `flush()`/subsequent reuse. Returned pointers belong to the object.
It uses fixed 80-byte frame storage; overflow and embedded NUL discard the
frame through its terminating `#`, preventing execution of a truncated prefix.

Frames begin with `:` or `;` and end with `#`. Spaces, CR, and LF are ignored.
An initial byte `0x06` maps to the working-mode query. Semicolon frames carry
an additive byte checksum as two uppercase hex characters and a sequence byte.
Checksum errors preserve reply metadata and produce an internal error command;
the application processor owns reply construction and dispatch.

[SerialWrapper](SerialWrapper.h) presents configured command channels through
Arduino `Stream`. A shared allocation mask assigns channels across translation
units; `available(bool &newClient)` also reports acceptance of a new TCP client.
The underlying [serial implementations](../serial/README.md) retain their own
buffer, timeout, and connection behavior. Wrapper creation does not create
another hardware UART. Port ownership must remain consistent with pinmap roles.

[CommandErrors.h](CommandErrors.h) defines shared error values. This directory
does not define all OnStepX commands: application dispatch is in
[ProcessCmds.cpp](../../libApp/commands/ProcessCmds.cpp) and feature handlers.
Use the [command reference](../../../docs/reference/commands.md) for
the supported external protocol and reply conventions.
