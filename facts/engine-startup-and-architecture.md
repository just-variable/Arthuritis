# Startup and architecture

**Confirmed**
1. `main.cpp` reads the project, finds the platform and registers classes (line 244).
2. `KEnvironment::loadGame` reads `GAME.KWN` (line 247).
3. `KEnvironment::loadLevel` reads the level and its sectors (line 254).
4. `EditorInterface` is created and `prepareLevelGfx` builds the graphics data (lines 257-258).
5. The frame loop calls `iter` for the windows and `render` for the 3D view (lines 261-282).

- One `KEnvironment` object holds the whole level: `globalObjects`, `levelObjects`, `sectorObjects`, name tables and UUID maps (`KEnvironment.h:77-107`).
- Windows change the live objects directly. No undo step was seen in the code read.
- `EditorInterface::iter` starts at `EditorInterface.cpp:773`, `render` at 1124, and `IGMain` (load, save, test) at 1811.
- Hex mode loads a level to view raw objects. Its Save button does nothing, because the save call is commented out (`HexEditor.cpp:38-40`).

---
Basis: reading the source at commit `d606cfc`. Not tested on Arthur game files. Labels are explained in [README.md](README.md).
