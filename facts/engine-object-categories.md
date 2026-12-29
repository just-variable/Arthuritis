# Object categories

**Confirmed** (`EditorUI/IGObjectList.cpp:14-18`, `KObject.h:178-192`)

| Id | Category |
|---|---|
| 0 | Managers |
| 1 | Services |
| 2 | Hooks |
| 3 | Hook lives |
| 4 | Groups |
| 5 | Group lives |
| 6 | Components |
| 7 | Cameras |
| 8 | Cinematic blocs |
| 9 | Dictionaries |
| 10 | Geometries |
| 11 | Scene nodes |
| 12 | Logic |
| 13 | Graphics |
| 14 | Errors |

For XXL2 and later, including Arthur, files store object data in the order 9, 0, 1, 2 ... 8, 10 ... 14 (`KEnvironment.cpp:23-26`). The class tables use the plain order 0 to 14.

---
Basis: reading the source at commit `d606cfc`. Not tested on Arthur game files. Labels are explained in [README.md](README.md).
