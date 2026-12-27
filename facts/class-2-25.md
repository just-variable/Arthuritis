# Class (2,25): Enemy: Seide soldier

Status: decoded by Claude, 2026-12-27

**Confirmed**
- RESULT: 114 of 114 objects pass. COMPLETE LAYOUT.
- The files name it "S00_vie_Séïde gringalet", "S00_vie_Séïde volant", "S00_vie_Séïde brutasse". Found in levels 2, 3, 5, 6, 7, 8, 9, 10, 12, 13.
- Three kinds, stored as a number: 0 = gringalet (91), 1 = volant, flying (17), 2 = brutasse, brute (6).
- One look slot per sector plus one, see (6,14). The slot number tells which sector file the look belongs to.
- Position and a second position close to it, then a direction. Shapes for hits, particle effects, a trail and a shadow.
- The number of offsets at the end equals the number of short codes in the middle (9, or 13 for the brute).
- References in it: looks (6,14), shadow (6,18), scene nodes (11,3), scene branches (11,9), spheres (11,14), dynamic spheres (11,15), particle effects (11,19), cylinder shapes (11,24), trail effects (11,27).
- The editor's guess `GameX1::CKHkHero` is wrong for Arthur.

**Inference**
- The enemies are a pool: many have position 0. The fight zones place them.
- The codes are probably animation or state numbers for particle slots.

**Unknown**
- The code lists, and many zeros. The list lengths depend on the enemy kind, seen only for these three kinds.
- Fields named `unk` in the layout, or named only by number.

Layout: `arthur-research/layouts/2_25.txt`
