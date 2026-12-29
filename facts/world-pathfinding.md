# Pathfinding

**Confirmed**
- The service holds the node list, one float, and for Arthur and later a quadtree: branch references and integers (`CoreClasses/CKService.cpp:629-657`).
- A node has a bounding box, a grid of 4-bit cells, transitions and other nodes (`CoreClasses/CKLogic.cpp:534-602`).
- A transition has a target node, values and doors made of a source and a destination box (`CoreClasses/CKLogic.cpp:604-648`). Arthur uses the XXL2 layout.
- The window can add and remove nodes, transitions and doors, resize grids and paint cells (`EditorUI/IGPathfindingEditor.cpp`).
- Nothing in the window touches the quadtree.

**Inference:** the quadtree goes stale after nodes are added, removed or resized.

**Unknown:** the quadtree layout, and whether cell values 0, 1, 4 and 7 mean the same as in Asterix.

---
Basis: reading the source at commit `d606cfc`. Not tested on Arthur game files. Labels are explained in [README.md](README.md).
