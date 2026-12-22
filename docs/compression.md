# MSN1 sprite compression · 1.0

[Technical documentation](../README.md#documentation) · [Release 1.0](../CHANGELOG.md)

MSN1 is the format of the larger sprite bank in Full on 2 MB. It suits games that build sprites from small tiles which return in slightly different positions.

## Contents

- [A strip](#a-strip)
- [Reusing tiles](#reusing-tiles)
- [Entropy coding](#entropy-coding)
- [Bank layout](#bank-layout)
- [Size](#size)
- [Decoding time](#decoding-time)
- [Other formats on the disc](#other-formats-on-the-disc)

## A strip

One strip holds fourteen 16×16 tiles at 4 bits per pixel, 1,792 bytes in all. This is the unit the game uploads to video memory. A strip decodes without any other strip in RAM, so the cache can request them in any order.

The packer chooses which tiles share a strip. It weighs the bits saved by similar tiles against how often the game draws them together. A group that compresses well but scatters one sprite over many strips costs more decoding during play.

## Reusing tiles

A tile can be predicted from an earlier tile in the same strip. The command stores a shift of up to 15 pixels on each axis. Pixels that come from beyond the edge are zero. The decoder XORs the shifted copy with the stored difference.

![Earlier tile, copy shifted down two pixels, 17 changed pixels and the finished tile](images/msn1-tile.png)

*Strip 22 of Mission 1. From left to right: the earlier tile, its copy moved down two pixels, the 17 pixels that differ and the result.*

## Entropy coding

The remaining pixels go through a 32-state ANS coder. The pixel to the left and three pixels above select the probability table. Runs of blank rows have their own command.

Full can also mix in a second kind of strip that decodes faster, using a shared dictionary of four-pixel groups. Missions 1, 2 and 4 have room for it. The packer gives it to the strips that are uploaded most often.

## Bank layout

| Part | Contents |
| --- | --- |
| Header | Magic, strip count, section offset, decoder offset |
| Strip offsets | One 32-bit word per strip, relative to the section |
| Section | `MSN1`, dictionary offset, ANS model, streams, optional dictionary and its streams |
| Decoder | R3000 code, called at the decoder offset |

The code travels with the data. A mission without the dictionary carries the shorter decoder.

## Size

The same 793 strips from Mission 1, in the same order. Both totals include headers, offsets, models and decoder.

| Format | Bytes |
| --- | ---: |
| DSM2, from the fighting game restorations | 493,100 |
| MSN1 | 377,636 |

MSN1 saves 115,464 bytes, 23% of the DSM2 bank. Both decoders returned the same pixels for every strip.

## Decoding time

On a sample of 176 strips, sixteen from each bank, the R3000 model averaged 87,067 cycles per strip. The slowest took 141,094. A frame at 30 fps has about 1.13 million cycles for everything. These figures exclude instruction cache misses and DMA.

This cost is why every 2 MB mission also has a smaller bank of frequently drawn strips in a faster format, and why the game [decodes ahead](performance.md#decoding-ahead).

## Other formats on the disc

| Magic | Use |
| --- | --- |
| `MS2P` | 2 MB mission bank. Points to the fast strips, the smaller strips and the background changes. |
| `MS3D` | Strip bank that carries its own decoder |
| `MS8P`, `MSS8` | 8 MB pack directory in `DUMMY.DAT` and one mission's pack |
| `MS1D` | Strips in the 8 MB packs, encoded with DSM1 |
| `TPVM`, `TPVR`, `TPV2`, `TPVD`, `TPVA` | Backgrounds, by how they expand |

[mslug_state.h](../hooks/mslug_state.h) defines the header structures. MSN1's encoder and its R3000 source belong to pepa-tools and are not in this repository yet.
