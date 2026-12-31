# Class (2,3): Light ray

Status: decoded by Claude, 2026-12-27

**Confirmed**
- RESULT: 31 of 31 objects pass. COMPLETE LAYOUT.
- The files name it "Rayon de lumière". The editor's name CKHkLightRay fits.
- Starts with the same block as (2,4) and (2,5): a u8, four floats, the shared component (6,7), two sounds (12,173), a link to another light object, and two events.
- The link points back to the mirror the ray belongs to: a fixed mirror (2,5) in 18 rays, a turning mirror (2,8) in 7. It is null in 6. All 18 rays used by fixed mirrors point back to that same mirror.
- No ray has events.

**Inference**
- The third float (always 150) is the maximum length of the ray.

**Unknown**
- The u8 at 0x18. It is 1, or 13 in four rays that have no mirror.
- The two u8 at the end.

Layout: `arthur-research/layouts/2_3.txt`

**Since 2026-12-30:** what it does in the game is in [light-puzzles-how.md](light-puzzles-how.md).
