# Class (2,24): Save point flower

Status: decoded by Claude, 2026-12-27

**Confirmed**
- RESULT: 30 of 30 objects pass. COMPLETE LAYOUT.
- The files name it "s04_mec_Point de sauvegarde ", "s06_mec_Point de sauvegarde ", "s01_mec_Point de sauvegarde ". Found in levels 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 13.
- Each points to its own (12,35) object, for example "N02_S??_Spwn_Save_point_le_marche", by UUID. All 30 are different.
- A component (6,12), sounds, a ground and one event.
- References in it: save point component (6,12), dialogue lists (6,53), animation lists (9,1), sound lists (9,4), scene nodes (11,3), ground marker nodes (11,8), animated nodes (11,21), moving grounds (12,19), (12,35), sounds (12,173), event links (12,141) in 1 of 30.

**Inference**
- A new save point needs its own (12,35) object in GAME.KWN, because that object stores where the game continues.

**Unknown**
- The last number (1 to 3).
- Fields named `unk` in the layout, or named only by number.

Layout: `arthur-research/layouts/2_24.txt`
