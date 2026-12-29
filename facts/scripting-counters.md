# Counters and timers

**Confirmed**
- `CKSrvCounter` lists integer counters and time counters (`CoreClasses/CKService.cpp:1229-1247`).
- The Counters window can add and edit both kinds, but not delete them (`EditorUI/IGCounterEditor.cpp`).
- Class ids: time counter (12, 135), integer counter (12, 136).

---
Basis: reading the source at commit `d606cfc`. Not tested on Arthur game files. Labels are explained in [README.md](README.md).
