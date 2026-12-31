# One selection, with back and forward

Built 2026-12-28 for step 2.6 of Arthuritis.

**What you see**
- Selecting something in the 3D view, scene graph, Hooks, Triggers, logic map or details selects it in all of them. The 3D view shows its name.
- Back and forward: arrows in the details, buttons in the map, Alt + Left/Right, or the side buttons of the mouse.
- "Recent and favourites" in the details. The star makes a favourite.
- Favourites are saved in `Documents/Arthuritis/favourites.tsv`. Back, forward and recent start empty with every loaded level.

**How it works**
- Every window reports a click in `EditorInterface::picked`. Arthuritis reads it once per picture and calls `selectEverywhere`, which changes the other windows without opening them.
- Comparing "is another object selected than before" was not enough: door, rule, door again went unnoticed.
- The 3D view and windows never move by themselves. An object in a hidden sector is selected, but not marked in the 3D view.
- Scenery has no logic. Since 2026-12-30, clicking it or nothing selects nothing, see [the Triggers window](triggers-window.md).

**Two bugs fixed on the way, both in `EditorInterface.cpp`**
- Clicks exactly where triangles meet hit nothing, because of rounding errors. "Fly there" aims exactly at such a point of the pressure plate in level 3.
- A click selected the outermost node, so a hook on an inner node was not found.

**Checked with simulated clicks in level 3:** plate (3D), rule, door, back to the plate step by step and forward again, in all windows. Also with map and details closed, and favourites after a restart. All 14 levels open, and changing levels works.
