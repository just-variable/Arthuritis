# Copy protection: not a blocker for Arthur

**Confirmed for XXL1 and XXL2 on PC** (`GamePatcher.cpp`)
- For every level except 0, the readable level header is found inside the game program. The patcher calls it the "unencrypted header" and skips the copy in the LVL file.
- Some object fields are also read from the game program. The source marks them "DRM", for example `CKHkDoor` (`GameClasses/CKGameX2.cpp:36`) and enemy counts (`CoreClasses/CKGroup.h:93`).
- The patching wizard restores this data first. The editor cannot read unpatched levels.

**Confirmed for Arthur:** the loader has no patching step or special case for this.

**Mostly settled, 2026-12-26:** all 14 levels open in editor v0.5, whose safety checks are active. The LVL headers are therefore readable, and the known classes have the sizes the source expects (**inference** from the user's report). Arthur is not protected the way XXL1 and XXL2 are.

**Still possible:** values that were replaced without changing the size. Nothing suggests this so far.

---
Basis: source at commit `d606cfc` and checks of this PC. Labels are explained in [README.md](README.md).
