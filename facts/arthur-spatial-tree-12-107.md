# Classes (12,107) and (12,100): a tree with four children per node

**Confirmed**
- (12,107), 3,898 objects, 24 bytes: four references, each to another (12,107) or to a (12,100), then two signed integers. All objects match.
- (12,100), 11,746 objects: a u32 count, then that many u16 values from 0 to 329. All objects match.

**Inference:** the two integers are the X and Z position where the area is split in four, and the u16 values are indices of items in that area. The pathfinding service (1,6) and (12,99) hold ids that look like references to these trees.

**Unknown:** what the indices refer to.

Layouts: `arthur-research/layouts/12_107.txt`, `12_100.txt`.

---
Basis: Arthur PC files read with `arthur-research/tools`, 2026-12-26. Labels are explained in [README.md](README.md).
