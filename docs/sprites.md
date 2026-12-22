# Arcade animation · 1.0

[Technical documentation](../README.md#documentation) · [Release 1.0](../CHANGELOG.md)

## Contents

- [How poses are counted](#how-poses-are-counted)
- [2 MB](#2-mb)
- [8 MB](#8-mb)
- [Showing a restored pose](#showing-a-restored-pose)
- [Example](#example)

## How poses are counted

A pose is the finished picture of one sprite, with its tiles in place and cropped to the visible pixels. Two scripts that draw the same picture count once.

The figures below use recordings of all six missions on the arcade version. They contain 5,310 distinct poses. Some poses appear in more than one mission, which gives 11,416 pairs of mission and pose. The recordings do not reach every branch in the game.

A pose counts as stored when the bank for that mission contains it. That does not prove that every route through the mission displays it.

## 2 MB

| Mission | Arcade recording | Optimal | Full |
| --- | ---: | ---: | ---: |
| 1 | 792 | 578 | 792 |
| 2 | 1,998 | 1,210 | 1,998 |
| 3 | 2,316 | 1,301 | 2,316 |
| 4 | 1,706 | 982 | 1,706 |
| 5 | 2,223 | 1,158 | 2,223 |
| 6 | 2,381 | 1,489 | 2,381 |
| Distinct poses | 5,310 | 3,471 | 5,310 |

These counts include poses that the original disc already had. Optimal fits one bank in RAM for the whole mission and gives priority to the player, soldier deaths and poses that appear often in the recordings. Weighted by the number of times each pose was drawn, it covers 71% of them. Full splits each mission in two.

Some vehicle animations in Full still use the original picture for individual ticks.

## 8 MB

The 8 MB packs restore 3,067 slots in the sprite tables. 1,770 are shared by all missions. Missions 1 to 6 add 255, 181, 198, 205, 252 and 206. Several slots can point to the same picture.

This version also corrects the timing of scripts that the smaller banks have no room for:

- The SV-001's cannon and its attachments follow the arcade's firing angles.
- Marco and Tarma have their own death animations.
- Tanks, shield soldiers, splashes and aircraft follow the arcade scripts in every mission. Corresponding actors had different timings from one mission overlay to another.
- Both endings use the arcade scripts, including the sixteen dances in the two-player ending.

One picture stays different on purpose. The credits show SNK Corporation where the arcade shows NAZCA Corporation.

## Showing a restored pose

A PlayStation script often holds one picture while the arcade shows several. The patch leaves the script alone and changes the draw. The hook at `0x800749A4` looks up the address of the current draw command in a table for the mission. An entry gives the ticks still to run and the slot to show for each. The rest of the script, including its collision data and total length, stays the same.

Where the arcade sequence has a different length or a different branch, the mission bank carries a complete replacement script. The loader records the original bytes and restores them before the bank leaves memory. With Arcade Frames off, the original bytes stay in place.

## Example

Marco's knife death on 8 MB uses 19 poses over 43 ticks. These captures are ten refreshes apart, from left to right in two rows.

| Original | Restored, 8 MB Full |
| --- | --- |
| ![Marco is on the ground by the third picture](images/knife-original.png) | ![Marco falls to his knees and then to the ground](images/knife-8mb.png) |
