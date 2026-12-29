# What is in Arthur's GAME.KWN

**Confirmed**
- 24 classes, among them sound manager (0,3), input (0,4), cinematic (1,4), sekensor (1,10) and music (1,20) services, 7 save slots (12,24), the game structure (12,25) and 312 game modules (12,26).
- The **game manager id is 22**: class (12,22), "Arthur et les Minimoys". The editor always writes 167 when saving (`KEnvironment.cpp:125`).
- **48 bytes follow the name table.** The editor never reads them, so a save would drop them. Their purpose is unknown.
- Four classes with a reader but no matching writer are present: (0,3), (1,4), (1,10) and (1,20). See [risk-saving-game-kwn.md](risk-saving-game-kwn.md).

**Conclusion:** "Save GAME file" would damage Arthur's `GAME.KWN`. Do not use it.

---
Basis: Arthur PC files read with `arthur-research/tools`, 2026-12-26. Labels are explained in [README.md](README.md).
