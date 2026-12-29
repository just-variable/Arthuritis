# Event links and names

**Confirmed**
- `EventNodeX2` is a list of references to `CKComparedData` objects (`Events.cpp:53-65`).
- `MarkerIndex` has a second integer in Arthur and later (`Events.cpp:39-51`).
- Arthur loads these name files (`resources/Encyclopedia.json`): `Properties_Common.json`, `Events_XXL2Plus.json`, `Beacons_Arthur.json`.
- In the original editor there is no events file for Arthur. This fork adds `Events_Arthur.json`, with names for 70% of all trigger actions and some values.
- The Misc window has "Reload Encyclopedia" (`EditorUI/IGMisc.cpp:437-438`).

**Timer events known for XXL2 and later** (`CKTimeCounter`, class 12, 135)

| Event | Meaning |
|---|---|
| 2103 | Reset loop count to 0 |
| 2104 | Reset all |
| 2105 | Start from current time |
| 2106 | Start from loop start |
| 2107 | Start from beginning |
| 2108 | Stop |
| 2109 | Stop and reset to loop start |
| 210A | Stop and reset to beginning |
| 210B | Add seconds (float) |
| 210C | Subtract seconds (float) |

Event ids are hexadecimal. More are in `resources/Events_XXL2Plus.json`. **Unknown:** whether they all match Arthur.

---
Basis: reading the source at commit `d606cfc`. Not tested on Arthur game files. Labels are explained in [README.md](README.md).
