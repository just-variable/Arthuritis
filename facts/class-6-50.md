# Class (6,50): Particle sequence

Status: decoded by Claude, 2026-12-27

**Confirmed**
- RESULT: 87 of 87 objects pass. COMPLETE LAYOUT.
- It has no name in the files. Found in levels 2, 3, 4, 5, 6, 7, 8, 9, 10, 12, 13.
- Same structure as in the editor source (`CKParticlesSequencerCpnt`). Used by the particle sequencer hook (2,251).
- The frame field that the editor calls "colorPerhaps" is 0 or -0.0 in all objects, so it is a normal number, not a colour.
- References in it: particle effects (11,19) in 85 of 87.

**Inference**
- The editor name is right.

**Unknown**
- The leftover values inside the matrices (old memory).
- Fields named `unk` in the layout, or named only by number.

Layout: `arthur-research/layouts/6_50.txt`
