# How the editor adds a brute

Built 2026-12-31. **The user saw it in the game the same day:** the brute appears and fights. The button sequence was missing and was added, then the user confirmed that the brute works properly: see [button-sequences.md](button-sequences.md).

## Using it

- Add window, "Fights", "Fight with a brute": the brute alone.
- Or the checkbox "With a brute" in the Details of any new fight: the brute stands in the middle, the small ones around it.
- Own settings: how many in total (1 to 5, one after the other) and its strength. Medium is the brute of level 3 (150 + 255 life points).
- With a locked gate, small enemies bring the keys. If "At the same time" is 0, the brute brings them, one brute for each padlock.
- Only in levels that have a brute from the start: 3 (so the test level too), 6, 8, 9, 10, 12.

## How it is made

- It is a copy of the brute the level already has, so effects, sounds, textures and settings are there. A second pool "new_brutes_01" with one body is shared by all new fights.
- Its body is not a clone like that of the small seide. It has its own model in the file of the sector. **Its three animated parts share one player** (13,53).
- It has 13 hit shapes, 20 effects and 313 collisions. The copy has the same numbers as the original.
- Every kind of enemy in a fight is an entry in the pools of the zone. The low byte of a place in the formation says which entry. **Each list of respawn times of the squad needs one line for each entry.** Level 9 mixes small seides, archers, a flying one and the brute like this.

## Cage and sequence manager

All brutes of the game have fights with a cage and a sequence manager. The code of the enemies always checks if there is one before it uses it (cage: 8 places, sequence manager: 4C36D0). **One place in the code of the hero does not check** (511B22, probably the hero being locked in). Without a cage the game could crash there, if a hero is ever carried.

The brute can carry heroes to the cage (bit 0x04 of the abilities, 4CB910). **Only enemies of a fight with a [cage](hero-cage.md) have it.** Fights made before have the button "Repair this fight" in Details.

**In the game, a brute can also bring the key** (level 9, wave 2). The editor uses this when the brute fights alone.

Code: `bruteForFights`, `setBrute`, `arrange` in `arthuritis/app/AddThings.cpp`.
