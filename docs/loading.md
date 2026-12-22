# Loading · 1.0

[Technical documentation](../README.md#documentation) · [Release 1.0](../CHANGELOG.md)

## Contents

- [The original disc](#the-original-disc)
- [Optimal and Off on 2 MB](#optimal-and-off-on-2-mb)
- [Full on 2 MB](#full-on-2-mb)
- [Full and Off on 8 MB](#full-and-off-on-8-mb)
- [The canyon in Mission 4](#the-canyon-in-mission-4)

## The original disc

A mission script can ask for new graphics while you play. The game shows NOW DATA LOADING, stops the sound and reads the next sprite table, sprite strips and background. Missions 2 to 6 have three sprite sets, numbered 0 to 2 in the file names. Mission 1 has one set and three backgrounds.

## Optimal and Off on 2 MB

One bank contains the sprites for the whole mission together with the background changes. The file hook at `0x800222BC` recognizes a request for set 1 or 2 and returns without reading. The script command at `0x800AC4C8`, which printed the message, does nothing here. The background hook unpacks the next map from RAM and uploads it.

During a mission the drive reads only music.

Mission 1 unpacks its last background during play, one strip at a time, in frames that have time left. The strips expand into memory that the map before it no longer needs.

## Full on 2 MB

Two banks hold all the poses. The second replaces the first at one map change.

| Mission | First bank | Second read | Where |
| --- | ---: | ---: | --- |
| 1 | 803,812 | 111,372 | Last map. Sprites stay, only the background is read. |
| 2 | 784,064 | 674,384 | First map change |
| 3 | 772,924 | 738,852 | Second map change |
| 4 | 749,864 | 557,784 | First map change |
| 5 | 735,672 | 771,640 | First map change |
| 6 | 732,904 | 648,684 | First map change |

The original message NOW DATA LOADING appears three game frames before the read and goes away when play resumes.

Sizes are in bytes. The loader waits for the GPU, saves the position of the music, reads the bank in one pass and resumes the track from the same place or starts the next one. Actors on screen keep their scripts, because both banks use the same slot numbers and addresses.

| Mission | Emulator | MiSTer |
| --- | ---: | ---: |
| 1 | 1.60 s | 2.33 s |
| 2 | 3.22 s | 4.00 s |
| 3 | 3.37 s | 4.12 s |
| 4 | 2.88 s | 3.62 s |
| 5 | 3.72 s | 4.38 s |
| 6 | 3.12 s | 3.87 s |

The time is the longest gap between two game frames, at 60 Hz. The two columns come from different builds of the disc. The MiSTer column is release 1.0.

## Full and Off on 8 MB

All mission graphics load before play. The shared sprites are read once, before the first mission, and stay in expansion RAM. Both settings use the same pack, so the setting changes only which pictures the scripts select.

## The canyon in Mission 4

| Original | Restored, 2 MB Optimal |
| --- | --- |
| ![NOW DATA LOADING over the frozen building](images/canyon-original.png) | ![The canyon scrolls in](images/canyon-optimal.png) |

The original draws no new frame for 327 refreshes, or 5.45 seconds. Optimal takes the usual two refreshes. Both were measured in the same emulator. The time on a console also depends on its drive.
