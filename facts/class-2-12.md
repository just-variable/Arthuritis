# Class (2,12): Block to push and stack, type 0 (Pousser-Empiler)

Status: decoded by Claude, 2026-12-27

**Confirmed**
- RESULT: 32 of 32 objects pass. COMPLETE LAYOUT.
- The files name it "s03_mec_Pousser-Empiler 02", "s03_mec_Pousser-Empiler 01", "s09_mec_Bloc_haut". Found in levels 1, 2, 3, 4, 5.
- Belongs to group (4,9). Shares the first 0x96 bytes with (2,35) and (2,36).
- Two positions of a movement, a direction and nine events.
- Two blocks point to another block of the same class.
- References in it: the push-block group (4,9), shadow (6,18), dialogue lists (6,53), sound lists (9,4), scene nodes (11,3), scene branches (11,9), particle effects (11,19), moving grounds (12,19), sounds (12,173), event links (12,141) in 20 of 32, push blocks (2,12) in 2 of 32.

**Inference**
- The three push-block classes are the same kind of object with different extras.

**Update 2026-12-29:** can be added in the editor, and the events have names: see [adding-blocks-and-bars.md](adding-blocks-and-bars.md).

**Unknown**
- What events 5 and 7 are. They are empty in all objects.
- Fields named `unk` in the layout, or named only by number.

Layout: `arthur-research/layouts/2_12.txt`
