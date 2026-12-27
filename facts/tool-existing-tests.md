# Existing save tests

**Confirmed**
- `Test_LevelSizeCheck` (`tests.cpp:94-146`) loads level 1, saves it, and counts differing bytes.
- It compares `LVL01` only, not the sector files.
- Its Arthur entry is a **PSP** copy, not PC, and all paths are from the author's machine.

The source shows no round-trip test of Arthur's PC files.

---
Basis: reading the source at commit `d606cfc`. Not tested on Arthur game files. Labels are explained in [README.md](README.md).
