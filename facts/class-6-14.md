# Class (6,14): Look of an enemy in one sector

Status: decoded by Claude, 2026-12-27

**Confirmed**
- RESULT: 266 of 266 objects pass. COMPLETE LAYOUT.
- It has no name in the files. Found in levels 2, 3, 5, 6, 7, 8, 9, 10, 12, 13.
- One object per enemy type and sector. An enemy (2,25) or rider (2,32) has one slot per sector.
- **Sector rule:** the animated nodes in here live in a sector file. Slot number i of the enemy means sector file i - 1 (slot 0 is the level file). Checked on all 561 such references.
- The byte in front decides the form: 3 = normal enemy, 2 = rider on a Moustik, which has fewer fields at the end.
- References in it: animation lists (9,1), sound lists (9,4), scene nodes (11,3), animated nodes (11,21), sounds (12,173), controllers (13,53) in 230 of 266, cloned animated nodes (11,22) in 201 of 266.

**Inference**
- The editor name "enemy sector component" fits. Copying an enemy to another sector needs a look for that sector.

**Unknown**
- The null references. They were null in every object.
- Fields named `unk` in the layout, or named only by number.

Layout: `arthur-research/layouts/6_14.txt`
