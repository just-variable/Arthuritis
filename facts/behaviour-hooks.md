# Hooks

Hooks attach behaviour to scene nodes, so they hold most gameplay logic.

**Confirmed**
- Base fields for Arthur: `x2UnkA`, `x2Sector`, `x2nextLife`, `next`, `life`, `node` (`CoreClasses/CKHook.cpp:13-31`).
- **In the original editor the Hooks window never opens for Arthur.** This fork fixes that, see [arthur-root-group-hooks-window.md](arthur-root-group-hooks-window.md). It needs `CKGroupRoot`, which is not registered (`EditorInterface.cpp:1002, 1087`, `ClassRegister.cpp:1231`). Cloning a hook needs it too (`Duplicator.cpp:309`).
- Workaround: the Object inspector shows and edits the known fields of any registered hook (`EditorUI/IGObjectInspector.cpp:33-61`). Double-click an object in the Objects window to open it.
- 52 hook classes from Olympic Games know only the base fields. The rest is raw bytes (`GameClasses/CKGameOG.h:21-107`). Not all 52 are registered for Arthur.
- These have layout branches that include Arthur (`GameClasses/CKGameX2.cpp`):
  - `CKHkDoor` (38-59)
  - `CKHkCrumblyZone` (68-97), with a field order used only by Arthur
  - `CKHkPlatform` (186-192)
  - `CKHkPressionStone` (813-834)
  - `CKHkMovableCharacter` (859-912)
  - `CKHkDynamicObject` (1226-1241), with `arUnkRef` only in Arthur
  - `CKHkRollingBarrel` (1277-1283)

- The root group class is known: see [arthur-root-group-hooks-window.md](arthur-root-group-hooks-window.md).
- In all levels, every hook's node exists in sector `x2Sector - 1` or in the level file, as the source assumes.

**Unknown:** the meaning of many hook fields. The layouts of all hooks are in `arthur-research/layouts`.

---
Basis: reading the source at commit `d606cfc`. Not tested on Arthur game files. Labels are explained in [README.md](README.md).
