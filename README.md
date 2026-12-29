# Metal Slug Restored 1.0.1

This patch for the Japanese PlayStation version of Metal Slug restores arcade animation, removes mid-mission loads on the default settings and shows button presses one game frame sooner. One disc supports 2 MB and 8 MB consoles, in Japanese or English. [Official trailer](https://youtu.be/o-qwhZsi7Lc)

Version 1.0.1 fixes [14 Arcade Mission achievements](docs/achievements.md#rules). If you missed Metal Slug Driver I, replay Mission 1 and defeat the boss inside the tank. The game can eject you afterward without canceling the unlock.

## How to patch

1. [Open the builder](https://pepasjc.github.io/metal-slug-ps1/) or [download Metal-Slug-Restored-v1.0.1.html](https://github.com/pepasjc/metal-slug-ps1/releases/download/v1.0.1/Metal-Slug-Restored-v1.0.1.html) and open it in a desktop browser. The downloaded page works offline. Both inputs stay on your computer.
2. Select the BIN of the Japanese disc (SLPS-00950, Redump) and the arcade set `mslug.zip`, or the NeoSD image `mslug.neo`. Leave the ZIP compressed. The builder checks both.
3. Choose the game language. Japanese is preselected in Japan and English everywhere else.
4. Build the disc, then download and extract the ZIP. It contains the patched BIN and its CUE. Keep both filenames unchanged.

For PSIO, download the CU2 as well and place it beside the BIN on the SD card.

## Arcade Frames

Change this setting under **EX OPTIONS** on the title menu.

| Console | Setting | Animation | Loads inside a mission |
| --- | --- | --- | --- |
| 2 MB | Optimal (default) | 3,471 of the 5,310 arcade poses in our recordings | None |
| 2 MB | Full | All 5,310 | One per mission, about 2 to 4 seconds. Play and music pause and NOW DATA LOADING is on screen. |
| 2 MB | Off | Original PlayStation poses | None |
| 8 MB | Full (default) | The largest set of arcade animation, including vehicle angles and separate deaths for Marco and Tarma | None |
| 8 MB | Off | Original PlayStation poses | None |

## Known issues

Busy fights can drop below 30 fps.

## Hashes

| BIN | SHA-1 |
| --- | --- |
| Metal Slug (Japan) | `9b31d46b5d1ab9086e391545c8b309a99f3399ca` |
| Metal Slug (Japan) [Restored v1.0.1] | `34263f7aaa8f798b138141fc6a0733f56778ad61` |
| Metal Slug (Japan) [Restored v1.0.1] [English] | `c1b472e98541024f805125aca41b30b067adc715` |

Builder SHA-256 `5149d0826dc6674f0f8ce896b38108136c6c434fd9ea628acb5179eadfebec03`

[Disc setup and troubleshooting](SETUP.md) · [Release notes](RELEASE_NOTES.md) · [Changes in 1.0.1](CHANGELOG.md)

## Documentation

| Reference | Contents |
| --- | --- |
| [engine.md](docs/engine.md) | Original executable, animation interpreter, sprite files and video memory |
| [architecture.md](docs/architecture.md) | Memory maps for 2 MB and 8 MB, startup and hook addresses |
| [patch.md](docs/patch.md) | Changes by feature, option and disc file |
| [sprites.md](docs/sprites.md) | Pose counts, frame slots and how scripts show them |
| [compression.md](docs/compression.md) | MSN1 strips, bank layout and size comparison |
| [loading.md](docs/loading.md) | What the original reads during a mission and what each mode does instead |
| [audio.md](docs/audio.md) | Arcade effects, announcer and music loop points |
| [achievements.md](docs/achievements.md) | Unlock conditions, points and memory card format |
| [performance.md](docs/performance.md) | Frame rate, input delay and how they were measured |
| [testing.md](docs/testing.md) | File checks, automated tests and hardware runs |

## Runtime source

[hooks/](hooks/) contains the C and MIPS code that runs on the PlayStation. [patches/](patches/) lists the edits to the executable in assembly. The [source guide](patches/README.md) maps the files to the game.

The Python build tools remain private until pepa-tools is public. Use the [browser builder](https://pepasjc.github.io/metal-slug-ps1/) to patch a disc.

Not affiliated with or endorsed by SNK. This repository contains no disc image or arcade ROM data.
