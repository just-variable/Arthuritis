# Scene nodes

Code: `CoreClasses/CKNode.cpp`. Window: `EditorUI/IGSceneNodeEditor.cpp`.

**Confirmed layout notes for Arthur**
- `CZoneNode` has a layout used only by Arthur: two u32 counts (type A, type B), the shape references, then one byte (lines 619-655). The meaning of A and B is unknown.
- `CNodeFx` has an extra byte in Arthur and later.
- `CNode` has an extra float, and `CSpawnNode` has extra data, in Arthur and later.
- `CFogBoxNodeFx` has an open "TODO: arthur?" at line 474. Coordinate data there is read only from Olympic Games on.

**Confirmed editor features**
- Tree view, reparent by dragging, add node, rename, edit local transform and flags
- DFF model import and export, and material editing
- No delete button was seen

These tools have no Arthur-specific limits. Drawing goes through `DrawSceneNode` (`EditorInterface.cpp:77-115`).

---
Basis: reading the source at commit `d606cfc`. Not tested on Arthur game files. Labels are explained in [README.md](README.md).
