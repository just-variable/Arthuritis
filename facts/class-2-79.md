# Class (2,79): Debris obstacle that breaks in stages

Status: decoded by Claude, 2026-12-27

**Confirmed**
- RESULT: 8 of 8 objects pass. COMPLETE LAYOUT.
- The files name it "s08_mec_Obstacle Debris milieu", "s08_mec_Obstacle Debris haut", "s02_mec_Obstacle-Débris Totem". Found in levels 2, 5.
- A list of 3 to 5 stages. Each has a node, a ground, a sphere and a position.
- A final position exists only if the last flag is 0.
- References in it: scene nodes (11,3), spheres (11,14), particle effects (11,19), moving grounds (12,19), (12,106), (12,18) in 4 of 8.

**Inference**
- Each hit removes one stage until the way is free.

**Unknown**
- The settings.
- Fields named `unk` in the layout, or named only by number.

Layout: `arthur-research/layouts/2_79.txt`
