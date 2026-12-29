# Lines and flagged paths

**Confirmed**
- The Lines window edits points of `CKLine` and point values and events of `CKFlaggedPath` (`EditorUI/IGLineEditor.cpp:10-74`).
- Segment lengths are recalculated when points are added or removed, but not when a point is moved.
- Arthur adds a list of (u32, float) pairs to `CKFlaggedPath` (`CoreClasses/CKLogic.cpp:661-667, 679-685`). The window neither shows nor updates it.

**Unknown:** what those pairs mean.

---
Basis: reading the source at commit `d606cfc`. Not tested on Arthur game files. Labels are explained in [README.md](README.md).
