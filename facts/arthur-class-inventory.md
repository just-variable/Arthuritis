# Which classes Arthur uses

**Confirmed**, from all 14 levels.

| Editor knowledge | Classes | Objects in levels | Bytes |
|---|---|---|---|
| Every field listed | 154 | 201,823 | 438.1 million |
| Known start, raw tail | 27 | 1,184 | 0.2 million |
| Not registered, all raw | 184 | 66,904 | 11.2 million |

- 85 registered classes never appear and can be ignored for Arthur.
- Every cinematic block class (category 8) in the files is registered.
- 200 classes still need decoding. The other 11 are 3 empty ones and 8 that only hold level data for objects in `GAME.KWN`.
- There are 1,092 classes in total, 324 of them logic classes (category 12).

Full list with counts, sizes and example names: `arthur-research/out/inventory.txt`. To-do list: `arthur-research/out/progress.txt`.

**Caution:** names marked "maybe" there come from other games that use the same number. Example: (2,28) is `CKHkAsterix` in XXL1, but in Arthur its objects are called "Cage séïde".

---
Basis: Arthur PC files read with `arthur-research/tools`, 2026-12-26. Labels are explained in [README.md](README.md).
