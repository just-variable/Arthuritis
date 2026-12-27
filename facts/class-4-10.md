# Class (4,10): Group of the Mul-Mul cages

Status: decoded by Claude, 2026-12-27

**Confirmed**
- RESULT: 10 of 10 objects pass. COMPLETE LAYOUT.
- The files name it "Cage Mul-Mul". Found in levels 2, 3, 4, 5, 6, 7, 8, 9, 10, 13.
- One per level. Holds the Mul-Mul zones (2,51) and pools of clones, animated clones, spheres, cage stacks (2,43) and cages (2,46).
- The first entry of every pool is stored once more in front of its list. An empty pool has a null there.
- The zone list holds every zone of the level (checked in all 10). The pools of clones, spheres and cages always have the same length.
- References in it: camera beacons (2,22), cage stacks (2,43), Mul-Mul cages (2,46), Mul-Mul zones (2,51), dialogue lists (6,53), animation lists (9,1), sound lists (9,4), scene branches (11,9), clones (11,12), spheres (11,14), particle effects (11,19), cloned animated nodes (11,22), projectile or effect types (12,120), event links (12,141) in 1 of 10.

**Inference**
- Adding a zone means adding it to this list. Adding cages means adding to several pools at once.

**Unknown**
- The settings.
- Fields named `unk` in the layout, or named only by number.

Layout: `arthur-research/layouts/4_10.txt`
