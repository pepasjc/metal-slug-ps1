# Disc setup

Keep the original BIN in a separate folder. The builder needs the original every time.

## The browser rejects the disc

The BIN must be 421,675,968 bytes. The disc has one track. If the size matches, check the SHA-1 against the [table](README.md#hashes). Convert CHD images back to BIN/CUE before building.

## The arcade set fails verification

Use the `mslug` set for Neo Geo game 201 from MAME or FBNeo, or a NeoSD `mslug.neo` made from it. The builder compares these files, uncompressed:

| ROM | Size | SHA-1 |
| --- | ---: | --- |
| `201-p1.p1` | 2,097,152 | `b888993dbb7e9f0a28a01d7d2e1da00ef9cf6f38` |
| `201-c1.c1` | 4,194,304 | `7b045d1a48980cb1a140699011cb1a3d4acdc4d1` |
| `201-c2.c2` | 4,194,304 | `cb7254b885989223bba597b8ff0972dfa5957816` |
| `201-c3.c3` | 4,194,304 | `0a7a27d603d1bb2520b5570ebf5b34a106e255a6` |
| `201-c4.c4` | 4,194,304 | `4e94fda8ee63abf0f92afe08060a488546e5c280` |
| `201-m1.m1` | 131,072 | `fd75bd15aed30266a8b3775f276f997af57d1c06` |
| `201-v1.v1` | 4,194,304 | `cd076928468ad6bcc5f19f88cb843ecb5e660681` |
| `201-v2.v2` | 4,194,304 | `5f79ea9286d22ed208128f9c31ca75552ce08b57` |

## PSIO

PSIO needs the BIN and a CU2 with the same filename. The disc has one track, so the CU2 is the same for both languages.

```text
ntracks 1
size      39:50:34
data1     00:02:00

trk end   39:52:34
```

## Which memory mode is running?

The title menu shows `2MB MODE` or `8MB MODE` in the lower left corner. In an emulator, turn on the 8 MB RAM option and restart the game.

## Saves

The patch adds the file `BISLPS-00950EX` to the memory card. It uses one block and holds the three save slots, EX OPTIONS and achievements. The original game keeps its own save. Loading a slot restarts its mission from the beginning.

Changes to EX OPTIONS are saved when you leave the menu. A card moved from an 8 MB console to a 2 MB one keeps its settings, with Full becoming Optimal.

[What each mode loads](docs/loading.md) · [Achievements](docs/achievements.md)
