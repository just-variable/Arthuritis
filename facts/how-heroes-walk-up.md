# How heroes walk uphill, and why they got into hills

Found 2027-01-01. Read in the code of the game (`GameModule.elb`, disc version), in the settings of the heroes (2,10) in the level file, and in the original levels.

**The rule for every step** (code 0x4F55D0, limits 0x4F5560)
- The game goes through the grounds as in [which-ground-the-game-picks.md](which-ground-the-game-picks.md) and looks how much higher the ground is at the new place.
- Up to the **step height**: the hero goes up. A little more when he is fast or falls.
- More than that, up to a second limit: he is stopped, as by a wall.
- **More than the second limit: this ground is not seen at all.** The game takes the next one below. If there is none, the hero is stopped too.
- So on a steep side with a floor below it, a quick step ends on the floor, inside the hill.

**Numbers**
- Step height 0.2 m for all three heroes (field 0x19C of the object in memory). Read by lining up the numbers in the file with the code, so **inference**, but the neighbours fit: gravity -100 (-80 for Arthur), height 1.8 (Betameche 1.5).
- The second limit follows from the pose of the hero, at least 0.1 m. Its usual size is not known.

**How the original levels do it**
- At the foot of steep parts, an invisible wall goes **up** from the edge of the lower ground. Level 2 has 1,811 of these and only 398 that go down. They run the same way round as the triangle of the lower ground.

**Tested in the game by the user (2027-01-01), first version:** hills can be walked on. On the ramp: 20 degrees fine. 35 degrees: sank in to the knees at the foot, a jump helped. 45 degrees: an invisible wall at the foot. 55 degrees: also a wall from below, but one can walk down and up again, and sinks in to the head near the floor.
- So **heroes can climb 55 degrees** when they are already on the slope.
- Sinking in: the floor below the ramp was only cut out in whole square metres, so up to 1 m of it was left under the edge. 1 m at 35 degrees is 0.7 m, at 55 degrees 1.4 m.

**What the editor does now**
- No more walls at the foot of slopes. Only vertical sides have walls. Where heroes should not get up, one paints [slides](sliding-grounds.md).
- When saving, every floor with a hill on it is switched off for the game (second flag 1), and a copy `new_cut_<name>` is used instead. Its holes follow the edge of the hill **exactly**. The same where two hills lie over each other: the lower one gets the hole.
- After saving and when loading, the editor takes the copies away again, also in the same order. Code: `arthuritis/app/GameGrounds.cpp`.

**Checked with a simulated hero** on a copy of the test level: 0 of 4,872 walks get more than 0.2 m below a surface, even without any walls. An earlier check allowed 0.5 m and missed the knees. The new version is **not tested in the game yet.**
