# Class (4,94): Enemy group

Status: decoded by Claude, 2026-12-27

**Confirmed**
- RESULT: 10 of 10 objects pass. COMPLETE LAYOUT.
- The files name it "Ennemis". Found in levels 2, 3, 5, 6, 7, 8, 9, 10, 12, 13.
- One per level. Now fully decoded, the editor only knew the start.
- A list of 1 to 5 entries. Each points to a squad (4,95), a cage (2,28), a combat door (2,56), cameras and up to two sequence managers (2,99).
- 33 events, most of them empty, and a camera beacon.
- The lists of (4,100) zones and (11,9) branches have one entry per sector plus one.
- References in it: camera beacons (2,22), cages (2,28), (4,95), (4,99), (4,100), scene branches (11,9), (12,153), (12,187), (7,1) in 9 of 10, combat doors (2,56) in 8 of 10, sequence managers (2,99) in 8 of 10, (4,24) in 8 of 10, event links (12,141) in 7 of 10.

**Inference**
- The list items link the squads with the door and the cage of the same fight. To add a fight, an entry is needed here.

**Unknown**
- The 33 events and the number codes 5766 to 5770.
- Fields named `unk` in the layout, or named only by number.

Layout: `arthur-research/layouts/4_94.txt`
