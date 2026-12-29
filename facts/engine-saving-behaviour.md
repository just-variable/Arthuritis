# What happens on save

**Confirmed**
1. `onLevelSave` runs on every object (`KEnvironment.cpp:399-410`).
2. `prepareSavingMap` gives every object a new id from its current list position (`KEnvironment.cpp:655-704`).
3. The final LVL file is opened for writing at once (`KEnvironment.cpp:423`). **There is no temporary file or backup**, so a failure part-way leaves a damaged file.
4. All sector files are written again in full (`KEnvironment.cpp:525-526`).
5. If the output level folder is missing, the editor offers to create it. Language files are not created (`EditorInterface.cpp:1853-1873`).

Some values are recalculated, so they can differ from the original even with no edits:
- class total in the header
- trigger totals (`CoreClasses/CKService.cpp:903-919`)
- the padding value in the last pathfinding byte when a grid has an odd number of cells (`CoreClasses/CKLogic.cpp:585-586`)

`IOFile::read` ignores short reads (`File.cpp:9-11`).

---
Basis: reading the source at commit `d606cfc`. Not tested on Arthur game files. Labels are explained in [README.md](README.md).
