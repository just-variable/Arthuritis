# Which ground the game picks

Found 2027-01-01, because heroes walked through hills made with the editor. Read in the code of the game (`GameModule.elb`, disc version) and checked against all levels.

**Confirmed in the code and the levels**
- Every sector has a list of its grounds (in the mesh kluster, 12,17). To find what a hero stands on, the game goes through this list **from the start and takes the first ground that fits**. It does not look for the highest one.
- "Fits" means: a triangle of it is at this place, and it is not above the feet by more than the hero can step up. How far it is below does not matter.
- So if a floor is in the list before a hill, heroes always get the floor and walk through the hill. The same happens with a flat ground higher up: they fall through it.
- **Higher grounds have to come before lower ones.** In the 13 levels of the game and the menu, that is so for 4,136 of 4,144 pairs of grounds over each other.
- Moving grounds (lifts, bridges) follow the same rule, mostly.
- Only the grounds of the current sector and of the common part are searched.
- Invisible walls are not affected: the game looks at all of them. That is why fences worked.
- The game only looks at grounds with flag 1 of `param2`.

**In the editor**
- New grounds were added at the end of the list, so after the floor. In the test level 142 pairs of fixed grounds were the wrong way round.
- When saving, the editor now sorts the lists of its own sectors. Sectors of the game stay as they are. Code: `orderGrounds` in `arthuritis/app/Terrain.cpp`.
- A level made before only has to be opened and saved once.

**Checked on a copy of the test level, with the same rule as the game:** heroes stood on 109 of 4,293 places of the hills before, and on all of them after. In the game this was **not enough**: heroes still got into steep sides, see [how-heroes-walk-up.md](how-heroes-walk-up.md).

**Left over:** where two hills cut through each other without being joined, heroes can stand on the lower one of the two, up to about half a metre too low. A ball of matter on that place joins them.

**Code of the game:** picking 0x465A30 and 0x465B50, one ground 0x461980 (same as last time) and 0x461BD0, list of sectors 0x40EE30.
