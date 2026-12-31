# Class (2,99): Sequence manager

Status: decoded by Claude, 2026-12-27

**Confirmed**
- RESULT: 35 of 35 objects pass. COMPLETE LAYOUT.
- The files name it "s02_mec_Gestionnaire de séquences", "s00_mec_Gestionnaire de séquences", "s04_mec_Gestionnaire de séquences". Found in levels 2, 3, 5, 6, 7, 8, 9, 10, 12, 13.
- A default state followed by N sequences (9, 26, 29 or 31). Each has 4 main animations, extra animations and sounds.
- After the sequences: one or two phases with a node, a camera, 5 sounds and 5 events. One object has an event with 24 links.
- References in it: (7,1), animation lists (9,1), sound lists (9,4), animated nodes (11,21), particle settings (12,131), sounds (12,173), (12,279), event links (12,141) in 3 of 35.

**Inference**
- It is the brain of a scripted creature such as the centipede (2,92), which points to it. The sequences look like attack or move steps.

**Found later (2026-12-31):** in fights it is the button sequence that beats brutes and flying enemies. See [button-sequences.md](button-sequences.md).

**Unknown**
- The numbers in each sequence. Four bytes per sequence look like a leftover or a hash.
- Fields named `unk` in the layout, or named only by number.

Layout: `arthur-research/layouts/2_99.txt`
