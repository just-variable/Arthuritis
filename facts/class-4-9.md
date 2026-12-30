# Class (4,9): Group of push blocks

Status: decoded by Claude, 2026-12-27

**Confirmed**
- RESULT: 19 of 19 objects pass. COMPLETE LAYOUT.
- The files name it "S01_Pousser-Empiler", "S09_Pousser-Empiler", "S04_Pousser-Empiler". Found in levels 1, 2, 3, 4, 5, 6, 7, 8, 9, 13.
- One per sector that has push blocks. The name starts with the sector number, for example "S03_Pousser-Empiler".
- **Sector rule:** the effects and the node in here live in the sector file number (name - 1). Checked on all 19.
- References in it: animation lists (9,1), sound lists (9,4), scene nodes (11,3), particle effects (11,19), cloned animated nodes (11,22), sounds (12,173).

**Inference**
- The blocks (2,12), (2,35) and (2,36) share the sounds and animations stored here. A push block in a new sector needs such a group.

**Update 2026-12-29:** the editor makes such a group when it is needed: see [adding-blocks-and-bars.md](adding-blocks-and-bars.md).

**Unknown**
- The numbers.
- Fields named `unk` in the layout, or named only by number.

Layout: `arthur-research/layouts/4_9.txt`
