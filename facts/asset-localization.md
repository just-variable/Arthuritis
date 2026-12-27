# Localization

**Confirmed**
- Arthur has its own branches for reading and saving (`LocaleEditor.cpp:139-309`, `CKLocalObjectSubs.cpp`).
- Fonts are in the per-level language file (LLOC), not the global one (GLOC).
- There is an extra index per language, `langArIndices` (`CKLocalObjectSubs.cpp:94-97, 160-163`).
- Each language texture has an extra u16, which must be 0 (`CKLocalObjectSubs.cpp:24-27, 69-70`).
- Strings are UTF-16. ID strings come first, then standard strings.
- String counts come from the global `CLocManager` in `GAME.KWN`. Arthur also stores one u32 per standard string there (`CoreClasses/CKLogic.cpp:1732-1736`).
- Localized dialogue has per-line durations, an extra float and byte per line, a dialogue index and one unknown u32 (`CKLocalObjectSubs.cpp:215-257`).

---
Basis: reading the source at commit `d606cfc`. Not tested on Arthur game files. Labels are explained in [README.md](README.md).
