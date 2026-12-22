First release for the Japanese PlayStation disc, SLPS-00950. [Changes](CHANGELOG.md)

## How to patch

1. [Open the builder](https://pepasjc.github.io/metal-slug-ps1/) or [download Metal-Slug-Restored-v1.0.html](https://github.com/pepasjc/metal-slug-ps1/releases/download/v1.0/Metal-Slug-Restored-v1.0.html) and open it in a desktop browser. The downloaded page works offline. Both inputs stay on your computer.
2. Select the BIN of the Japanese disc (SLPS-00950, Redump) and the arcade set `mslug.zip`, or the NeoSD image `mslug.neo`. Leave the ZIP compressed. The builder checks both.
3. Choose the game language. Japanese is preselected in Japan and English everywhere else.
4. Build the disc, then download and extract the ZIP. It contains the patched BIN and its CUE. Keep both filenames unchanged.

For PSIO, download the CU2 as well and place it beside the BIN on the SD card.

## Known issues

- Busy fights can drop below 30 fps. The lowest mission average on MiSTer was 28.26 fps, in Mission 1 with 2 MB Full.
- The complete runs on MiSTer and on a PlayStation with PSIO used earlier builds of 1.0. The release image runs on PS2 and PS3.

## Hashes

| BIN | SHA-1 |
| --- | --- |
| Metal Slug (Japan) | `9b31d46b5d1ab9086e391545c8b309a99f3399ca` |
| Metal Slug (Japan) [Restored v1.0] | `c189a225884f2acb54654097b6e3d684a574b2f1` |
| Metal Slug (Japan) [Restored v1.0] [English] | `c1ca5e6c1466392f1d9fc1d9a3cee8ba36809c3c` |

Builder SHA-256 `f32aabd820a04cdbec9d2a649c36964c92997eacfab5b80886cb1ef77c4bdafb`
