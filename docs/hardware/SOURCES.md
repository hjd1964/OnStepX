# Board guide sources and coverage

The project maintainer authorized full import of these Wiki guides, subject to
any notices in the originals. Source author credits, named contributors,
schematic licenses, and other explicit notices are retained. The CNC shield
schematic has its own [CC BY-SA 3.0 notice and license](cnc/v3/README.md#cnc-shield-schematic-attribution).

The full board articles were retrieved on 2026-12-11. Each generation directory
contains its guide, local image files, and a `sources.json` record of image
origins, SHA-256 hashes, and the current OnStepX changes. Shared firmware upload
and mount-operation procedures remain in the task guides.

| Local full guide | Original | Source page credit | Local / source images |
| --- | --- | --- | --- |
| [MiniPCB v1 and v1.3](minipcb/v1/README.md) | [Wiki 3990](https://onstep.groups.io/g/main/wiki/3990) | Howard Dutton | 5/5 |
| [MiniPCB v2](minipcb/v2/README.md) | [Wiki 8768](https://onstep.groups.io/g/main/wiki/8768) | Howard Dutton | 1/2 |
| [MaxPCB v1](maxpcb/v1/README.md) | [Wiki 3992](https://onstep.groups.io/g/main/wiki/3992) | Howard Dutton | 1/1 |
| [MaxPCB v2](maxpcb/v2/README.md) | [Wiki 8960](https://onstep.groups.io/g/main/wiki/8960) | Howard Dutton | 1/1 |
| [MaxPCB v4](maxpcb/v4/README.md) | [Wiki 33523](https://onstep.groups.io/g/main/wiki/33523) | Howard Dutton | 20/20 |
| [MaxESP v3](maxesp/v3/README.md) | [Wiki 15166](https://onstep.groups.io/g/main/wiki/15166) | Howard Dutton | 4/4 |
| [MaxESP v4](maxesp/v4/README.md) | [Wiki 33520](https://onstep.groups.io/g/main/wiki/33520) | Howard Dutton | 23/23 |
| [MaxSTM v3 Blackpill](maxstm/v3/README.md) | [Wiki 26597](https://onstep.groups.io/g/main/wiki/26597) | Howard Dutton | 19/19 |
| [MaxSTM v3 onboard processor](maxstm/v3i/README.md) | [Wiki 24727](https://onstep.groups.io/g/main/wiki/24727) | Howard Dutton | 15/15 |
| [FYSETC E4 v1.0](fysetc-e4/v1.0/README.md) | [Wiki 32747](https://onstep.groups.io/g/main/wiki/32747) | Howard Dutton | 15/16 |
| [FYSETC S6 v1.2 and v2](fysetc-s6/v1.2-v2/README.md) | [Wiki 21159](https://onstep.groups.io/g/main/wiki/21159) | Howard Dutton | 7/8 |
| [BTT SKR PRO v1.2](btt-skr-pro/v1.2/README.md) | [Wiki 36080](https://onstep.groups.io/g/main/wiki/36080) | Howard Dutton | 31/31 |
| [CNC v3 with ESP32 D1 R32](cnc/v3/README.md) | [Wiki 19670](https://onstep.groups.io/g/main/wiki/19670) | Howard Dutton | 20/20 |
| [STM32 Bluepill carrier v1.x](bluepill/v1/README.md) | [Wiki 6408](https://onstep.groups.io/g/main/wiki/6408) | Howard Dutton | 14/14 |

## Board status

Board status combines the Wiki's [Deprecated Hardware](https://onstep.groups.io/g/main/wiki/35945)
section, checked on 2026-12-11, with the maintainer's updates on that date:
MiniPCB v1, MaxPCB v1/v2/v3/v3.5/v3.6, MaxESP v2/v3, the entire MaxSTM series, and BTT SKR PRO
are deprecated for new builds. The maintainer reports that SKR PRO boards are
no longer sold. These updates are identified separately from the imported Wiki
list in the [local overview](deprecated.md), which also distinguishes deprecated
hardware from boards limited to older OnStep releases. The maintainer confirmed
that FYSETC E4 is widely used.

MiniPCB v1.3 and v2 remain current; only v1 is deprecated in that family.

## Historical experimental generations

The project maintainer confirmed that MaxPCB v3 and v3.6 were experimental
designs used in a small number of controllers before development moved to v4.
Their generation pages retain brief setup notes for existing owners. Full
construction documentation for those experiments is outside this collection.

## Unavailable source images

The following broken source references are identified in their guides. They
are represented as text notices, so the local manuals contain no broken image
elements or remote image dependencies:

- **MiniPCB v2, illustration 2:** the source image or attachment could not be recovered from its published URL.
- **FYSETC E4 v1.0, illustration 6:** the source stores a browser-only `blob:` URL, not an image file.
- **FYSETC S6 v1.2 and v2, illustration 8:** the source image or attachment could not be recovered from its published URL.

## Current OnStepX adaptations

The import preserves the board-specific construction, wiring, parts, credits,
and errata. Current controller selections, built-in driver dependencies, weather
sensor selections, PPS/buzzer/feature setting names, and known memory units are
updated where applicable. Older Bluepill OnStep software procedures remain in a
labeled historical section alongside the current OnStepX procedure. Supplier
links, prices, and historical performance reports retain their original context.

[Controller families](README.md)
