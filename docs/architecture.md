# Patch architecture · 1.0

[Technical documentation](../README.md#documentation) · [Release 1.0](../CHANGELOG.md)

The Japanese and English versions share all code. The patch checks the RAM size at startup, and one disc runs both configurations.

## Contents

- [Startup](#startup)
- [Memory with 2 MB](#memory-with-2-mb)
- [Memory with 8 MB](#memory-with-8-mb)
- [Hooks](#hooks)

## Startup

`SLPS_009.50` is the program that the console starts. The patch appends the boot cards to it at `0x8010D000` and moves its entry point there. Each card unpacks to `0x80030000`, which MET.EXE overwrites later. The program then continues at its original entry point, `0x8010AE00`, and clears the memory that held the cards.

The patch adds 28,672 bytes to the end of MET.EXE. The executable starts at a small copier at `0x800FCA00`. It moves the resident code and the menu module to the top of RAM, clears the instruction cache and continues at the original entry point, `0x8002731C`. The mission overlay later replaces the copier.

The first call into the patch tests for expansion RAM. A console without it uses the 2 MB layout.

## Memory with 2 MB

End addresses are exclusive.

| Region | Start | End |
| --- | --- | --- |
| BIOS kernel | `0x80000000` | `0x80010000` |
| MET.EXE | `0x80021200` | `0x800FCA00` |
| Mission code, sprite table, compressed strips, decoded strips | `0x800FC650` | `0x801F6500` |
| Menus, saves and achievements | `0x801F6500` | `0x801F9600` |
| Original GPU and palette buffer | `0x801F9600` | `0x801F9D00` |
| Frame timing records | `0x801F9D00` | `0x801F9D90` |
| Resident code and constants | `0x801F9D90` | `0x801FDA00` |
| Resident state | `0x801FDA00` | `0x801FF000` |
| Stack | `0x801FF000` | `0x80200000` |

The mission region is 1,023,664 bytes. It is filled from the bottom in this order: the overlay, the sprite table, the compressed strips and the background changes. Decoded strips use what remains. In Full, 11 to 41 decoded strips fit when a mission starts.

The resident code fills all but four of its 15,472 bytes. Some routines live in the bodies of original functions that the patch replaces, inside MET.EXE.

## Memory with 8 MB

The first 2 MB keep the same layout, except that the sprite table starts at `0x8013AC00` and up to 342 decoded strips fit after it.

| Expansion RAM | Contents |
| --- | --- |
| From `0x80200000` | Decoded strips shared by all missions |
| From `0x80580000` | The mission's compressed pack |
| Ending at `0x807FF000` | The mission's decoded strips |
| `0x807FF000` | Video memory tags |
| `0x807FFFC0` | Directory of the packs on the disc |

The mission strips are decoded from the last to the first. The output grows down over parts of the pack that have already been read. The GPU's DMA reads only from the first 2 MB, so a strip is copied there before its upload.

## Hooks

These sites jump into the patch. [MET.S](../patches/MET.S) lists every edit to the executable.

| Site | Target | Purpose |
| --- | --- | --- |
| `0x800222BC` | `0x801FBEEC` | Read a file, or skip a read that is already in RAM |
| `0x80025988` | `0x801FC538` | Change the background |
| `0x80023B38` | `0x801FBBF0` | Find or upload a sprite strip |
| `0x80021DBC` | `0x801FC9B0` | Draw, decode ahead and wait for the refresh |
| `0x80026BD0` | `0x801FCF40` | VBlank callback, music loops |
| `0x800749A4` | `0x80023B78` | Replace a held picture with the arcade sequence |
| `0x8007B6F0` | `0x80073AA8` | Shoot button, autofire |
| `0x800A1FE0`, `0x800AA270`, `0x800AA35C` | `0x8007BD68` | Shoot button of the Slug and the mounted gun, autofire |
| `0x8008C488` | `0x801FA170` | Pause menu |
| `0x80070938` | `0x801FA218` | Start Arcade Mission or a saved game |
| `0x800EB924` | `0x801FA278` | Mission clear and achievements |
