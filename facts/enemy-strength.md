# What makes an enemy strong

Found 2026-12-31 in the game code and by comparing all 48 settings (6,36) in 10 levels. Not tried in the game yet.

## Stages (confirmed in the code)

The list called "effects" in (6,36) is the list of **stages of an enemy**. A hit takes life points. When they are used up, the next stage starts. After the last one the enemy can be beaten.

| Part of a stage | Meaning |
|---|---|
| list of (number, chance, seconds) | attacks to choose from, chance of each (together 1), pause between attacks |
| first byte | **life points** |
| next 4 bytes | colour of the eyes: 255,0,0 = red, 255,255,0 = yellow |
| next 4 bytes | second colour, probably the glow |
| 3 numbers | unknown. Red mostly 0.85, 3, 1. Yellow mostly 1, 4, 1.5 |

The names in the code are still the old ones: `effects`, `colors[0]` = life points, `steps[].b` = pause.

## Values in the originals

| Enemy | Life (red + yellow) | Pause |
|---|---|---|
| Small, first ones (levels 2, 6, 8, 9) | 0 + 30 | 2.75 s |
| Small, levels 2, 9, 12, 13 | 40 + 30 | 2.75, then 3.25 s |
| Small, levels 5 to 12 | 48 + 36 | 1.5, then 2 s |
| Archer | 0 + 10 | 4 to 8.5 s |
| Flying | 80 + 255 | 0.65 to 1.5 s |
| Brute | 150 + 255 | 2.5 to 4 s |
| Brute, level 12 | 255 + 255 | 0.35 to 1.5 s |

## Other numbers of (6,36)

- Offset 133 of `settings2`: pause before the first attack (probably).
- Offset 59 of `settings2`: abilities as bits. 0x27 sword, 0x40 archer, 0x29 flying (0x08 makes them hover, 0x04 for carrying heroes is missing), 0x37 a special small one with the bit 0x10. What that bit does is not clear.
- Offset 16 of `settings2` (2.0): how long the life gauge is shown. Not the life.
- **Unknown:** how much life the hero loses from a hit, and how much a hit of the hero takes.

## In the editor

- Details of a new fight: "Strength". Easy = 30. Medium = 40 + 30. Hard = 48 + 36, faster. Very hard = 80 + 60, pause 0.75 and 1 s: made up, but the pauses are used by the game (0.75 in levels 8 and 12).
- A fight zone names the settings by number (`componentIndex`), so every fight can have its own. The settings are made at first use and removed with the last fight.
- Code: `setStrength` in `arthuritis/app/AddThings.cpp`.
