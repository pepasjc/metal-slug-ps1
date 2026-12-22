# Sound and music · 1.0

[Technical documentation](../README.md#documentation) · [Release 1.0](../CHANGELOG.md)

## Contents

- [Arcade effects](#arcade-effects)
- [Announcer](#announcer)
- [Music loops](#music-loops)
- [Drive mode](#drive-mode)

## Arcade effects

The table at `0x800FC3CC` gives a program and note for each sound command. In the original, fifteen commands that the arcade uses contain `0xABCD`, which plays nothing:

`24 2B 2E 37 38 39 48 64 6A 9E A6 B5 B9 BB C3`

The builder runs the arcade sound program (`201-m1.m1`) on an emulated Z80 and YM2610, one command at a time, with the samples from the two V ROMs. It resamples each effect to 11,025 or 16,000 Hz and encodes it for the PlayStation's sound chip. Two go into the common sound bank and thirteen into the mission banks. Command `45` now uses the same sample as `24`.

## Announcer

The arcade calls the mission when the last letter of its title lands (`$7A9E2`, commands `$1131` to `$1136`). The PlayStation version kept the letter counter and left out the call. The patch queues the voice when the counter reaches 14 letters, or 18 for the final mission. Each mission's sound bank holds its own line.

The arcade plays "Mission Complete" when the last letter of the completion title lands (`$7AA66`, command `$1137`), the same voice in all six missions. The patch queues it at 17 letters, or 21 for the final mission. The sound memory is almost full in Mission 6, so its two voices play at 10,406 Hz, where the other missions use 16,519 Hz.

## Music loops

The original plays a track to its end and starts it again. The patch jumps from a point near the end to the matching beat earlier in the track. Positions are in disc sectors from the start of the track, at 75 per second.

| Track | Loop start | Loop end | Track | Loop start | Loop end |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 4 | 9,252 | 17,676 | 21 | 3,784 | 19,228 |
| 5 | 3,784 | 19,228 | 24 | 10,596 | 14,988 |
| 8 | 8,288 | 17,288 | 25 | 3,880 | 8,828 |
| 9 | 3,552 | 10,980 | 32 | 7,664 | 16,072 |
| 16 | 4,800 | 15,376 | 33 | 3,556 | 6,504 |
| 19 | 4,824 | 18,116 | 34 | 2,504 | 5,508 |
| 20 | 4,588 | 17,912 | | | |

The jump happens in the VBlank callback at `0x80026BD0` while the drive is not busy with a file. The disc audio is the original's. [xa_loops_table.h](../hooks/xa_loops_table.h) holds the table.

## Drive mode

The original starts music with drive mode `0x4B`. The two lowest bits enable CD audio and auto pause, which this disc does not use. The patch sets `0x48`.
