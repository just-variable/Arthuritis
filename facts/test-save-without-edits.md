# Test: saving levels without edits

The user opened and saved every level in editor v0.5. The results were compared with the clean files, object by object.

**Confirmed**
- 13 of 14 levels were saved again by the user. Level 0 was saved on 2026-12-27 with a test program that uses the editor's own code: same size, 192 single bytes differ, all in (13,15) and (13,23) as below.
- All saved files have the same size as the originals. All 96 sector files are identical.
- Each LVL file differs in 209 to 245 bytes, only in these places:

| Where | What changed |
|---|---|
| Text and billboard objects (13,23) and (13,15) | A stored RenderWare chunk size is 12 lower. The data itself is the same |
| Clone manager (13,3) | Stored chunk sizes are higher. The data itself is the same |
| Trigger service (1,18), level 13 only | Total of event comparisons is 293 instead of 294. The editor recounts it (`CoreClasses/CKService.cpp:903-919`) |

- No object id, reference or raw byte changed.

**Inference:** the differences are harmless. In the first case the original counts the 12-byte chunk header as well. The user's edited levels, which must contain the same differences, ran in the game.

**Not tested:** adding or deleting objects, and `GAME.KWN`.

Details: `arthur-research/out/save-comparison.txt`.

---
Basis: Arthur PC files read with `arthur-research/tools`, 2026-12-26. Labels are explained in [README.md](README.md).
