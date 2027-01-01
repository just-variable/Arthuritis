# Adding a sector with a tunnel in the editor

Built 2026-12-31 (step 4.14 of the roadmap), asked for by the user. **Not tried in the game yet.** Background: [adding a sector](adding-a-sector.md), [how sectors are loaded](how-loading-works.md).

## How to use it

1. Open the Add window and look at an edge of the floor.
2. Click "New sector with a tunnel". A new floor appears behind that edge, with a U tunnel in between.
3. Things go to the floor in front of you. The Add window says which sector that is.

It can be done again from the new floor, for a third sector.

## What is made

- **The tunnel** is a copy of the one between sectors 6 and 7 of level 3: its models, lamps, two grounds, four zones and four triggers. All of it is in sector 0, the common part, because that stays when a sector is removed.
- **The zones:** in each bend one that starts loading (command 1200), near each door one that waits until it is done (1201).
- **The floor** has the shape of the old one, with slightly different colours.
- **Doors:** the walls at the edge of both floors are cut open where the tunnel is.
- **Walking maps:** the tunnel gets one, joined to both floors, so that the other heroes can follow.
- Names: `new_floor_11`, `new_tunnel_10_11`, `new_tunnel_10_11, load sector 11` and so on.

## The sky decides the size

The sky of level 3 is the model of the background node itself, not of something below it. It is a dome: at the height of the test floor (200) it is only about 340 wide and 380 long, much less than at the bottom. A new floor of 120 would reach out of it on every side. So the editor takes the largest floor that fits, from 120 down to 40, and moves it sideways if that helps. From the middle of each edge of the test floor:

| Direction | Size |
|---|---|
| +z | 90 |
| -x | 90 |
| -z | 60 |
| +x | 50 |

A third sector still fits in some directions (50 and 60 in the tests). If nothing fits, the editor says so and changes nothing.

## Places with one entry per sector

Two of them are raw bytes in the editor and are made longer directly: the backgrounds (13,26), 24 bytes for each sector, and the spawn pools (13,47), two lists. Before anything is changed, the editor checks that all these lists have the expected length.

## Limits

- **Dying:** the original tunnels also change the start point, ours do not. If all heroes die in the new sector, they should come back at the old start in sector 10.
- All added fights must be in the same sector, because their enemies only have a look for one. The editor says so.
- A thing carried from one floor to the other still belongs to its old sector, so it disappears with it.
- Not possible while editing together.
- Only for levels with a flat test floor and this tunnel, so copies of level 3.
- There is no button to remove a sector.

## Checked, on copies

- All four directions, and two sectors in a row in two ways. Saved, opened again, saved again: the same level and sector files.
- 43 of 43 things could be added on each floor, up to three floors, all in the right sector.
- All links of the old objects compared with the level before, about 220,000: they reach the same objects.
- A fight with flying seides on the old floor, and one on the new floor.
- The 13 levels are still saved without changes, and the older tests pass.

**Code:** `arthuritis/app/NewSector.cpp`, the tunnel map in `WalkingMap.cpp`, the choice of the sector in `AddThings.cpp` (`sectorAt`).
