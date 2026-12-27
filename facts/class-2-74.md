# Class (2,74): Leg of the praying mantis

Status: decoded by Claude, 2026-12-27

**Confirmed**
- RESULT: 6 of 6 objects pass. COMPLETE LAYOUT.
- The files name it "Patte mante". Three in level 7 and three in level 8.
- A u8 that is 0 (level 7) or 1 (level 8). With 1 there is one extra animation dictionary (9,1) near the start and one extra animated node (11,21) at the end.
- Also an explosion (12,106), a camera shake (6,42), (12,131), a vibration (12,51), three events, a sphere (11,14) and a sound (12,173).

**Inference**
- The u8 is a count. It could also be a flag, because only 0 and 1 occur.
- The leg hits the ground, which causes the shake and vibration.

**Unknown**
- The `unk` numbers. They are the same in all 6 objects.
- Which of the two animation dictionaries is the extra one.

Layout: `arthur-research/layouts/2_74.txt`
