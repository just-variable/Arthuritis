# Load order and late binding

**Confirmed**
1. Level objects are created empty, then filled.
2. Sectors load one by one, after the level.
3. `onLevelLoaded` runs on level objects, then on sector objects. `onLevelLoaded2` follows in the same order (`KEnvironment.cpp:324-344`).
4. Name tables load last (`KEnvironment.cpp:346-374`).

`onLevelLoaded` is where references into sectors are bound:
- Hooks: all postponed fields, to `x2Sector - 1` (`CoreClasses/CKHook.cpp:143-179`)
- Trigger actions: to the domain's `activeSector - 1` for Arthur (`CoreClasses/CKLogic.cpp:1312-1316`)
- Detected movables: to `dtmovSectorIndex - 1` (`CoreClasses/CKLogic.cpp:1874-1880`)
- Animation sectors: entry `i` to sector `i - 1` (`CoreClasses/CKGraphical.cpp:362-367`)
- Enemy group `branches`: entry `i` to sector `i - 1` (`GameClasses/CKGameX2.cpp:1674-1680`)

A comment above the trigger code says Arthur uses `CKTriggerSynchro`. The code itself uses `activeSector` for Arthur.

---
Basis: reading the source at commit `d606cfc`. Not tested on Arthur game files. Labels are explained in [README.md](README.md).
