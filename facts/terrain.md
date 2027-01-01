# Terrain: ground and hills made with the editor

Started 2027-01-01. First steps of the [idea with balls of matter](idea-terrain-editor.md). **Not tested in the game yet.**

**In the editor** (Add window, group "Ground")
- **Ground (flat):** a block to stand on, 10 x 10 m and 1 m high. Length and width 1 to 60 m, height 1 to 20 m, in the Details window.
- **Test hill (4 slopes):** 4 m high, with a side of 20, 35, 45 and 55 degrees. The steeper a side, the darker it is. It is only there to find out in the game how steep heroes can walk.
- Both stick to the floor when they are less than 1 m above it. Higher up they stay in the air.
- The picture is the one of the floor of that sector. Choosing another one is not possible yet.
- Things that stand on a ground do not move with it.

**Balls of matter** (Terrain window, button in the toolbar)
- **Drop:** hold the left mouse button in the 3D view. Balls fall down and pile up, like sand: each bit falls straight down. Matter that touches becomes one hill, also two hills with a ball between them.
- **Erase** takes away what is inside the ball, and what was above it falls down. **Smooth** makes bumps softer. **Undo** takes back the last time the button was held, up to 50 times.
- **Steepest side:** where a hill is steeper, matter slides down. Normal is 35 degrees, so that friends and enemies can probably walk everywhere. From 15 to 60.
- The mouse wheel changes the size of the ball, 2 to 20 m. Escape stops, then clicks select things again.
- A hill can be moved, turned and removed like other things. If it was lifted into the air, it comes down when its shape is changed.
- It also lies on flat grounds, and next to them.
- At most about 120 x 120 m per hill. No caves or overhangs: there is one height for every point.

**What was measured in the original levels** (12 levels)
- No ground is steeper than 60 degrees, except for a few tiny pieces. Steeper sides are only scenery with walls.
- [Walking maps](walking-maps.md) are mostly free up to 40 degrees and mostly walls above that. So friends and enemies probably walk up to 40 degrees. What heroes do is still unknown.
- First flag 2 and second flag 9 are mostly on steep parts. **Guess:** flag 2 makes heroes slide down. Our ground has the usual flags, 0 and 1.
- All triangles of grounds face up. Grounds of the game also lie above each other, and a few come out of another one at an angle, like our hill.
- The first number behind the walls of a ground is the lowest height of its walls (in about 95% of them), 0 without walls. The second is mostly 0.
- The biggest ground has 366 triangles. The game uses many small grounds, not one big one.

**How it is stored**
- A normal node (11,3) `new_ground_01` or `new_hill_01` in the sector, with its own model. Node value 0x100 and distance 2500, like big visible scenery. With 4 in the node value a model is hidden.
- A ground (12,18) `new_ground_01_floor`. The editor makes it from the model: parts up to 60 degrees can be walked on, and a wall goes down wherever they end above the lowest point. So later shapes, such as piles of balls, can use the same code.
- On the walking map, parts steeper than 40 degrees and high edges are walls. With 2.5 m of room below it, nothing is blocked.

- A hill is `new_pile_01`, with a corner on every metre of a grid that is the same for the whole level. **No extra file is needed:** the editor reads the heights from the model again. The border is 5 cm below the ground, so that one does not see it.
- A hill has one ground for every 8 x 8 m (`new_pile_01_floor`, `_floor_02`...), at most 128 triangles each.
- The picture of the floor goes on over the hill without a border.

**Checked for hills:** volume stays the same, no side steeper than allowed (up to 2 degrees more), 1,200 random steps in three runs without a hole in the ground, undo back to nothing, saving twice gives the same, shapes are the same after loading, with the real mouse, and two people editing. A normal ball takes about 25 ms.

**Checked on copies:** closed shape, turned, mirrored, tilted, all sizes, lifted, removed without leftovers, saved twice with the same result, visible in the 3D view, and two people editing it together. 13 levels stay the same when nothing is changed.

**Code:** `arthuritis/app/Matter.cpp` (balls), `arthuritis/app/Terrain.cpp`, `blockedByTerrain` and `terrainOnMap` in `WalkingMap.cpp`.
