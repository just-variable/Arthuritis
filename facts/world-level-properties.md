# Level properties

**Confirmed**
- The button is hidden above XXL2 (`EditorInterface.cpp:997`). Arthur has no window for spawn position, sky colour or adding a sector.
- `CKLevel` has no level number and no `CKTriggerSynchro` for Arthur (`CoreClasses/CKLogic.cpp:1404-1409`).
- The existing "add sector" code creates the sector objects, texture dictionary, sound dictionary and mesh kluster (`EditorUI/IGLevelInfoEditor.cpp:19-60`). It was written for XXL1 and XXL2 and is only a guide.

---
Basis: reading the source at commit `d606cfc`. Not tested on Arthur game files. Labels are explained in [README.md](README.md).
