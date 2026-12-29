# Object ids and references

**Confirmed**
- Class id = `category | (class << 6)`.
- Object id = `category | (class << 6) | (index << 17)`. Category is 6 bits, class 11 bits, index 15 bits (`KEnvironment.cpp:910-943`).
- `0xFFFFFFFF` means no object.
- `0xFFFFFFFD` is followed by a 16-byte UUID (`KEnvironment.cpp:959-969, 980-989`).
- Example: class (4, 94) has class id `4 | (94 << 6)` = `0x1784`.
- The class of a referenced object is not checked when the reference is read. It is a plain cast (`KEnvironment.h:145-147`).

**Where a class's objects live** (`KEnvironment.cpp:666-695`)
- `Globally` and `LevelUnique`: indices continue from the level through each sector, so an id is unique in the level.
- `SectorShared`: indices restart after the level objects in every sector. The same id can mean different objects, so the sector must be known.

**Reference types**
- `kobjref`: a direct pointer with a reference count (`KObject.h:132-173`).
- `KPostponedRef`: keeps the number until `bind(sector)` is called. If never bound, it writes the original number back (`CKUtils.h:18-70`).
- `KWeakRef`: a pointer that becomes empty when the object is deleted (`CKUtils.h:349-364`).

A hook's sector is `x2Sector - 1`, where -1 means the common level (`CoreClasses/CKHook.cpp:41-43`).

---
Basis: reading the source at commit `d606cfc`. Not tested on Arthur game files. Labels are explained in [README.md](README.md).
