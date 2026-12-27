# Enemies, squads and fight zones

**Confirmed**
- Arthur's enemy group is class **(4, 94)** (`EditorInterface.cpp:1793-1796`). It is registered with known base fields and a raw tail (`ClassRegister.cpp:1239`).
- Known fields: damage type settings, pool group, fight-zone groups, and `branches`, one per sector (`GameClasses/CKGameX2.cpp:1649-1680`).
- In Arthur, pools and spawn points are in the **fight zone**. In XXL2 they are in the squad (`CoreClasses/CKGroup.h:106`).
- `CKGrpFightZone` (`GameClasses/CKGameX2.cpp:1706-1788`) holds two zone boxes, squads, pools (pool, component index, enemy count), spawn points, constrained spawn points, unnamed squad pairs, vectors and three events.
- `ogUnkGFZThings`, the unnamed squad pairs, is marked "only used by Arthur" (`GameClasses/CKGameX2.h:2163`).
- The author was unsure which three events these are (TODO, line 1757).
- `CKGrpSquadX2` (`CoreClasses/CKGroup.cpp:234-335`) has phases, unnamed nested lists (`ogThings`, `ogBytes`, `ogVeryUnk`) and three events: start, enemy dead, squad dead.
- The Squads window can create zones, squads, phases, choreography keys and spots (`EditorUI/IGSquadEditor.cpp:864-1136`).
- Enemy models are not drawn for Arthur (`EditorInterface.cpp:1556`).

**Bug, confirmed:** see [bug-enemy-initial-count.md](bug-enemy-initial-count.md).

**Unknown:** the raw tail of (4, 94), and the unnamed squad and zone fields.

---
Basis: reading the source at commit `d606cfc`. Not tested on Arthur game files. Labels are explained in [README.md](README.md).
