# All different things that can be added

Made on 2026-12-30. File: `arthuritis/data/looks.tsv`. Code: `arthuritis/app/Catalog.cpp`, `AddWindow.cpp`.

- The 12 playable levels have 160 things to copy, but only **89 different looks**: 4 plates, 10 gates, 7 bridges, 44 lifts and moving things, 12 things that break, 7 push blocks, 5 swing bars.
- Same look = same type and same 3D models. For bridges also the number of parts.
- The Add window has one line for each, in groups, with the levels it is in. It is taken from the open level if that has one, otherwise from the first level in the list.
- Two swing bars and one metal ledge exist with different settings (such as times). They are one line: the first one found is copied.
- Push blocks and swing bars are grey if the open level has none, see [things from other levels](things-from-other-levels.md).
- **Names:** chosen by the user from pictures on 2026-12-30, on a local page, `Release/names/index.html`. 58 are the user's, the other 31 are the first suggestions, which the user left. The numbers on the page are in the same folder in `names.txt` and `groups.json`. The pictures come from the game, so they are not in the repository.

**Checked:** every thing of all 12 levels is in the list. All 81 that can come into the test level were added, saved and loaded again.

**Light puzzles (added 2026-12-30):** Light Ray (levels 5, 8, 13), Light Receptacle (stays on) (5), Light Receptacle (goes off again) (8), Fixed Mirror (Village) (5, 8), Fixed Mirror (Necropolis) (13), Turning Mirror (Village) (5, 8), Turning Mirror (Necropolis) (13).

**New, 2026-12-30:** things that break, moving things, characters and zones are in the list too. For characters the number in the key tells if they stand (3), walk (0) or fly around (1).
