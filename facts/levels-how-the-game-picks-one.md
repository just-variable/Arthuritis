# How the game picks a level

**Answer, confirmed in the game on 2026-12-27: the game accepts an extra, 15th level with a new number.** Nothing in the program has to be changed, only `GAME.KWN` and a new `LVL011` folder.

Found 2026-12-27 for step 1.9 of the [roadmap](../ROADMAP.md), from the game files and by reading the disassembled `GameModule.elb` of the disc version.

**Confirmed**
- The list of levels is in `GAME.KWN`, not in the program. The game structure (12,25) lists 14 stages (12,29), and each stage holds its **level number**. There is no stage with number 11.
- The program builds the file names from that number: `LVL%03d\LVL%02d.KWN`, `LVL%03d\STR%02d_%02d.KWN`, `LVL%03d\%02dLLOC%02d.KWN`, `LVL%03d\SPEECH\...` (code around 0x40B190 and 0x40B630).
- The number is cut to one byte when the file is opened, so 0 to 255 are possible. No check against a highest level was found in this code (0x404DB0).
- Every start point (12,35) belongs to a stage and a sector.
- **Travel to another level:** a trigger sends **0203** to a start point. The program takes the level number from its stage and loads that level (0x411A60). All 16 uses are in triggers such as "chargement niveau suivant" (load next level).
- **Chapters:** every chapter is a game state (12,32) in `GAME.KWN`, such as "N03_S01_EJeu_01_Start". It holds the start point and which game steps are finished. Some are marked "MODE AS".
- **0202** makes a start point the current one (231 uses, "Activation_SP"). Travelling uses it too.
- All 14 levels list all shared objects: 14 stages, 192 start points, 312 game steps.
- The editor's Test button writes the number of the next level to the right place in the disc version: 0x72D944, 0x88, 0x158. This matches the code.

**Unknown**
- Whether progress in the extra level is saved. The saved states (12,32) list 14 stages each, and the new one was not added to them.
- Whether travelling with 0203 into the new level works in story mode. In chapter mode it ends the level.
- Not possible without changing the program: a 14th chapter in the menu, see [the test level](test-level-plan.md). An existing chapter can be redirected.

## What a new level needs

1. A stage (12,29) in `GAME.KWN` with a free number and its own UUID.
2. At least one start point (12,35) that belongs to the stage.
3. Both listed in the game structure (12,25), and the counts raised.
4. A folder `LVLnnn` with the level, sector, language and speech files, all with the new number in their names.
5. In the new level: both objects in its list of shared objects, and the start point's level data (beacon address of the start).
6. A way in: a chapter state (12,32) with the start point, or a trigger that sends 0203 to it.

The other 13 levels did not have to be changed. Level 0 (the menu) ran without the new objects in its lists.

## The test

**Played once in chapter mode by the user, 2026-12-27.** The plate gave "end of level, return to chapters".
- **Confirmed:** the game starts with the extra stage in the list, the existing save still opens, level 3 runs with the added objects, and 0203 from the plate counts as finishing the level.
- From the user: chapter mode plays one level at a time and then returns to the menu. Only story mode continues to the next level.

**Played a second time, with chapter 3 set to the new start point: level 2 appeared**, which is level 11 here.
- **Confirmed** by the file times: after the start of the game it opened `LVL11.KWN` and `STR11_00.KWN`, and no file of level 2.

**How the copy was made.** In a separate copy of the game. The original is untouched.
- `GAME.KWN`: one more stage, "N11_Niv_test" with number 11, and one start point. Built by `arthur-research/tools/test_new_level.py`. Without additions it writes the original file byte for byte.
- `LVL011`: a copy of level 2 with renamed files. In its list, the stage and first start point of level 2 are replaced by the new ones.
- Level 3: the pressure plate at the first gate sends 0203 to the new start point instead of opening the gate. The two new objects were added to the level's lists.
- Checked: levels 0, 2, 3 and 11 load in the editor, and level 3 has no unexpected differences.
- Expected: stepping on the plate leads to the start of level 2, which is level 11 here. No normal path goes from level 3 to level 2.
- Limit: the other start points in level 11 still belong to level 2. After a checkpoint, the game may continue in the real level 2.
