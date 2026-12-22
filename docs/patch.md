# What the patch changes · 1.0

[Technical documentation](../README.md#documentation) · [Release 1.0](../CHANGELOG.md)

## Contents

- [EX OPTIONS](#ex-options)
- [Gameplay](#gameplay)
- [Graphics](#graphics)
- [Boot cards](#boot-cards)
- [Menus and saves](#menus-and-saves)
- [English version](#english-version)
- [Disc files](#disc-files)

## EX OPTIONS

| Option | Values | Default |
| --- | --- | --- |
| Arcade Frames | Optimal, Off, Full on 2 MB. Full, Off on 8 MB. | Optimal or Full |
| Blood | Red, White | Red |
| FPS Meter | On, Off | Off |
| Ach Popups | On, Off | On |
| Inf Continues | On, Off | Off |
| Autofire | On, Off | Off |

Infinite continues refills the Arcade Mission credits of both players. The countdown on the Continue screen still runs.

With Autofire on, holding the shoot button fires about 7.5 times per second. It works for both players, on foot and with the Slug's vulcan, and follows the shoot button chosen in the OPTION menu. Jump, grenade and the Slug attack still need a press each.

## Gameplay

- Each game frame is drawn before the refresh that shows it. [Input delay](performance.md#input-delay) falls by 33 ms.
- The frame limiter waits for a target refresh. A frame that finishes a few scanlines late is shown at once and does not lose a whole refresh.
- [Loads inside missions](loading.md) are gone in every setting except Full on 2 MB.
- With 8 MB and Full, Missions 4 and 6 use the arcade's object lists. This restores a blue aircraft and one tank in Mission 4, and corrects one tank and the cloud layers in Mission 6.

## Graphics

- Arcade poses replace pictures that the PlayStation version held or left out. See [sprites](sprites.md).
- The original animation code made some soldiers disappear when carried, because it set their scale to 1. The patch uses the full scale.
- With 8 MB and Full, the muzzle flash of the SV-001 runs over seven phases and has a picture for each arcade firing direction.
- A map change uploads its background from RAM.

## Boot cards

The pepasoft logo and a notice appear once after the console starts. They take 8 seconds. START or X skips the logo after half a second and the notice after one second. The notice's picture of the SV-001 comes from the art gallery on your disc.

## Menus and saves

- The title menu adds LOAD GAME, ACHIEVEMENTS and EX OPTIONS, and shows the RAM mode.
- Pause offers RESUME, SAVE GAME and EXIT TO TITLE. The three slots store the mission, number of players, difficulty and continues. Loading restarts the mission from the beginning.
- [Achievements](achievements.md) unlock during play and are written to the card outside combat.

## English version

The English BIN starts from the restored Japanese one and translates the memory card prompts, How to Play, Combat School, mission results and Another Story. Combat School and the results use the wording of the Neo Geo CD version. The button names are the PlayStation's.

The PlayStation program keeps the arcade's English results code without its lists of prisoner names and ranks. The builder copies them from `mslug.zip`: all ranks and 720 of the 997 names, as many as fit in place of the Japanese list.

Another Story is a new translation from the Japanese text: Captain Chris Key's record, Rumi's diary, the instructions of the four games, the loading cards and the words beside the counters. The credits keep their names. Its program draws one 16-pixel character per cell, so the English font has two 8-pixel letters in each. The letters come from X11's public domain 8x13 font.

## Disc files

The image stays at 421,675,968 bytes. The music, the voice files and the art gallery are unchanged.

| Files | Change |
| --- | --- |
| `SLPS_009.50` | 55,296 to 110,592 bytes. Boot cards. |
| `MET.EXE` | 901,120 to 929,792 bytes. Hooks, resident code and menus. |
| `STGn/S*0.SEL`, `S*0.TPC` | Sprites for Optimal and Off, one bank per mission |
| `STGn/JYO.TPC` | First sprite bank for Full. The common sprites that were here are now in every bank. |
| `STGn/S*1.TPC`, `S*2.TPC` | Second sprite bank for Full. The unused pairs are 16-byte stubs. |
| `STGn/B*.TPV` | Backgrounds in the new strip format |
| `ST3.BIN`, `ST5.BIN`, `ST6.BIN`, `STG0`, `END1`, `END2` | Script corrections and ending graphics |
| `VAB/COMMON`, `VAB/STAGEn` | Restored effects and announcer |
| `DUMMY.DAT` | The padding file now holds the 8 MB packs |
| `CARD.TIM`, `STG0/ST0.BIN` | English text, in the English version |
| `OMAKE/OMAKE.EXE`, `AS1.TIM`, `AS2.TIM`, `GAME01.TIM` | Another Story in English, in the English version |
