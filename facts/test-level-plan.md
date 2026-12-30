# The test level

**Made 2026-12-29, confirmed in the game the same day.** Level 11, a copy of the original level 3, in the `Arthuritis` copy of the game. **Chapter 1** of the Chapters menu starts it.

**Make it again after replacing the folder with a fresh copy:** in `arthur-research/tools`, run `python make_test_level.py FOLDER_OF_THE_COPY`. It never writes to the original game, and stops if there is already a level 11 or a changed `GAME.KWN`.

Then run `python add_test_floor.py FOLDER_OF_THE_COPY` for the sector with the floor. It keeps other changes in the test level, and stops if the level already has ten sectors.

**What it changes**
- New folder `LVL011`: the files of level 3 with the number 11. The changed level 3 of the user is not touched and not copied.
- `GAME.KWN`: one stage "N11_Niv_test" and 25 start points, one for each of level 3. Otherwise a checkpoint would lead back to the real level 3.
- Chapter 1 keeps its name, but has the contents of chapter 3 with the new start point. So the training level (1) cannot be chosen from the menu in this copy.

**Known limits**
- The game steps still belong to level 3. Finishing one in the test level also counts for level 3. Saved progress in the test level is probably lost.
- Changes made to `GAME.KWN` while the editor is open are only seen after a restart of the editor.

**Checked:** levels 0, 1, 3 and 11 load, chapter 1 leads to level 11, no start point of level 3 is left in it. Saved by the editor, it differs from the source in the same 239 bytes as level 3 does.

# What is possible

**Goal of the user:** a copy of level 3 in the working copy of the game (`Arthuritis` folder), with a flat floor and sky in a new sector, to try out new plates, doors and so on.

## A new sector: possible

- **Confirmed in the files:** level 3 has 9 sectors, level 5 has 11. So a tenth sector is not more than the game already handles.
- **Confirmed (8 levels compared):** only 6 types are in every sector file: texture list (9,2), sound list (9,3), root node (11,2), one node (11,10), mesh kluster (12,66) and (13,55).
- In the level file there is one (12,4) sector object and one (12,157) detector list per sector, plus one for the shared part.
- The sector must also be counted in the header of the level file, in the name tables, and in the beacon service (1,11).
- A sector is loaded by a rule: command 1200 to its (12,4) object. Start points belong to a sector, so starting there may load it directly. **Unknown.**
- **Sector with floor, confirmed in the game 2026-12-29:** see [adding a new sector](adding-a-sector.md).
- **Plate and gate on the floor**, confirmed in the game 2026-12-29: `python add_test_objects.py FOLDER_OF_THE_COPY`, after the floor. See [adding a plate and a gate](adding-a-plate-and-a-gate.md).

## Into the Chapters menu

- **Confirmed in the file:** the list of chapters is in `GAME.KWN`, in the game manager (12,22). It is a list with a count (13) and one entry per chapter, each pointing to a game state (12,32). So the file has room for a 14th entry.
- The chapters: levels 1, 2, 3, 5, 6 (two), 7 (two), 8, 9, 10, 12 and 14. Levels 4 and 13 have none.
- **A 14th chapter does not work without changing the program.** Found in the code of the game: scrolling uses the number from the file, but starting a chapter (0x5243CA) does nothing for every chapter after the 13th. The pictures are also only made for 13.
- **Confirmed in the game (2026-12-27), as the safe way:** an existing chapter can be pointed at a new level. Then that chapter starts the new level, and its own level stays untouched but cannot be chosen from the menu.
- Level 3 itself does not have to be replaced in either case. See [how the game picks a level](levels-how-the-game-picks-one.md).
