# Frame rate and input delay · 1.0

[Technical documentation](../README.md#documentation) · [Release 1.0](../CHANGELOG.md)

The game runs at 30 fps on every platform. Emulator figures assume 60 Hz. The PlayStation figures come from SwanStation or Beetle PSX, as named. Beetle Saturn, NeoCD and FBNeo ran the other versions.

## Contents

- [Input delay](#input-delay)
- [Decoding ahead](#decoding-ahead)
- [Six missions in an emulator](#six-missions-in-an-emulator)
- [MiSTer](#mister)
- [Matched fights](#matched-fights)
- [What a late frame is](#what-a-late-frame-is)

## Input delay

The table gives the time from pressing Jump to the first visible movement. It varies because the game reads the controller once per frame and the press can fall anywhere in between. Controller and display delay are not included.

| Version | Delay |
| --- | ---: |
| Saturn | 133–150 ms |
| Original PlayStation | 117–133 ms |
| Restored, 2 MB Optimal and Full, 8 MB | 83–100 ms |
| Neo Geo MVS, Neo Geo CD | 83–100 ms |

The original builds a frame, waits for the refresh, swaps the buffers and only then sends the finished display list to the GPU. That list becomes visible at the following swap, one game frame later.

| Step | Original | Restored |
| ---: | --- | --- |
| 1 | Read input, build frame N | Read input, build frame N |
| 2 | Wait for the refresh | GPU draws frame N |
| 3 | Swap, showing frame N−1 | Wait for the refresh |
| 4 | GPU draws frame N | Swap, showing frame N |

The change is two edits in the main loop. The wait at `0x80021DBC` now calls `hook_vsync_frame`, which draws first. The old draw call at `0x80021E34` is removed.

## Decoding ahead

Drawing before the swap leaves less time for new sprites. While the GPU works through the list, the CPU decodes strips that the coming poses will need. It starts a decode only when enough scanlines are left before the refresh.

In Full, a table lists likely strips for the next four frames. Mission 5 also ranks which strips to keep, and Mission 6 uploads two large wrecks in advance.

## Six missions in an emulator

Beetle PSX, 2 MB, Full, all six missions in one run. 367 of 76,105 frames outside the loads were late. The average was 29.92 fps and the longest late frame took four refreshes.

The first 1,280 frames of Mission 5, with the same input in each mode:

| Mode | Late frames | Average fps |
| --- | ---: | ---: |
| Off | 0 | 30.00 |
| Optimal | 5 | 29.94 |
| Full | 5 | 29.94 |

## MiSTer

Release 1.0, 2 MB, Full. The game's own counters recorded each interval between frames. The figures exclude the one load in each mission.

| Mission | Frames | Late | Average fps |
| --- | ---: | ---: | ---: |
| 1 | 4,682 | 389 | 28.26 |
| 2 | 22,895 | 116 | 29.92 |
| 3 | 28,903 | 245 | 29.86 |
| 4 | 6,319 | 27 | 29.93 |
| 5 | 4,416 | 31 | 29.88 |
| 6 | 21,903 | 219 | 29.84 |
| All | 89,118 | 1,027 | 29.79 |

Mission 1 varied between runs. An earlier run of the same build recorded 29.70 fps there. The test driver reads memory and takes screenshots while the game runs, which can add late frames. The 8 MB build has no counters of this kind.

## Matched fights

The lowest frame rate in any one second of the same scene. The versions follow slightly different paths through a fight, so enemies and explosions are not identical.

| Scene | Other versions | | Restored |
| --- | --- | --- | --- |
| Mission 1, the village | Saturn 29 | MVS 24 | 2 MB Full 30 |
| Mission 1, the stilt house | Saturn 30 | MVS 19 | 8 MB Full 29 |
| Mission 1, the fuel drum | Saturn 22 | MVS 15 | 2 MB Full 23 |
| Mission 4, the ambush | Original PlayStation 29 | MVS 21 | 2 MB Full 30 |
| Mission 5, city streets | Original PlayStation 30 | MVS 30 | 2 MB Full 30 |
| Mission 6, across the bridge | Original PlayStation 30 | MVS 20 | 8 MB Full 30 |

2 MB Optimal reached a low of 28 fps at the fuel drum.

## What a late frame is

A frame should stay on screen for two refreshes. A late frame stays for three or more, and the game slows down for that moment because its logic runs once per frame.

The FPS meter in EX OPTIONS shows the frames of the last second.
