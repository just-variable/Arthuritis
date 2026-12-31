# Animated characters (2,208): villagers, guards, insects

Read from the game code (loading 541920, start 542190, commands 544320) and all 612 normal ones, 2026-12-30.

**What they do** (`ogUnk1`):

| Value | How many | Meaning |
|---|---|---|
| 3 | 125 | stands still |
| 0 | 75 | walks around inside a box |
| 1 | 182 | flies around inside a box (mostly mosquitos far away) |
| 2 | 230 | follows a path `ogObj1` (12,23) |

**Fields**
- `ckhmcUnk3` is the home place and `ogFloats[0]` the direction there, `atan2(-z.x, z.z)` of the model. Both fit the model in all 382 without a path. They have to follow when the thing is moved. The editor does that.
- `ogVec1` and `ogVec2` are the lowest and highest corner of the box to move in. Without a use they hold rubbish (-431602080).
- `ogFloats[1]` is the speed.
- `ckhmcUnk0`, flags: 800 = hidden at the start, 400 = plays its first animation, 10000 = starts at a random moment, 40 = shadow, 1 = stands on the floor.
- `ckhmcUnk25` animations, `ckhmcUnk26` sounds, `ckhmcUnk27` ball for touching. The ball hangs in the common tree "Secteur Commun", like the boxes of [breakable things](breakable-things.md).
- `ckhmcUnk28` shadow, `ogObj2` a list of numbers (6,17), `ogObj3` what it says (6,53), mostly empty.

**Commands:** 0498 show or hide (sets or clears bit 4 of the model), 0499 back to the start.

## In the editor

- 161 of 612 can be added, in 32 looks (Add window, "Characters"). They face the camera, are visible and say nothing.
- The group was missing in the Add window at first, by accident. Fixed on 2026-12-30.
- Settings in Details: visible at the start, and how far they may walk or fly away.
- **The animation** is played by a "blender" (13,53) with two controllers (13,45) or two more blenders inside. The inner ones link back to the blender they belong to.
- **Not yet:** those that follow a path (183), the far mosquitos (their model has the flag 1000, so it is probably drawn in another way), and models with extra parts such as the tall guard.
- **Collisions:** most villagers have none, so heroes probably walk through them. The happy ones of level 4 have some.
- Checked: added from levels 1, 2, 3, 4, 5, 6, 9 and 12 and removed with nothing left. Not tried in the game yet.
