# Beacons

Beacons are 3D points that place bonuses, crates and similar objects.

**Confirmed**
- Layout: `CoreClasses/CKLogic.cpp:251-330`. Sector, kluster and handler indices are 16-bit for Arthur, and 8-bit before.
- Each beacon has three u16 position values and one u16 parameter.
- Service data and tools: `CoreClasses/CKService.cpp:156-530`.
- Automatic grouping is limited to XXL1 (`EditorUI/IGBeaconEditor.h:9`). For Arthur, every added or duplicated beacon gets a new kluster. Moving only updates its bounds. Empty klusters are not removed.
- Bonus names show as "?" for Arthur (`EditorUI/IGBeaconEditor.cpp:26-34`).

**Known beacon types** (`resources/Beacons_Arthur.json`)

| Id | Name |
|---|---|
| 5 | Simple |
| 39 | Marker (can be rotated) |
| 45 | Egg |
| 46 | Burried Surprise |
| 61 | Eggbag |

---
Basis: reading the source at commit `d606cfc`. Not tested on Arthur game files. Labels are explained in [README.md](README.md).
