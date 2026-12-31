# Bringing things over from other levels

Made 2026-12-30 for step 4.9. Code: `arthuritis/app/OtherLevel.cpp`, `arthuritis/app/AddThings.cpp` (the `Copier`), `arthuritis/app/AddWindow.cpp`.

**State:** **confirmed in the game** by the user (2026-12-30).

## How it works

- The Add window shows [everything from all levels](list-of-things-to-add.md). The level a thing comes from is loaded from the original game folder next to the open one, in less than a second. It is only read, never saved.
- Plates, gates, ledges, lifts and bridges can come from every level. Push blocks, swing bars, brambles and eggs only from the open level so far: they also need groups, hero animations, collisions or pools.
- Models, pictures, sounds and grounds are copied into the last sector, like for things of the same level.

## What the levels have in common

Confirmed in the 12 playable levels:
- All mechanisms are in one group (4,6) "Mécanismes": also light rays, mirrors, receptacles and ting-tongs.
- The table of types has the same length in every level. Types without objects have the last byte 0. When the first object of a type comes, this byte has to be the one of the other level (1 or 2). When the last one goes, it is 0 again.

## What is different in each level

- **Particle effects** (12,131): the number at offset 4 counts the effects of that level (0 to 17). 255 is used by two gates of the game (levels 2 and 5) and by the sequence manager (2,99). **Inference:** it means no effect. New things from other levels get their own settings with 255.
- **Flying pieces of ledges** (12,120): the link to the projectile type is emptied. The game has empty ones too.
- So a ledge or gate from another level makes no dust and no pieces. To bring these over, the effects have to be copied too.
- **Light sets** (13,37): the one with the same name is used, otherwise the first one, "LightSet n°0". Such a thing may look a little brighter or darker.
- **Pictures with the same name** as one that the open level already has are not copied again. **To watch in the game:** a wrong picture, if two levels use one name for different pictures.

## Safety check

After every copy the editor writes all new parts once into memory and looks for links that lead to the other level. If there is one, the new thing is taken out again and nothing changes.

## Checks

- Test level with everything from all 12 other levels: all links, places and pictures right.
- Eight more pairs with other target levels: the same.
- Everything removed again: no part left over, and the table of types is the same as before.
- Unchanged levels are saved the same as before: 118 of 118 files.

**Since light puzzles (4.10):** animations, collision pairs with the heroes and a shared part of the level can come along too: [light-puzzles-how.md](light-puzzles-how.md).

**New, 2026-12-30:** things that break, moving things and characters can come from any level too.
