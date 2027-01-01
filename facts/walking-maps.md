# Walking maps: where heroes can go and push blocks

Found 2026-12-30 by reading the game code and all levels. Each map is a (12,16) in the list of the service (1,6). See also [world-pathfinding.md](world-pathfinding.md).

**Why it matters:** a hero can only push a block from a square that is on a walking map. The block looks up the square next to it. Without a map the answer is "no", and the hint "push" does not come (block code 0x555E00 and 0x555C00).

**Confirmed in the files**
- A map is a box with squares of exactly one metre, on whole numbers, in all levels that were checked. The biggest is 90 x 74.
- Nearly all squares are 1 (free) or 7 (wall). 0, 4 and 5 are rare.
- All blocks that were compared (levels 1 to 5) stand on a map.
- Maps are only in the level file. Adding one at the end changes no other numbers.
- Ways between maps (12,2) have two boxes, one on each side of the border. The most usual kind: strips of half a metre, kind 1, value 0x800F, 0.5.

**The search tree.** The game finds a map through a tree: the service has four branches and four numbers (middle x, middle z, half size x, half size z).
- (12,107) splits an area in four. Order: low x and low z, low x and high z, high x and low z, high x and high z.
- (12,100) is the list of maps that cross that square. This answers what the numbers in [arthur-spatial-tree-12-107.md](arthur-spatial-tree-12-107.md) are.
- A map that is not listed there is not found. Only maps inside another map are sometimes left out.
- Code: search 0x485FF0, tree 0x485A00, list 0x485C90, value of a square 0x485770, test if a hero may go there 0x4E5690.
- While a block stands on a square, the game adds 8 to its value (0x4856C0).

**What the editor does** (`arthuritis/app/WalkingMap.cpp`)
- A new block gets a map for the whole floor around it, if there is none. The floor of the test level gets four maps of 60 x 60, joined on all sides.
- For a block that is already there: select it, then "Make it pushable" in the Details window. It also puts the block in the middle of a square.
- Added [fences](fences-and-barriers.md) are walls on the map (since 2027-01-01).
- Added gates, bars and plates are not walls on the map, because they can be moved. **Not tested:** what a block does when it is pushed into one of them.
- Steep parts and high edges of [ground made with the editor](terrain.md) are walls on the map too.
- The maps stay when the block is removed.

**Checked on a copy of the test level:** all 14,400 squares of the floor are found the way the game does it, and 14,921 old squares still give the same answer.

**Confirmed in the game by the user, 2026-12-30:** blocks can be pushed on the new floor.

**Friends need the map too:** with it, Selenia and Betameche follow the leader and no longer start glitched (told by the user, 2026-12-30). Nothing else was changed for them.
