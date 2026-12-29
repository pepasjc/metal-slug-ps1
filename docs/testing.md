# Verifying the 1.0.1 release

[Technical documentation](../README.md#documentation) · [Release 1.0.1](../CHANGELOG.md)

## Contents

- [Check the files](#check-the-files)
- [Automated tests](#automated-tests)
- [Hardware runs](#hardware-runs)
- [Not tested](#not-tested)
- [Play-through checklist](#play-through-checklist)
- [Reporting a problem](#reporting-a-problem)

## Check the files

Compare the SHA-1 of the input and output with the [table](../README.md#hashes). All three images are 421,675,968 bytes. The builder compares the finished image with the same table before it offers the download. For PSIO, check that the BIN and CU2 have the same filename.

## Automated tests

| Layer | Passed | Failed | Skipped | What it covers |
| --- | ---: | ---: | ---: | --- |
| Unit | 199 | 0 | 0 | Codecs, scripts, packing and sound tools |
| Build | 251 | 0 | 0 | Disc contents, every strip and slot, memory limits and linked code |
| Emulator scenarios | 119 | 0 | 0 | Missions, map changes, menus, saves, achievements and both endings |

## Hardware runs

### Version 1.0.1

On December 29, 2026, the Japanese disc booted on the standard MiSTer PSX core with 2 MB and 8 MB. On the debug core, the test played Mission 1 in Full on both configurations. It replenished lives and triggered the results screen after about 30 seconds of play in each of Missions 2 to 6. All six results counted in order and the game remembered the continue spent in Mission 1.

A separate 2 MB run in Optimal reached the first boss inside the tank. The test replenished tank health during the fight. The game ejected the driver and awarded Metal Slug Driver I for 5 points. The test checked the popup against the expected pixels.

### Version 1.0

MiSTer with the PSX core, 21 December 2026, Japanese version. A driver sent controller input and played all six missions to the credits, once with 2 MB and once with 8 MB. Both runs used Arcade Frames Full and infinite continues. They ran a build from the day before the release (SHA-1 `7651cfe28253083179e36d13e0f2ac26439571ff`). The release makes the arcade effects and the announcer directly from the sound ROMs, where that build used recordings. This changed the sound banks and moved some files by one sector.

- The announcer was recorded at the start of all six missions in both runs.
- An achievement popup was captured in all six missions in both runs.
- 2 MB Full loaded once per mission. No load was observed during a mission with 8 MB.
- [Frame rates](performance.md#mister) come from counters inside the game on 2 MB.

![Achievement popup on the results screen of Mission 1, 2 MB](images/popup.png)

MiSTer with the PSX core, 22 December 2026, Japanese release image. The driver played about 49 seconds of each mission, with 2 MB and with 8 MB, both in Arcade Frames Full. All 12 starts ran at 60 Hz without a hang. The test ended each mission from memory, so it does not cover the bosses, the ending or the later map loads.

A PlayStation with PSIO, 22 December 2026. The game was played by hand to the end with Arcade Frames Full on a build made before the release. It showed damaged graphics in the first boss's explosions, which the release fixes. The boss was played again in Full after the fix, without the damage. The English version was also played by hand through all six missions on hardware.

PS3 and PS2, 22 December 2026. The release image started and played on both. The PS2 ran it from a USB stick with OPL and POPStarter.

## Not tested

- A complete run of the release images on hardware. See [Hardware runs](#hardware-runs).
- PSP and PS Vita.
- Every branch of the arcade animation. See [how poses are counted](sprites.md#how-poses-are-counted).

## Play-through checklist

| Where | What to check |
| --- | --- |
| Title menu | `2MB MODE` or `8MB MODE` matches the console. |
| Mission 1 | The announcer calls the mission as the last letter lands, and "Mission Complete" at the end. |
| Mission 1 boss, 2 MB Full | Stay in the Slug and use the cannon. The hull and the explosions show no blocks of repeated tiles. |
| Mission 3, stone tower after the climb | Destroy it. In some runs one of the soldiers it throws flies toward the camera and screams, as in the arcade. |
| Mission 4, canyon | Optimal keeps scrolling and the music continues. |
| Any mission, 2 MB Full | One pause. The music returns afterwards. |
| Pause menu | Save, exit to title and load the slot. The mission restarts from the beginning. |
| EX OPTIONS | Change a setting, exit the menu, restart the console and check that it was kept. |
| Autofire | Turn it on and hold the shoot button on foot, with the Heavy Machine Gun and in the Slug. |
| Two players | Both players join, die and continue. |

## Reporting a problem

Include the output SHA-1, console or emulator with its version, RAM size, the Arcade Frames setting, mission, and what was on screen. A screenshot helps. Do not attach disc images or arcade ROMs.
