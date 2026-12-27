# Arthur's root group is CKGroupRoot

**Confirmed**
- Class (4,1), named "Groupe Root", appears once in every level.
- It is the only group without a parent, in all 14 levels.
- It is 36 bytes, exactly the base group fields. All 14 objects match, and its child group reference is valid.
- The editor has this class as `CKGroupRoot` with id 1 (`CoreClasses/CKGroup.h:59`), but it is commented out for Arthur (`ClassRegister.cpp:1231`).
- The Hooks window only opens when it is registered (`EditorInterface.cpp:1002, 1087`).

**Inference:** registering it should make the Hooks window open for Arthur. Many hooks would still show only their base fields.

**Unknown:** whether other parts of that window work with Arthur. Needs a build to test.

---
Basis: Arthur PC files read with `arthur-research/tools`, 2026-12-26. Labels are explained in [README.md](README.md).

## Update 2026-12-27: changed on branch `arthur-hooks-window` (built and tested, see below)

**Confirmed**
- Registering `CKGroupRoot` alone is not safe. Unregistered classes are created as `CKUnknown` (`KEnvironment.cpp`, `constructObject`), and the Hooks window casts every object in the tree to `CKHook` or `CKGroup` without a check (`EditorUI/IGHookEditor.cpp`). It would read wrong memory.
- 40 hook classes and 8 group classes in Arthur's levels were unregistered, besides the root group. They are now registered as `CKPartlyUnknown<CKHook, N>` / `CKPartlyUnknown<CKGroup, N>`: common fields are read, the rest is kept as bytes (`ClassRegister.cpp`, `addPartlyUnknown`).
- The common fields fit all hooks and groups in the 14 levels: every link in them points to a hook or group as expected, the life links and `x2ref` are always empty.

**Side effect (good):** the links in the common part (next hook, node and so on) are now updated when objects are added or deleted. Links in the rest are still raw bytes.

**Tested 2026-12-27** with a small program that uses the new editor code:
- All 14 levels load. Following the tree the same way as the window reaches all 4,475 hooks and 449 groups. No wrong object, no crash.
- Saved without changes, 13 levels are byte for byte the same as the v0.5 saves. Level 0 was never saved with v0.5, but it differs from the original only in the same kinds of 2D menu objects as the others.
- Not tested: clicking in the real window, the Duplicate, Export and Import buttons, and the saved levels in the game.

**Older note, before the build:** open the Hooks window in every level, click through hooks and groups, save without changes and compare the files with `arthur-research/tools/compare_levels.py`.
