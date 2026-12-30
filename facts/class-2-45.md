# Class (2,45): Drawer bridge (Pont tiroir)

Status: decoded by Claude, 2026-12-27

**Confirmed**
- RESULT: 21 of 21 objects pass. COMPLETE LAYOUT.
- The files name it "s05_mec_Pont_tiroir_A", "s05_mec_Pont tiroir", "s02_mec_Pont tiroir". Found in levels 2, 3, 4, 5, 6, 7, 8, 9, 10, 13.
- A list of 2 to 5 drawers, each with two grounds and a node, then a second list of parts, three events and up to 4 walls.
- References in it: sound lists (9,4), scene nodes (11,3), (12,18), moving grounds (12,19), walls (12,2) in 20 of 21, event links (12,141) in 4 of 21.

- From the game code (2026-12-30): command 0996 opens it, 0997 closes it. Event 1 is "is open", event 3 "is closed".
- The (12,18) is a wall that is only there while the bridge is closed. The four (12,2) are ways on the walking maps, not walls as thought before. They can be empty, as in level 3.

**Inference**
- One of the two single bytes after the events probably means "open at the start".

**Unknown**
- The five numbers, and event 2.
- Fields named `unk` in the layout, or named only by number.

How new ones are made: [adding-lifts-and-bridges.md](adding-lifts-and-bridges.md)

Layout: `arthur-research/layouts/2_45.txt`
