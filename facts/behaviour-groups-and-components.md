# Groups and components

**Confirmed**
- A group links to the next group, its parent, first child group, first child hook, life and bundle (`CoreClasses/CKGroup.cpp:10-36`). Arthur uses the XXL2 order.
- `CKGroup::addHook` shows how a hook joins a group and its bundle's active or inactive list (`CoreClasses/CKGroup.cpp:38-56`).
- `CKGrpBonusPool` has an extra byte in Arthur (lines 109-110).
- Component layouts with Arthur branches: `CKBonusCpnt`, `CKRollingBarrelCpnt`, `CKParticlesSequencerCpnt` (`GameClasses/CKGameX2.cpp:1833-1979`).
- There is no dedicated window. Use the Object inspector.

---
Basis: reading the source at commit `d606cfc`. Not tested on Arthur game files. Labels are explained in [README.md](README.md).
