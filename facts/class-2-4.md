# Class (2,4): Light receptacle

Status: decoded by Claude, 2026-12-27

**Confirmed**
- RESULT: 8 of 8 objects pass. COMPLETE LAYOUT.
- The files name it "Réceptacle de lumière". The editor's name CKHkLightReceptacle fits.
- Starts with the block described in [class-2-3.md](class-2-3.md). The two events hold 43 links to (12,141).
- Then a node, a list of 1 or 5 nodes with a float each, a sphere (11,14) and sounds (9,4). The list explains the varying size together with the events.

**Inference**
- The float per node (0.75 to 1.2) may be a scale or speed of a ring.

**Unknown**
- The u8 at 0x18 (2 or 34) and the other `unk` fields.

Layout: `arthur-research/layouts/2_4.txt`

**Since 2026-12-30:** what it does in the game is in [light-puzzles-how.md](light-puzzles-how.md).
