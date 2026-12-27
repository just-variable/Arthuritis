# Classes not registered for Arthur

**Confirmed.** These are commented out in `ClassRegister.cpp`, so any instance loads as raw bytes:

| Class | Line |
|---|---|
| `CKGroupRoot` | 1231 |
| `GameOG::CKHkA3Enemy` | 1197 |
| `GameOG::CKEnemySectorCpnt` | 1274 |
| `CKCameraClassicTrack` | 1278 |
| `CKProjectileTypeBallisticPFX` | 1374 |
| `CKProjectileTypeTargetLock` | 1381 |
| `CKFlashPlaySoundEvent` | 1391 |
| `CKCameraQuakeDatas` | 1395 |
| `CKCameraFogDatas` | 1396 |

The Olympic versions of `CKHkPressionStone`, `CKHkDoor`, `CKHkCrumblyZone` and `CKHkBasicBonus` are also commented out (1194, 1212, 1213, 1216). Another version of each is registered instead.

Also absent from the list: `CKSrvEvent`, `CKSrvMarker`, `CKSrvDetector`, `CKGraphic`, `CKInput` and all effect-data classes.

**Unknown:** which of these appear in Arthur's PC files.

**How to find out:** load a level, then open Misc, "Unknown classes". It lists every unregistered class id met so far (`EditorUI/IGMisc.cpp:459-463`). It does not list classes with only a raw tail.

---
Basis: reading the source at commit `d606cfc`. Not tested on Arthur game files. Labels are explained in [README.md](README.md).
