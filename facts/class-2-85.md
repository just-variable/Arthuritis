# Class (2,85): Crumbling platform

Status: decoded by Claude, 2026-12-27

**Confirmed**
- RESULT: 324 of 324 objects pass. COMPLETE LAYOUT.
- The files name it `CKHkArSpCrumblyZone`. Only in levels 2, 3, 5, 6, 7, 9, 10.
- After the fields every hook has: type number, group (4,20), two models (11,12), a box (11,18), a sound list (9,4), a moving ground (12,19).
- The type number (0 to 4) always matches the group, named "Zone friable spawnable - type 1" to "type 5".
- The first model is the whole platform, the second the broken one. In 318 of 324 objects the names end in "intact" and "stump", in the other 6 in "big" and "stump".

**Known since 2026-12-29:** the models are brambles, small (3 m), large (6 m) and huge. They are placed by [markers](adding-ledges-and-markers.md).

**Inference**
- The box is where the player is detected.

**Unknown**
- Fields named `unk` in the layout.

Layout: `arthur-research/layouts/2_85.txt`
