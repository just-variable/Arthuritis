# Class (6,21): Settings of the surprise slugs

Status: decoded by Claude, 2026-12-27

**Confirmed**
- RESULT: 63 of 63 objects pass. COMPLETE LAYOUT.
- Seven named sets, repeated in 9 levels: Escargot_enfoui (buried) facile, moyen, difficile, reward, mortel, and Escargot_dehors (outside) moyen, difficile. The values are the same in every level.
- Used by the slug group (4,16). See [class-2-67.md](class-2-67.md).
- The first u8 is 1 for buried and 0 for outside.
- From easy to hard (buried): the float at 0x01 falls (0.66, 0.33, 0.1), the float at 0x05 falls (12, 9, 6), the two u8 rise (1/3, 4/6, 12/12) and the float at 0x0F rises (0.03, 0.1, 0.15). It is 1 for "mortel".

**Inference**
- These are the difficulty settings. The two u8 may be a smallest and largest amount, 0x01 a chance or speed and 0x0F the damage.

**Unknown**
- The exact meaning of each number.

Layout: `arthur-research/layouts/6_21.txt`
