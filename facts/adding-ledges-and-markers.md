# Adding ledges, brambles, eggs and snails

Built 2026-12-29. **Confirmed in the game by the user the same day:** ledges hold and crumble, brambles and eggs work, and so do the repaired big gates. **Surprise snails do not work yet**, see [their own page](surprise-snails.md). In the "Add" window, next to plates and gates.

## Two ways in which the game places things

| Way | Things | What the editor adds |
|---|---|---|
| A thing of its own | plates, gates, crumbling ledges and pontoons | a full copy |
| A marker (beacon). The game takes a thing from a pool of the level and puts it there | brambles, dragonfly eggs, surprise snails | only a marker |

**Correction:** bonuses (2,114) and "crumbling platforms" (2,85) were listed as easy to copy. The (2,85) are **brambles** that can be destroyed, and they are placed by markers. No marker kind for the bonuses (2,114) themselves was found, probably they appear when something is destroyed.

## Ledges (2,86)

- 23 of 23 in levels 1 to 6 are built the same: a node (11,9) with one model (11,3), a moving ground, a sound list. The six effects are shared and stay shared.
- The editor now reads the whole type (`CKHkArLedge`). The levels are saved the same as before.
- New ones start 1.5 above the floor and do not stick to it.

## Markers

| Id | Thing (from the name of its model) | Above the floor | Start state |
|---|---|---|---|
| 45 | Dragonfly egg | 0.3 (very different in the levels) | 0 |
| 46 | Surprise snail | 0 | 2 |
| 56, 57 | Small brambles A, B ("3m") | 0.2 | 8 |
| 58, 59 | Large brambles A, B ("6m") | 0.2 | 14 |
| 60 | Huge brambles | 0.3 | 34 |

- **Start state, confirmed in the files:** each marker has a few saved bits. For Arthur they are not in the marker's number, as in XXL1. The old "add beacon" button wrote 0 there. **Inference:** the thing would then count as destroyed or collected. Now the state is copied from the others of the same kind, also when a marker is duplicated.
- Another number per marker group is 0x128C for 5, 45 and 61, and 0x138C for all other kinds. The old button always wrote 0x128C.
- Lower half of the number: direction (256 = full turn), nearly always steps of 90 degrees. Upper half for snails: 0 to 6. **Inference:** what is inside, because their group has seven settings (6,21). New ones get the most common value of the level.
- No original marker group is empty, so a removed marker takes its group along.
- Every added marker has its own group at the end of the last sector. So no address of another marker changes. The group gets a name, such as `new_egg_01`: that is how the editor knows what was added.
- Original markers cannot be removed any more with the Delete key: start points find some of them by their position in the list.

## Also changed

- **Borrowed models:** many models are stored once, the others of that kind in the sector borrow it. Copies now get the model itself. So 252 of 266 plates, gates and ledges of the 12 original levels with such things can be copied. The other 14 are gates that open by themselves.
- **Fixed: resized gates lost their invisible wall.** Its points became invalid numbers, so the hero could probably walk through. Two gates in the test level had this. They are repaired when the level is loaded, and it stays when the level is saved. The height of the wall grows with the gate now.
- The 3D view shows the real models at the markers instead of red balls.

**Checked:** everything possible was added in 14 levels, checked by a separate script (links, lists, counts, addresses, start states) and removed again in random order (356 steps). Only textures, recordings and empty rule groups stay.

**Unknown:** how many brambles can be visible at the same time (level 3 has 18 and 15 in its pools), and if a new ledge comes back after the hero dies. The user could not test that: nothing in the test level can kill the hero.

**Next kinds:** push blocks (2,12) and swing bars (2,29).

**Code:** `arthuritis/app/AddThings.cpp` (Markers, `repairBarriers`), `CKSrvBeacon::copyStartState`.
