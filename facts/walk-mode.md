# Walk mode in the 3D view

Built 2026-12-29 at the user's request. Checked with simulated keys, not yet tried by hand.

- **Space twice** switches between flying and walking, as in Minecraft. WASD walks, W twice runs, Space jumps.
- It uses the floors and walls that the game has for the heroes, from all sectors, also hidden ones. Moving grounds count where they are at the start of the level.
- Steps up to 0.5 need no jump. Whoever falls out of the level is put back on the last floor.
- "Fly there", loading a level, or anything else that moves the camera far switches back to flying.

**Guessed, not taken from the game:** eye height 1.6, width 0.7, speed 7 (running 14), gravity 25, jump speed 9 (about 1.6 high). So walking shows what is solid, but not exactly how far a hero can jump.

**Endless walls** are treated as 8 high, starting 0.5 below their edge, because levels have several floors above each other. This height is a guess too.

**Not included:** water, ladders, slippery or deadly floors, blocks that are only solid through their own type.

**Checked:** 400 random walkers in each of 10 levels (level 7: 340), 1.4 million steps. Always on a floor or falling. 10 times a wall was passed, each time over the top of a low one while dropping down behind it. About 0.1 ms per picture.

**Flying speed:** normal 21 instead of 30 per second (30% slower), fast still 120.

**Code:** `arthuritis/app/Walk.cpp`, called from `EditorInterface::iter` through `EditorShell::moveCamera`.
