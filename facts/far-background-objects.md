# Far background scenery

Every sector can have a node `Noeud Background Secteur NN`, class (11,10) `CSGBkgRootNode`. The shared sector has `Noeud Background Secteur Commun`. Everything below it is scenery that should look far away: sky and cloud domes, distant trees, smoke, tiny far villagers.

- All 14 levels have them, 110 in total.
- The object `CBackgroundManager` (13,26) links each sector to its background node.
- The editor draws them at their stored position, so they overlap the real level. How exactly the game places and draws them is not researched.

**In the editor (2026-12-27):** the checkbox **Far background** in the Main window shows them. It is off at every start. Hidden scenery also cannot be selected by clicking. Nothing changes in the level file: this only affects the view.

**Not everything that covers the level is far background:** see [sector copies](sector-copies.md).

**Where:** `showBackgrounds` in `EditorInterface.h`, used by `DrawSceneNode` and `checkNodeRayCollision` in `EditorInterface.cpp`.

**Checked** in level 2, sector 01: pictures with and without, and 63 clicks in all directions hit background parts 144 times when shown, never when hidden. All 14 levels still draw.
