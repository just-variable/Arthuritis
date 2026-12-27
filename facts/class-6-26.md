# Class (6,26): Optional set of three numbers

Status: decoded by Claude, 2026-12-27

**Confirmed**
- RESULT: 282 of 282 objects pass. COMPLETE LAYOUT.
- A u8, a u32 count, that many items of three u32 and a float, and a u8. The count is only 0 or 1 and always equals the first u8.
- Used by the enemy component (6,36), (4,20) and (2,56).
- The file names give no hint.

**Inference**
- Because only 0 and 1 occur, the count could also be a flag with a different size. The total size is right either way.

**Unknown**
- All values: 0 to 80, 2 to 80, 2 to 10, and a float from 0 to 0.15.

Layout: `arthur-research/layouts/6_26.txt`
