# Bug: enemy initial count is not saved

**Confirmed.** The fight-zone Pools tab shows "Enemy Initial Count" (`EditorUI/IGSquadEditor.cpp:1010`). Arthur's fight zone saves only pool, component index and enemy count (`GameClasses/CKGameX2.cpp:1719-1724`), so the edit is lost.

---
Basis: reading the source at commit `d606cfc`. Not tested on Arthur game files. Labels are explained in [README.md](README.md).
