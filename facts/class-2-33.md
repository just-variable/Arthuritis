# Class (2,33): Obstacle the hero pushes (Pousser obstacle)

Status: decoded by Claude, 2026-12-27

**Confirmed**
- RESULT: 45 of 45 objects pass. COMPLETE LAYOUT.
- The files name it "s09_mec_Pousser_obstacle_4-2-4_fall", "s04_mec_Pousser obstacle", "s02_mec_Pousser obstacle 10x2". Found in levels 1, 2, 4, 5, 6, 7, 8, 13.
- Ten events, up to three moving grounds, animations, sounds and particle effects.
- References in it: camera shake (6,42), dialogue lists (6,53), animation lists (9,1), sound lists (9,4), scene nodes (11,3), spheres (11,14), (11,17), animated nodes (11,21), moving grounds (12,19), (12,51), (12,106), sounds (12,173), event links (12,141) in 44 of 45, particle effects (11,19) in 27 of 45.

**Inference**
- The path is not stored here as a path object. The numbers and the scene nodes describe the movement.

**Unknown**
- Fields named `unk` in the layout, or named only by number.

Layout: `arthur-research/layouts/2_33.txt`

## Found later, 2026-12-30

**Events (confirmed by the names in the triggers):** 1C moves to -X, 20 moves to +X, 24 moves to -Z, 2C moves to +Z, 38 has just fallen, 3C begins to fall, 40 heroes use it, 44 heroes no longer use it, 4C the leader no longer uses it, 54 it is blocked.

**Parts, the same in all 45:** the hook sits on an invisible animated model ("pushobstacle_virtual"), 2 or 3 moving grounds, a ball for touching, a place for the hero, one list of animations for each of the 3 heroes, sounds, an explosion effect and a camera shake. Two nodes hang outside of the model.

**Inference:** it moves in squares along X and Z. The bytes 107 to 10A and 120 to 124 are different in each place, so they probably say how far it can go. They have to be understood before one can be added.

**Not addable yet.** Next: read the game code for these bytes.
