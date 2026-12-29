# Beacons

Beacons are 3D points that place bonuses, crates and similar objects.

**Confirmed**
- Layout: `CoreClasses/CKLogic.cpp:251-330`. Sector, kluster and handler indices are 16-bit for Arthur, and 8-bit before.
- Each beacon has three u16 position values and one u16 parameter.
- Service data and tools: `CoreClasses/CKService.cpp:156-530`.
- Automatic grouping is limited to XXL1 (`EditorUI/IGBeaconEditor.h:9`). For Arthur, every added or duplicated beacon gets a new kluster. Moving only updates its bounds. Empty klusters are not removed.
- Bonus names show as "?" for Arthur (`EditorUI/IGBeaconEditor.cpp:26-34`).

**Addresses and counts:** see [rules-adding-removing-objects.md](rules-adding-removing-objects.md), section 3.

**Known beacon types** (`resources/Beacons_Arthur.json`)

| Id | Name |
|---|---|
| 5 | Simple |
| 39 | Marker (can be rotated) |
| 45 | Egg |
| 46 | Burried Surprise |
| 61 | Eggbag |

Added 2026-12-27. **Confirmed:** each kind belongs to one group, and the French name of that group is the source. All 23 kinds in the game are listed now. The English names are translations.

| Id | Name in the editor | Name in the game files | Beacons |
|---|---|---|---|
| 38 | Enemy | Ennemis | 182 |
| 44 | Mul-mul | Cage Mul-Mul | 453 |
| 47 | Corvette obstacle 1 | Obstacle corvette type 1 | 184 |
| 48 | Corvette obstacle 2 | Obstacle corvette type 2 | 186 |
| 49 | Corvette obstacle 3 | Obstacle corvette type 3 | 188 |
| 50 | Corvette pylon | Obstacle corvette pilone | 12 |
| 51 | Corvette obstacle, big 1 | Obstacle corvette Gros 1 | 19 |
| 52 | Corvette obstacle, big 2 | Obstacle corvette Gros 2 | 10 |
| 53 | Corvette obstacle, very big | Obstacle corvette TRES Gros | 5 |
| 54 | Corvette obstacle, falling | Obstacle corvette qui tombe type 1 | 32 |
| 55 | Corvette bonus, spring | Bonus corvette Ressort | 16 |
| 56 | Breakable object 1 | Zone friable spawnable - type 1 | 378 |
| 57 | Breakable object 2 | Zone friable spawnable - type 2 | 305 |
| 58 | Breakable object 3 | Zone friable spawnable - type 3 | 232 |
| 59 | Breakable object 4 | Zone friable spawnable - type 4 | 190 |
| 60 | Breakable object 5 | Zone friable spawnable - type 5 | 11 |
| 62 | Corvette obstacle, does not stop 1 | Obstacle non stoppant pour corvette 1 | 396 |
| 63 | Corvette obstacle, does not stop 2 | Obstacle non stoppant pour corvette 2 | 503 |

47 to 55, 62 and 63 are only in level 14.

---
Basis: reading the source at commit `d606cfc`. Not tested on Arthur game files. Labels are explained in [README.md](README.md).
