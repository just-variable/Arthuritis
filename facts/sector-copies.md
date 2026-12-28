# Sectors contain rough copies of their neighbours

Found 2026-12-28, because textures covered the flagstone and the gate in level 3. (Confirmed in the level data and in pictures)

**What it is:** each sector has its own version of the places around it, usually a rough one with few triangles. It is what you see in the distance while that sector is loaded. It is normal scenery directly in the sector's root node, not part of the far background node, so hiding [the far background](far-background-objects.md) did not hide it.

**Example, flagstone of level 3 (sector 1):** sectors 4, 5, 7 and 8 have a surface 0.5 above it, sector 6 has one 6.9 above. Copies in sectors 2 and 8 even include a rough flagstone.

**In the game** only the sector the hero is in should be visible, with the shared one. (Inference)

**In the editor (second version, 2026-12-28):** the user chooses the sectors with numbered buttons, green means shown. They are in the Main window, and in Arthuritis also in the toolbar.
- Click: show or hide a sector. Several can be on at the same time, but then their copies can cover each other.
- Right-click: show only this one, or show only this one and fly there.
- The mouse over a number shows the description from the trigger group of the sector, such as "Sector 2: arthur learns the moustik".
- "All" shows everything, as the editor did before.
- A newly loaded Arthur level starts with sector 1. Loading the same level again keeps the choice. Other games start with all sectors.
- The shared sector is always shown. Hidden sectors cannot be clicked. Beacons, grounds and detectors follow the same choice.
- "Fly there" in Arthuritis switches to the sector of the object if it is hidden.
- "Far background" only means the sky and far scenery again.

**What did not work (first version):** showing the sector around the camera automatically. The guess was right in 89 to 100% of views, but the user found it very confusing that things appeared and disappeared while flying. Sectors also overlap, so a position does not tell the sector. **Lesson: the view only changes when the user asks for it**, same as with the [logic map](arthuritis-logic-map.md).

**Where:** `shownSectors`, `isSectorShown`, `IGSectorSelector` and `flyToSector` in `EditorInterface.cpp`.

**Checked in level 3, only sector 1 shown:** 49 clicks at the gate hit it 49 times, with all sectors 0. At the flagstone 36 times, with all sectors 0, the others hit the floor next to it. All buttons and the menu work, all 14 levels open, and level 3 saves the same 10 files.
