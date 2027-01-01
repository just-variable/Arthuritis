# Fences and barriers

Found and built 2027-01-01, asked for by the user. Example: level 2, sector 6, `kit_barriere01_near.kif_039` (a normal fence) and `kit_grilles_combat03_near.kif_000` (a combat fence).

**What they are:** only scenery. They have no object behind them, so triggers cannot use them and they never open. That is why the Details window was empty. Gates that open are something else, see [locked gates](how-to-add-a-locked-gate.md).

**What stops the heroes:** not the fence, but invisible walls in the ground, made by the level designers. Most fences of the game have some, but not all: in level 4 about half of the normal fences have none close to them.

**All seven kinds**

| Name in the editor | Model | Levels |
|---|---|---|
| Fence | `kit_barriere01` | 1 to 5 |
| Plank barrier | `kit_barriere_travaux01` | 4 |
| Branch fence | `kit_rambarde_droite01` | 2 |
| Combat fence (Door) | `kit_grille_combat01` | 2 |
| Combat fence (Narrow) | `kit_grilles_combat02` | 2, 6, 9, 10, 12, 13 |
| Combat fence (Wide) | `kit_grilles_combat03` | 2, 6, 9, 10, 12, 13 |
| Combat fence (Wheel) | `kit_grilles_combat04` | 2, 6, 9, 10, 12, 13 |

**In the editor**
- Add window, group "Fences and barriers". They can be added in every level where things can be added.
- They are carried, turned and removed like other things, and stick to the floor.
- Each new fence has its own invisible wall, 6 metres high, which moves and turns with it. Nobody can jump over it.
- On the [walking map](walking-maps.md) the squares of a fence are walls, so friends should walk around it. They become free again when it moves away or is removed.
- A click on any scenery now shows a name in the Details window, such as "Fence 39" or "Moss 117". The number is the one of the game.
- Moving a fence **of the game** does not move its wall.

**How it is stored**
- The level file has one model of each kind: node (11,3) `S--_kit_...` with a geometry (10,2). The placed ones are nodes (11,35) that borrow it. The class (13,47) belongs to those.
- A new fence is a normal node (11,3) `new_fence_01` with its own model. Scenery of the game uses this too, and it needs no change in the lists of (13,47).
- Its wall is a ground (12,18) `new_fence_01_wall`: a flat top with 4 walls down from it, two triangles, flags 0 and 1. Walls of gates have the same shape and order of corners. They have flags 0 and 0, because the gate switches them on.
- The texture `mec_fightdoor` of the door fence is only in the sectors that use it, not in the common part.

**Checked on copies:** all seven added, turned, saved, loaded and removed without leftovers. 13 levels stay the same when nothing is changed. Two people can edit them together.

**Not tested in the game yet:** that heroes, enemies and friends are really stopped.

**Code:** `arthuritis/app/Fences.cpp`, `copyScenery` in `AddThings.cpp`, `fencesOnMap` in `WalkingMap.cpp`.
