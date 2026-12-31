# Class (2,5): Fixed mirror

Status: decoded by Claude, 2026-12-27

**Confirmed**
- RESULT: 9 of 9 objects pass. COMPLETE LAYOUT.
- The files name it "Miroir fixe" or "Miroir relais". The editor's name CKHkFixedMirror fits.
- Starts with the block described in [class-2-3.md](class-2-3.md).
- Then two light rays (2,3), the float 45, a sphere (11,14), two nodes (11,3) and the next light object: a fixed mirror (5), a turning mirror (3) or a receptacle (1).
- The next-object links form the light chain. In level 5: relay 01, 02, 03, 04, then the turning mirror 02.
- Both rays always point back to this mirror.

**Inference**
- The two rays are the incoming and the outgoing ray, and 45 is an angle in degrees.

**Unknown**
- The three u32 and five floats near the end. They are the same in all 9 objects. The two zeros among them could also be empty event lists.

Layout: `arthur-research/layouts/2_5.txt`

**Since 2026-12-30:** what it does in the game is in [light-puzzles-how.md](light-puzzles-how.md).
