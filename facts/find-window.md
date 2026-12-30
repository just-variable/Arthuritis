# One list to find everything

Built 2026-12-28 for step 2.7 of Arthuritis. The window is called "Find" and opens with its button or Ctrl + F.

**What it does**
- One search for objects, rules, cutscenes, dialogues, sounds, detectors, timers and more, the best result first. English, French, types and categories all work.
- Filters: category, sector (one, the shown ones, or the whole level), near the camera, and only things with logic.
- A click selects the thing in all windows. A double-click also flies there, if it has a place in the level. The 3D view never moves after a single click.
- "Near the camera" shows objects and detectors up to a distance of 30, the nearest first. Rules, music and cutscenes have no place, so they are not in it.
- "Show everything" adds the internal parts, 24,612 things in level 2 instead of 4,775.

**Names and words**
- "Grille" was translated with "grate", but most of them are gates. Short names now say "Gate". The climbing grates keep their name, because they really are grids.
- The search knows other words, such as "flagstone" for pressure plates and slabs, or "gate" for doors. The list is `otherWords` in `ThingList.cpp`.

**How it works**
- `arthuritis/app/ThingList.cpp`: search, categories and table. The Find window and the [list for actions](choosing-actions.md) both use it.
- `arthuritis/app/FindWindow.cpp`: the window and its filters.
- Things without any rule, such as most sounds, are not part of the logic map. `Logic::include` adds them when they are selected.
- The list is made again when things are added, removed or renamed, and when another level is loaded.

**Checked with simulated mouse and keyboard:** all 14 levels, changing levels with the window open, all filters, and level 3 still saves the same 10 files. A search takes less than 20 ms, also with everything shown.
