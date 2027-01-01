# Adding a new sector to a level

Done 2026-12-29 for the test level with `arthur-research/tools/add_test_floor.py`. **Confirmed in the game by the user the same day:** the game accepts the new sector. Compared in 14 levels, so "always" means in all of them.

**The game has empty sectors itself:** levels 4, 5, 6, 8 and 9 contain sectors without anything in them. Sector 11 of level 5 was the example.

## What every sector needs

**In its own file:** texture list (9,2), sound list (9,3), root node (11,2), background node (11,10), mesh kluster (12,66), animations (13,55). All may be empty. With enemies in the level also a node (11,9) "Branch Root Enemy secteur NN".

**In the level file**
- One (12,4) sector and one (12,157) detector list, which may be empty.
- One entry at the end of the lists in (12,5) level, (0,3) sounds, (13,8) animations and (13,26) backgrounds.
- (1,11) beacon service: **stored backwards**, the last sector comes first and the shared part last. A new sector goes to the front, five zeros if it has no beacons.
- The number of sectors in the header, a table of names, and the counts of all types.

**Hidden tables with one slot per sector**, easy to miss:
- (4,94) enemy group: two lists, to the zone groups (4,100) and the nodes (11,9). A new (4,100) also needs a bundle (12,3) and a place in the group chain.
- (2,25) and (2,32) enemies: a count of one byte at offset 24, then one link per sector, which may be empty.
- (13,47) spawn pools: two lists, all slots used. The values of the last sector were copied.

**Also:** 80 moving grounds of the shared part are in the mesh kluster of every sector of level 3, so the new one has them too.

## No ids change

The new sector is the last one, and in the level file only types without objects in sectors get new objects. So all existing links stay valid.

## File positions inside objects

Game states (12,32) in the level file store **absolute file positions**: after each link, the end of that entry, in seven lists. When the file grows, they must be corrected, otherwise reading fails later ("bad allocation" in the editor). The editor does it when saving. A search through 5 levels and `GAME.KWN` found no other type with positions.

## The floor

- Center (-28, 200, 61), 120 x 120. The sky dome of level 3 is at a fixed place around the level (about 500 wide at the bottom, up to y = 277, [much narrower at the height of the floor](how-to-add-a-sector-with-tunnel.md)), so the floor has to be inside it. It is above everything else.
- The picture is the moss of the village ground from the shared textures.
- The ground has walls around the edge that cannot be passed. Triangles of grounds face up (5,302 of 5,302 in level 3). Walls run in the direction of the triangle edges (92%).
- The size at the start of a ground is triangles x 6 + vertices x 12 + walls x 4 (or x 12 with heights), rounded up to 4.

## The start

- The start point in `GAME.KWN` holds the sector number, changed from 1 to 10. **Inference:** the game loads this sector at the start.
- Its two beacons (group 46 of the shared part) were moved to the middle of the floor.
- Its event was removed, because it starts the first cutscene of level 3. Most other start points have no event either.

**Checked:** the editor opens the level with ten sectors, and saving gives the same files, except the usual 239 leftover bytes. The other nine sectors are unchanged.

**Unknown:** if music plays there. The user only said that it works.
