# The original game · SLPS-00950

[Technical documentation](../README.md#documentation) · [Release 1.0](../CHANGELOG.md)

Addresses refer to MET.EXE on the original disc unless stated otherwise. Arcade addresses start with $ and refer to the program ROM of game 201.

## Contents

- [Executable](#executable)
- [Animation scripts](#animation-scripts)
- [Sprite files](#sprite-files)
- [Video memory](#video-memory)
- [Main loop](#main-loop)
- [Mission numbers](#mission-numbers)

## Executable

SLPS_009.50 starts the game from MET.EXE, which loads at `0x80021200` and ends at `0x800FCA00`. The global pointer is `0x8003E024`. Each mission adds one overlay, `STGn/STn.BIN`, at `0x800FC650`.

The PlayStation version keeps the arcade's animation system. The 68000 interpreter at `$28D70` became the MIPS routine at `0x80074678`. Its handler table moved from `$28CF0` to `0x80074590`, with four extra opcodes at the end.

## Animation scripts

Each actor runs a script of short records. The common ones are:

| Opcode | Effect |
| --- | --- |
| `00` | Set how many ticks to hold the current picture |
| `01` | Jump |
| `02` | Draw a picture. A flag adds an offset. |
| `03` | Repeat from an address a number of times |
| `04`, `1F` | Play a sound |
| `08` | Call machine code |
| `16` | End on the last picture |
| `17`, `18` | Choose by character, Marco or Tarma |
| `1B`, `1C` | Choose by a value in the actor |
| `20`–`23` | PlayStation only. Drawing variants and actor bookkeeping |

An arcade draw record holds a 32-bit pointer to a picture. The PlayStation record holds a 16-bit slot number. This makes the scripts comparable tick by tick once the slots are matched to arcade pictures.

SNK's PlayStation version often keeps the total length of a sequence and shows fewer pictures in it. In those places one draw record holds a picture for as long as the arcade shows several.

## Sprite files

| File | Contents |
| --- | --- |
| `.SEL` | Table of sprite slots. Each slot has a 16-bit offset to a descriptor that lists its parts and tiles. |
| `.TPC` | Compressed strips of tiles |
| `.TPV` | A background, as a 512-byte map followed by its strips |

A strip holds fourteen 16×16 tiles, 16 pixels wide and 224 high. At four bits per pixel that is 1,792 bytes. The original reads `JYO.TPC`, the sprites shared by all missions, and one `.SEL` and `.TPC` pair for the current part of the mission.

## Video memory

The game keeps strips in video memory in up to 98 slots, arranged as seven texture pages of fourteen. Backgrounds with many strips take some of those pages. The lookup at `0x80023B38` finds the slot that holds a strip. If the strip is missing, the game decodes it, uploads it and evicts another. Strips used by the current display list are protected.

## Main loop

A game tick lasts two refreshes, for 30 fps at 60 Hz. The main loop builds a display list, waits with VSync(2) at `0x80021DBC`, swaps the buffers and then draws the list for the next swap. A finished tick therefore waits one more tick before it reaches the screen. [The patch changes this order](performance.md#input-delay).

## Mission numbers

The file folders do not follow the mission order. STG3 holds Mission 4 and STG4 holds Mission 3. The sprite files inside them are named the other way round, S40 in STG3 and S30 in STG4. These pages use the mission numbers shown in the game.
