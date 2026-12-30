# Removing things and rules

Built 2026-12-29 (step 4.6 of the roadmap). **Confirmed in the game by the user the same day.**

**How it works**
- "Remove" in Details, or the Delete key in the 3D view. It always asks first, and lists what goes with it.
- **Rules that wait for the thing** are removed too, if they were added. If a rule of the original game waits for it, it cannot be removed until that rule waits for something else.
- **Commands for the thing** in other rules are taken out. Those rules stay, even without commands.
- To get something back, load the level again without saving. There is no undo.
- Only things and rules that were added can be removed: names that start with `new_` or `test_`, and the two rules of the first test plate.

**What has to be cleaned up for a plate or gate**
- Its nodes, models, materials, grounds, sound list and sounds are deleted.
- It leaves both chains of its group, the mesh kluster and the root node of the sector.
- Its event values go away with the rules that use them.
- Textures and recordings stay in the sector, the next copy uses them again. An empty rule group can stay as well.

**The hole of the first test plate:** `test_plate` sits in a hole in the floor. When it is removed or moved, the hole closes, and the plate is placed 0.11 above the floor. The original floor tool can then not be used again on that level.

**Original things: not yet.** 91 of 108 gates are in game steps (12,26), which are tied to saved games. Their numbers would also shift for links in raw types, see [this risk](risk-stale-ids-in-raw-bytes.md).

**Lesson for tests:** a test deleted one of the user's own names from `Documents/Arthuritis/own-names.tsv`, because new things forget an old name with the same number. It was put back. The test program now uses a file of its own. Tests must never use the files in Documents.

**Checked:** in all 14 levels everything possible was added and removed again in random order (142 steps). Nothing was left over except textures, recordings and empty rule groups. In a copy of the user's level, a plate with two rules, two gates and the test plate were removed with the real windows, and new ones added afterwards.

**Code:** `planRemoval` and `removeThing` in `arthuritis/app/AddThings.cpp`, `RemoveQuestion` in `AddWindow.cpp`.
