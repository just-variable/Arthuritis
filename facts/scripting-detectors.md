# Detectors

**Confirmed**
- Shapes (`CMultiGeometryBasic`, `CoreClasses/CKLogic.cpp:1823-1844`): 0 box, 1 sphere, 2 rectangle.
- An event detector has three events, in this order: exit, presence, enter (`CoreClasses/CKLogic.cpp:1846-1852`).
- Arthur's `CKSectorDetector` has only a detector list. XXL2 also has a geometry list (`CoreClasses/CKLogic.cpp:1813-1821`).
- Arthur's `CKDetectedMovable` can hold several movables (`CoreClasses/CKLogic.cpp:1861-1872`).
- The window can add event and music detectors, change shape and edit fields (`EditorUI/IGDetectorEditor.cpp:189-271`). It cannot delete them.
- In the 3D view, detectors can be moved only.

---
Basis: reading the source at commit `d606cfc`. Not tested on Arthur game files. Labels are explained in [README.md](README.md).
