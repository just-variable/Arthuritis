# Risk: old ids inside raw bytes

**Confirmed mechanism.** Saving gives every object a new id based on its position (`KEnvironment.cpp:655-704`). Ids inside raw bytes are not updated. This affects:
- unregistered classes (`CKUnknown`)
- raw tails (`CKPartlyUnknown`), such as many hooks and the enemy group
- the end of particle geometry

**Effect:** adding, removing or moving objects can make those ids point at the wrong object, with no warning. The reference count does not protect them, because raw ids are not counted.

**Lower risk:** changing values without changing which objects exist or their order.

**Confirmed:** many raw classes in Arthur contain ids, including almost every hook and group. See `arthur-research/out/progress.txt`. The percentages there are a search for id-like values, so single hits can be chance.

**Confirmed:** saving without edits changes no ids. See [test-save-without-edits.md](test-save-without-edits.md).

---
Basis: reading the source at commit `d606cfc`. Not tested on Arthur game files. Labels are explained in [README.md](README.md).
