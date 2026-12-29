Version 1.0.1 fixes 14 Arcade Mission achievements on both 2 MB and 8 MB consoles.

- **Metal Slug Driver I to VI** now count when player 1 is in the tank as the boss falls, even if the game ejects the driver afterward.
- **Minimalist Soldier I to VI** now track grenades and lives separately for each mission.
- **Hero 3** and **Speed Demon** now track the full run from Mission 1 through the final results.

To update, rebuild from your original Japanese disc. Replay any missed achievement on the new version.

## How to patch

1. [Open the builder](https://pepasjc.github.io/metal-slug-ps1/) or [download Metal-Slug-Restored-v1.0.1.html](https://github.com/pepasjc/metal-slug-ps1/releases/download/v1.0.1/Metal-Slug-Restored-v1.0.1.html) and open it in a desktop browser. The downloaded page works offline. Both inputs stay on your computer.
2. Select the BIN of the Japanese disc (SLPS-00950, Redump) and the arcade set `mslug.zip`, or the NeoSD image `mslug.neo`. Leave the ZIP compressed. The builder checks both.
3. Choose the game language. Japanese is preselected in Japan and English everywhere else.
4. Build the disc, then download and extract the ZIP. It contains the patched BIN and its CUE. Keep both filenames unchanged.

For PSIO, download the CU2 as well and place it beside the BIN on the SD card.

## Known issues

Busy fights can drop below 30 fps.

## Hashes

| BIN | SHA-1 |
| --- | --- |
| Metal Slug (Japan) | `9b31d46b5d1ab9086e391545c8b309a99f3399ca` |
| Metal Slug (Japan) [Restored v1.0.1] | `34263f7aaa8f798b138141fc6a0733f56778ad61` |
| Metal Slug (Japan) [Restored v1.0.1] [English] | `c1b472e98541024f805125aca41b30b067adc715` |

Builder SHA-256 `5149d0826dc6674f0f8ce896b38108136c6c434fd9ea628acb5179eadfebec03`
