# Clones

**Confirmed**
- Clones are shared models used by many nodes, such as bonuses and enemies. `CCloneManager` holds them.
- The Clones window imports and exports their models as DFF (`EditorUI/IGCloneEditor.cpp`). It has no add or delete.
- `prepareLevelGfx` maps nodes to clones for drawing (`EditorInterface.cpp:746-771`).

---
Basis: reading the source at commit `d606cfc`. Not tested on Arthur game files. Labels are explained in [README.md](README.md).
