# Class (2,70): Spawnable obstacle

Status: decoded by Claude, 2026-12-27

**Confirmed**
- RESULT: 120 of 120 objects pass. COMPLETE LAYOUT.
- The files name it `CKHkArSpawnableObstacle`. Only in level 14, the ship ("corvette") level.
- After the fields every hook has: type number, group (4,17), model (11,12), box (11,18), sound list (9,4).
- The type number (0 to 8) always matches the group, for example "Obstacle corvette type 1".

**Inference**
- The box is used to detect hits.

**Unknown**
- Fields named `unk` in the layout.

Layout: `arthur-research/layouts/2_70.txt`
