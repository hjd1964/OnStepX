# Using an older controller

Deprecated boards are generally discouraged for new builds. This list combines
the OnStep Wiki's [Deprecated Hardware](https://onstep.groups.io/g/main/wiki/35945)
section with the project maintainer's updated classifications below. Most still have
OnStepX support; this label does not mean an existing controller must be replaced.
Check its exact processor, revision, and feature requirements before updating.

## Maintainer updates

The following classifications were confirmed by the project maintainer on
2026-12-11, extending the imported Wiki's list.

| Deprecated board or series | Existing controllers and documentation |
| --- | --- |
| MiniPCB v1 | Deprecated; [shared v1/v1.3 guide](minipcb/v1/README.md). MiniPCB v1.3 and v2 remain current. |
| MaxPCB v1 and v2 | OnStepX mappings retained; [v1 guide](maxpcb/v1/README.md) and [v2 guide](maxpcb/v2/README.md). |
| MaxPCB v3/v3.5 and v3.6 | Experimental generations superseded by v4; [v3/v3.5 notes](maxpcb/v3/README.md) and [v3.6 notes](maxpcb/v3.6/README.md). OnStepX mappings retained. |
| MaxESP v2 | [Historical generation notes](maxesp/v2/README.md). This source tree has no `MaxESP2` controller selection. |
| MaxESP v3 | Deprecated; OnStepX mapping and the [full v3 guide](maxesp/v3/README.md) remain available. MaxESP v4 is the current generation. |
| Entire MaxSTM series | Deprecated, including both [Blackpill](maxstm/v3/README.md) and [onboard-processor](maxstm/v3i/README.md) assemblies. Their OnStepX mappings remain available. |
| BTT SKR PRO | Deprecated because the boards are no longer sold, as reported by the maintainer. OnStepX support and the [v1.2 guide](btt-skr-pro/v1.2/README.md) remain available. |

## Imported Wiki classifications

| Board listed by the Wiki | OnStepX and local documentation |
| --- | --- |
| WeMos R32 with CNC v3 shield | Supported as `CNC3`; [full guide](cnc/v3/README.md). The Wiki cautions about regulator quality on some R32 boards. |
| FYSETC S6 | Supported; [v1.2/v2 guide](fysetc-s6/v1.2-v2/README.md). Match the revision and installed wiring. |
| MaxPCB2 | Supported with Teensy 3.5/3.6; [v2 guide](maxpcb/v2/README.md). |
| STM32 Blue Pill | [Full guide](bluepill/v1/README.md); processor variant and available flash limit current OnStepX configurations. |
| RAMPS and MKS Gen-L | No OnStepX support. The Wiki directs owners to older OnStep release 4.24. These are not firmware selections in this project. |

The **FYSETC E4 is widely used** and is not on that deprecated list. Its
[full local guide](fysetc-e4/v1.0/README.md) covers assembly and current OnStepX setup.

[All controller guides](README.md) · [Install firmware](../setup/controller.md)
