# Commands and Connection Checks

For normal setup, use the client controls and the [setup guides](README.md).
The complete protocol tables are in the
[OnStepX command reference](reference/COMMAND_REFERENCE.md).

## Check a terminal connection

Connect to the configured command port/baud and send one command at a time:

| Command | Expected use |
| --- | --- |
| `:GVP#` | Read the product name. |
| `:GVN#` | Read the firmware version. |
| `:GU#` | Read mount status when the mount feature is present. |
| `:Q#` | Stop slews / abort an active goto. |

Commands normally start with `:` and end with `#`. Replies vary: some end in
`#`, some are single numeric results, and some operations have no reply.
Check the specific table instead of assuming every reply ends in `#`.
An accepted movement request is not arrival confirmation.

A command can be absent when its feature is not compiled in. Use the current
[protocol rules](reference/COMMAND_REFERENCE.md#protocol-basics) and subsystem
tables for return codes and parameter formats. Keep debug text off the command
stream during normal client operation.

[All setup guides](README.md)
