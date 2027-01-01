# The editor stopped after a click on scenery

Reported by the user on 2027-01-01 while moving a flagstone. Two crash records (15:32 and 15:33) showed the same line. **Fixed the same day.**

**Cause:** the lines in the 3D view use a prepared list with one entry for each thing. A click on scenery, or on a zone that nothing uses, adds this thing to the editor's list at once, but the lines kept their old list until the next refresh, about a second later. In the crash records the editor knew 2,262 things and the lines 2,261, and the selected thing was the new one. Moving the flagstone was not the cause.

- It did not stop every time: it depends on what is in the memory behind the list.
- Scenery can be clicked since the fences (4.16). For unused zones the fault was there before.
- The wait of about two seconds before the window closes is probably Windows writing the crash record.

**Fix:** the lines make their list again if the number of things is different (`LevelLines::prepare`).

**Test:** the same clicks stop the old version at once, the new one goes through them. The earlier test of the fences had the lines switched off, so it did not find this.

## Still open: four older crashes

2026-12-31 at 16:43 (twice) and 17:49, 2027-01-01 at 14:33, all in `DrawSceneNode`. They are **not** the same fault.

- The open level had 9 sectors, so it was not the test level (10 or 11). Levels 2, 3 and 10 have 9.
- It happened at the first sector, which is the one shown after opening a level. In the last two cases a level with 11 sectors seems to have been open before.
- 26 level changes in a test, with clicks on models in between, did not bring it back.
