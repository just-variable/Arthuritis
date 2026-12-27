# Bug: unique animation import is lost

**Confirmed.** "Import from .ANM (unique)" adds the animation to `commonAnims` (`CoreClasses/CKGraphical.cpp:369-377`). For Arthur, only `arSectors` is saved (lines 350-360).

The slot also gets an index into the wrong list (`EditorUI/DictionaryEditors.cpp:51-52`). It then points to an unrelated animation of the common level, or to none.

**Use instead:** "Import from .ANM (shared)", which replaces an existing animation everywhere it is used.

---
Basis: reading the source at commit `d606cfc`. Not tested on Arthur game files. Labels are explained in [README.md](README.md).
