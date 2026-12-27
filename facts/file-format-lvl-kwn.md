# LVL file layout as the editor reads it

**Confirmed** for Arthur. File: `LVL%03u/LVL%02u.KWN`. Reader `KEnvironment.cpp:180-377`, writer `KEnvironment.cpp:399-534`.

1. u32 header size. Arthur has it, while XXL2 PC does not. The value is an end offset and is ignored on load.
2. u8 number of sectors
3. 16 bytes game UUID. It must match the one in `GAME.KWN`.
4. u32 `lvlUnk2`. On save it becomes the total number of classes.
5. For each of 15 categories: u16 number of classes, then per class:
   - u16 total objects, u16 level objects, u16 globals, u8 `globByte`, u8 instantiation type
   - a 16-byte UUID per global
   - a 16-byte UUID per level object, only if `globByte` is set
6. 8 bytes, skipped on load and written as zero
7. For each category in file order: u16 number of non-empty classes, u32 end offset, then per class:
   - u32 end offset
   - unless the type is `Globally`: u16 number of globals, level-specific data for each, then u16 start id (0)
   - per object: u32 end offset, then object data
8. u32 offset of the next position, u32 number of name tables (1 + sectors), then the tables

**Safety checks:** offsets are only checked with `assert`. The loader does not skip ahead to recover.

**Unknown:** whether the 8 skipped bytes are always zero in Arthur.

---
Basis: reading the source at commit `d606cfc`. Not tested on Arthur game files. Labels are explained in [README.md](README.md).
