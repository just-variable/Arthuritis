# STR sector file layout as the editor reads it

**Confirmed** for Arthur. File: `LVL%03u/STR%02u_%02u.KWN`, where the numbers are level and sector. Reader `KEnvironment.cpp:536-604`, writer `KEnvironment.cpp:606-652`.

1. For each of 15 categories: u16 number of classes, then a u16 object count per class
2. For each category in file order: u16 number of non-empty classes, u32 end offset, then per class:
   - u32 end offset, u16 start id
   - per object: u32 end offset, then object data

- The start id must equal the number of level objects of that class. For types other than `SectorShared`, objects in earlier sectors are added too (`KEnvironment.cpp:558-562, 587`).
- Class order and instantiation types come from the LVL file.
- Object names for sectors are in the LVL file, not here.

---
Basis: reading the source at commit `d606cfc`. Not tested on Arthur game files. Labels are explained in [README.md](README.md).
