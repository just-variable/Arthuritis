# Grounds, walls and collision meshes

Code: `CoreClasses/CKLogic.cpp`. Window: `EditorUI/IGGroundEditor.cpp`.

**Confirmed**
- Grounds are collision models that say where characters can stand. Arthur uses the XXL2 layout.
- Layout of `ICollisionMesh` (lines 16-70): u16 triangle count, u16 vertex count, triangles (3 x u16), vertices (3 floats), bounding box, two u16 parameters, one byte, one sector reference.
- `CGround` puts a size before it, and adds infinite walls, finite walls and two floats after it (lines 72-117).
- `CKMeshKluster` lists a sector's grounds and walls (lines 153-184).
- `CDynamicGround` adds position, rotation, a node reference and a matrix (lines 355-378).
- The window can import and export OBJ, turn grounds into visible scene geometry, edit flags, and move or delete grounds.
- OBJ import clears infinite walls. Deleting shows a warning about corruption.
- Moving a ground does not recalculate its negative height (TODO, line 142).

**Possible bug, inference:** in `CDynamicGround::onLevelLoaded`, a `continue` at line 393 skips the sector counter. A ground listed in several sectors could look up its node in the wrong one.

---
Basis: reading the source at commit `d606cfc`. Not tested on Arthur game files. Labels are explained in [README.md](README.md).
