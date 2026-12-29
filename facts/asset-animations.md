# Animations

**Confirmed**
- Arthur stores one `CSectorAnimation` per sector, plus one for the common level. `CAnimationManager` lists them in `arSectors` (`CoreClasses/CKGraphical.cpp:337-367`).
- An animation slot holds a number: top 8 bits = sector entry, low 24 bits = animation index. -1 means empty (`EditorUI/DictionaryEditors.cpp:25-29`).
- Sector entry 0 is the common level, and entry 1 is sector 0.
- Each animation has two extra u32 values, `arAnimValues` (`CoreClasses/CKGraphical.cpp:388-390, 404-406`).
- "Import from .ANM (shared)" and export work through `arSectors`, so they suit Arthur.
- The order of Arthur's animation sets is an open TODO (`EditorUI/DictionaryEditors.cpp:20`).

**Bug, confirmed:** "Import from .ANM (unique)" loses the animation on save. See [bug-unique-animation-import.md](bug-unique-animation-import.md).

**Unknown:** the meaning of the two extra values.

---
Basis: reading the source at commit `d606cfc`. Not tested on Arthur game files. Labels are explained in [README.md](README.md).
