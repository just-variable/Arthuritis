# Terrain: ground and hills made with the editor

Started 2027-01-01. First steps of the [idea with balls of matter](idea-terrain-editor.md). **Not tested in the game yet.**

**In the editor** (Add window, group "Ground")
- **New ground** (button in the Terrain window since 2027-01-02, before in the Add window): a flat block to stand on, 10 x 10 m and 1 m high. Length, width and height 1 to 60 m, in the Details window or with Resize.
- **Test hill (4 slopes):** can no longer be added since 2027-01-02, old ones keep working. 4 m high, with a side of 20, 35, 45 and 55 degrees. The steeper a side, the darker it is. It is only there to find out in the game how steep heroes can walk.
- Both stick to the floor when they are less than 1 m above it. Higher up they stay in the air.
- The picture is the one of the floor of that sector. Another one can be painted with the [texture brush](textures-in-models.md).
- Things that stand on a ground do not move with it.

**Balls of matter** (Terrain window, button in the toolbar)
- **Drop:** hold the left mouse button in the 3D view. Balls fall down and pile up, like sand: each bit falls straight down. Matter that touches becomes one hill, also two hills with a ball between them.
- **Erase** takes away what is inside the ball, and what was above it falls down. **Smooth** makes bumps softer. **Undo** takes back the last time the button was held, up to 50 times.
- **Steepest side:** where a hill is steeper, matter slides down. Normal is 35 degrees, so that friends and enemies can probably walk everywhere. From 15 to 60.
- The mouse wheel changes the size of the ball, 2 to 20 m. Escape stops, then clicks select things again.
- A hill can be moved, turned and removed like other things. If it was lifted into the air, it comes down when its shape is changed.
- It also lies on flat grounds, and next to them.
- At most about 120 x 120 m per hill. No caves or overhangs: there is one height for every point.

**Compared with the real game:** the same parts are used. In the game, scenery is only a picture, and a separate invisible ground decides where one can walk. Our hills are also a model and a ground. Differences: one hill is one model with many small grounds, its ground follows the model exactly (in the game it is often simpler), and it has the picture of the floor.

**First test in the game (2027-01-01):** heroes walked through the hill and the test hill. Reason: the order of the grounds, see [which-ground-the-game-picks.md](which-ground-the-game-picks.md). Repaired, but steep sides still let heroes in: [how-heroes-walk-up.md](how-heroes-walk-up.md). Since then the game gets a floor with holes below hills.

**What was measured in the original levels** (12 levels)
- No ground is steeper than 60 degrees, except for a few tiny pieces. Steeper sides are only scenery with walls.
- [Walking maps](walking-maps.md) are mostly free up to 40 degrees and mostly walls above that. So friends and enemies probably walk up to 40 degrees. What heroes do is still unknown.
- First flag 2 and second flag 9 are mostly on steep parts. Flag 2 makes heroes [slide down](sliding-grounds.md). Our ground has the usual flags, 0 and 1.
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

## Without sand, and resizing (2027-01-01)
- **Simulate sand physics** (checkbox): off means that matter stays where it is put. Drop lifts the ground in the circle by up to 1 m each time, Erase lowers it. So towers with vertical sides and holes in mountains are possible.
- Heights are still one number per square metre, so **no caves or overhangs**. Where two neighbours differ by more than 1.8 m, the model gets a truly vertical side in the middle between them. Sand never gets that steep.
- Touching a tower with sand physics on makes it collapse there.
- **Resize** (main window, next to Scale): handles at the sides and corners of a flat ground, in steps of 1 m. The opposite side stays. 1 to 60 m. The arrow above the middle changes the height, the bottom stays.
- Code: `shapeOf` in `Matter.cpp`, `resizeGround` in `Terrain.cpp`.
- In this editor `getMousePressed` is true when the button is let **go**.

## Why erased sides looked like steps (found and repaired 2027-01-02)
- Without sand, every height difference over 1.8 m within one metre (about 61 degrees) is drawn as a vertical side. So a steep but smooth slope cannot exist: it always becomes steps.
- Erase lowers everything in its circle by the same amount, so the circle gets a hard edge.
- Smooth only looks one metre around each point and is weakest at the edge of the circle. On a high side it makes more steps before it gets smooth.
- The picture is laid on from above, so it is stretched on steep slopes.

**What the editor does now**
- **Smooth** joins the points it touches: between them there is always a slope, never a vertical side. It is also stronger, and lets the foot of a steep side grow outwards.
- **Erase without sand** has **Soft edges** (on at the start): more in the middle, less at the edge, and it also joins. Switched off, it cuts straight down.
- Which points are joined is not stored: where a model has no vertical side between two points, they are joined. So nothing in the file changed, and old hills keep their sides.
- Never joined: matter at the edge of a floor or beside something higher.
- Slopes of hills are now a ground up to 89.5 degrees (before 70), or there would be a hole in front of steep ones.
- On slopes over 56 degrees the picture is taken from one of eight sides, so it is no longer stretched.
- **Checked on copies:** a tower with bites like in the picture of the user becomes smooth, undo, saving and opening again, 1,200 random steps, and 0 of 1,944 simulated walks get inside. **Not tested in the game yet.**

**Also repaired:** a floor up to 0.3 m below another one got no hole under a hill. In the test level a flat ground reached about 1 m under a hill like that, and heroes could walk in there. Code: `GameGrounds.cpp`.

## A flat ground becomes a hill (2027-01-02)
- **Smooth** or **Erase** on a flat ground, also on its side, turns it into a hill with the same shape. Resizing is not possible any more then. **Undo** makes it a ground again.
- Only the ground under the mouse changes, not those next to it. Drop, Slide and Walk do not change it.
- Sand physics is switched off at that moment, or its sides would fall down.
- It stays a ground if it hangs 1 m or more above the floor, or has no floor below a part of it: matter always goes down to the floor.
- A hill has its corners on whole metres, so the sides move by up to half a metre, and a turned ground gets steps at its sides. Smooth takes them away.
- **Checked on copies:** six sizes and places, turned, tilted, painted, in the air, with the mouse, saving and opening again, and 0 of 1,944 simulated walks get inside. **Not tested in the game yet.**
- Code: `groundToHill` and `readGround` in `Matter.cpp`.
