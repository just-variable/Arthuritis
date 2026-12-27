# Textures

**Confirmed**
- `CTextureDictionary`: `CoreClasses/CKDictionary.cpp:43-135`.
- The window can insert, replace, remove and export textures, for the level and each sector (`EditorUI/IGTextureEditor.cpp:24-147`). It has no game version checks.

No Arthur-specific limit was found in the code.

---
Basis: reading the source at commit `d606cfc`. Not tested on Arthur game files. Labels are explained in [README.md](README.md).
