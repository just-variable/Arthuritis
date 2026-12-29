# Risk: saving GAME.KWN

**Checked: do not use "Save GAME file" for Arthur.** See [arthur-game-kwn-contents.md](arthur-game-kwn-contents.md).

**Confirmed.** These classes have a special global reader but no matching global writer: `CKSoundManager`, `CKSrvCinematic`, `CKSrvSekensor`, `CKSrvMusic`, `CKAsterixGameManager`, `CAnimationManager`. The default writer uses the level layout instead (`KObject.h:35-36`), which would damage the file.

**Correct for both reading and writing:** `CLocManager`, `CManager2d`, `CKGameStructure` and others with both functions.

**Confirmed:** Arthur's `GAME.KWN` contains four of them: the sound manager and the cinematic, sekensor and music services.

---
Basis: reading the source at commit `d606cfc`. Not tested on Arthur game files. Labels are explained in [README.md](README.md).
