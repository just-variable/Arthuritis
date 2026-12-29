# Classes registered for Arthur

**Confirmed.** `registerClassesForArthur`, `ClassRegister.cpp:1117-1417`. It mixes core classes with XXL2 (`GameX2`) and Olympic Games (`GameOG`) classes.

| Kind | Lines |
|---|---|
| Managers and services | 1119-1136 |
| Hooks | 1138-1229 |
| Groups | 1232-1254 |
| Components | 1256-1272 |
| Cameras | 1276-1286 |
| Cinematic blocs | 1288-1308 |
| Dictionaries | 1310-1313 |
| Geometries | 1315-1317 |
| Scene nodes | 1319-1345 |
| Logic | 1347-1402 |
| Arthur save state, `CKArGameState` | 1404 |
| Graphics | 1406-1416 |

**Services present:** Life, Collision, Camera, Cinematic, PathFinding, Avoidance, Sekensor, Beacon, Shadow, Projectiles, Fx, Counter, Trigger, Detect, Music.

Registration means the editor has a layout to try. It does not prove that Arthur uses the class, or that the layout is right.

---
Basis: reading the source at commit `d606cfc`. Not tested on Arthur game files. Labels are explained in [README.md](README.md).
