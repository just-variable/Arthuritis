# How to add flying seides

Found and built 2026-12-31. **Not tried in the game yet.** All checks on copies of the level passed.

## In the editor

- Details of a fight: **"Flying seides"** 0 to 3 at the same time, and "Flying in total". When one is beaten, the next one comes.
- They come from level 9, because the test level has none.
- A fight can have only flying seides ("At the same time": 0). With a locked gate one small seide or a brute must stay, for the key.

## In the game

- They are strong: 80 life points, then 255 with yellow eyes. The hero should then be able to use a button sequence, as with the brute.
- They hover: bit 0x08 of the abilities adds a height above the ground (game code 4CFF27).
- **They never carry heroes to the cage**: the bit 0x04 is missing in all levels (4CB910 asks for it).

## How it works

| Part | What we found |
|---|---|
| Place in the fight | an own entry in the pools of the zone, in the **same squad** as the others (as in the original levels). So no new triggers are needed |
| Order of the pools in new fights | small, brute, flying, archers |
| Place in the squad | behind the others and 1 m higher, about as in level 9 |
| Button sequence | an own sequence manager (2,99) with 9 steps, in `moreLinks[0]` of the fight. One for all new fights. See [button-sequences.md](button-sequences.md) |
| Sparks of the sequence | their numbers are different in every level. The copy uses the ones of the brute of the test level: both kinds share them in the levels we looked at (7 has only this kind) |
| Eyes | **each seide has its own two** (effects 11 and 12). They hang on no other node in the file |
| "Ready" effect | effect 14, only flying seides have it. One for all |
| Shake when a hero is caught | link 7 of the fight, stays empty |

## Checked

- Body, wings, animations (3 lists), sounds (38) and settings are the same as in level 9. No texture is missing.
- Adding, changing, removing, with brute, archers, gate and cage. Saving again changes nothing. All 13 original levels stay the same.
- After removing, 8 small shared parts (such as recordings) stay on purpose, for the next copy.

**To try in the game:** do they come, do they hover, are they beaten with the button sequence, does the fight end after the last one?

Code: `setFlying`, `flyingEffect`, `sequenceForFights` in `arthuritis/app/AddThings.cpp`, `flyingSliders` in `Fight.cpp`.
