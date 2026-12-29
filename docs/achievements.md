# Achievements · 1.0.1

[Technical documentation](../README.md#documentation) · [Release 1.0.1](../CHANGELOG.md)

34 achievements are worth 535 points. The list follows the RetroAchievements set for the PlayStation game. The game itself checks the conditions, so no account or emulator is needed.

## Contents

- [List](#list)
- [Rules](#rules)
- [Popup](#popup)
- [Memory card format](#memory-card-format)

## List

| Achievement | Condition | Points |
| --- | --- | ---: |
| MISSION 1 CLEAR | Clear Mission 1 in Arcade Mission. | 5 |
| MISSION 2 CLEAR | Clear Mission 2 in Arcade Mission. | 10 |
| MISSION 3 CLEAR | Clear Mission 3 in Arcade Mission. | 10 |
| MISSION 4 CLEAR | Clear Mission 4 in Arcade Mission. | 15 |
| MISSION 5 CLEAR | Clear Mission 5 in Arcade Mission. | 15 |
| MORDEN DEFEATED | Clear the final mission. | 25 |
| YOU'RE GREAT | Rescue at least 10 prisoners in one mission. | 5 |
| MISSION 1 POW RESCUER | Rescue all 10 prisoners in Mission 1. | 10 |
| MISSION 2 POW RESCUER | Rescue all 12 prisoners in Mission 2. | 10 |
| MISSION 3 POW RESCUER | Rescue all 12 prisoners in Mission 3. | 10 |
| MISSION 4 POW RESCUER | Rescue all 23 prisoners in Mission 4. | 15 |
| MISSION 5 POW RESCUER | Rescue all 15 prisoners in Mission 5. | 15 |
| FINAL POW RESCUER | Rescue all 25 prisoners in the final mission. | 15 |
| METAL SLUG DRIVER I | As player 1, beat the Mission 1 boss from inside the Metal Slug. | 5 |
| METAL SLUG DRIVER II | As player 1, beat the Mission 2 boss from inside the Metal Slug. | 10 |
| METAL SLUG DRIVER III | As player 1, beat the Mission 3 boss from inside the Metal Slug. | 10 |
| METAL SLUG DRIVER IV | As player 1, beat the Mission 4 boss from inside the Metal Slug. | 10 |
| METAL SLUG DRIVER V | As player 1, beat the Mission 5 boss from inside the Metal Slug. | 10 |
| METAL SLUG DRIVER VI | As player 1, beat the final boss from inside the Metal Slug. | 15 |
| MINIMALIST SOLDIER I | Clear Mission 1 without grenades or deaths. | 10 |
| MINIMALIST SOLDIER II | Clear Mission 2 without grenades or deaths. | 15 |
| MINIMALIST SOLDIER III | Clear Mission 3 without grenades or deaths. | 15 |
| MINIMALIST SOLDIER IV | Clear Mission 4 without grenades or deaths. | 20 |
| MINIMALIST SOLDIER V | Clear Mission 5 without grenades or deaths. | 20 |
| MINIMALIST SOLDIER VI | Clear the final mission without grenades or deaths. | 25 |
| HERO 3 | Finish Arcade Mission on Normal or higher without a continue. | 50 |
| SPEED DEMON | Finish Arcade Mission on Hard in under 18 minutes. | 50 |
| COMBAT CADET | Reach 220 points in Combat School. | 10 |
| LIEUTENANT COLONEL | Reach 660 points in Combat School. | 15 |
| SUPER DEVIL | Reach 1,000 points in Combat School. | 25 |
| SURVIVAL VETERAN | Clear Survival Attack in Combat School. | 15 |
| HANDGUN DEVIL | Clear Survival Attack in Combat School with the Super Devil handgun. | 25 |
| ANOTHER STORY VOL 1 | Complete Another Story, Mission 1. | 10 |
| ANOTHER STORY VOL 2 | Complete Another Story, Mission 2. | 10 |

## Rules

- The mission counters follow player 1.
- For METAL SLUG DRIVER, player 1 must be inside the tank when the boss falls. The automatic ejection afterward is normal. You can leave the tank earlier and get back in. A mission started from a saved game counts.
- Version 1.0 could miss the unlock by checking after the ejection. If this happened to you, replay the mission in 1.0.1.
- MINIMALIST SOLDIER fails for that mission if player 1 throws a grenade, loses a life or uses a continue.
- HERO 3 and SPEED DEMON need a run that starts at Mission 1. A run started from a saved game does not count.
- Autofire does not block achievements.
- Infinite continues does not block achievements. Using a continue still ends the HERO 3 run.
- Prisoners count per mission. YOU'RE GREAT unlocks as soon as player 1 has ten.
- The Combat School and Another Story conditions are read from the original game's own save data.

## Popup

An unlock shows a gold cup, the name and the points for two seconds in a strip near the bottom of the screen. Several unlocks wait in line. EX OPTIONS can turn the popups off. The achievements still unlock.

![Mission 1 clear popup on the results screen](images/popup.png)

The ACHIEVEMENTS page on the title menu lists every condition.

## Memory card format

The file is `BISLPS-00950EX` and uses one block. The first card found, in slot 1 or slot 2, is used. After the standard header and icon comes one 128-byte record.

| Offset | Type | Contents |
| --- | --- | --- |
| `0x00` | u32 | Magic |
| `0x04` | u16 | Version |
| `0x06` | u16 | Bits 0 to 2, save slots in use |
| `0x08` | u32[2] | Unlocked achievements, bit 0 is MISSION 1 CLEAR |
| `0x10` | 12 bytes | Save slot 1 |
| `0x1C` | u8 | Arcade Frames. 0 Off, 1 Optimal on 2 MB or Full on 8 MB, 2 Full on 2 MB. |
| `0x1D` | u8 | Blood, 1 is red |
| `0x1E` | u8 | FPS Meter |
| `0x1F` | u8 | Popups |
| `0x20` | u8 | Infinite continues |
| `0x21` | u8 | Autofire |
| `0x2C` | 24 bytes | Save slots 2 and 3 |
| `0x7C` | u32 | FNV-1a checksum of the first 124 bytes |

[ex_ach_dict.h](../hooks/ex_ach_dict.h) defines the record. [mslug_ex.c](../hooks/mslug_ex.c) contains the checks.
