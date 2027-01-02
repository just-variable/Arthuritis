# Crash: the game stops when a level is closed

Reported by the user on 2027-01-01, found the same day in the crash records of Windows and the test level. **Confirmed by the user on 2027-01-02: leaving the repaired level works.**

## The cause

**A camera without an area.** The level had a leftover of a locked gate that was removed earlier: its key model, and the camera for this key. The camera was emptied, but the key still held it, so it was saved too.

- While playing nothing uses this camera, so nobody notices it.
- When the level is closed, the game goes through all cameras and releases their area without checking that there is one: 0x47658B, type (2,22).
- All 264 cameras of the original levels have an area.

**It was not the new sector.** The copy of the test level from 2026-12-31, 17:41 still has 10 sectors and already has the leftover. The first crash at this place was at 15:59 that day. The sector feature just came at about the same time.

**How the key was left behind is not known.** Adding and removing gates and fights with the version of now leaves nothing, also after saving and opening again, with 1 to 3 padlocks.

## Fixed in the editor

- **When a level is opened**, such cameras are removed, together with the model that still holds them if nothing uses it. The level has to be saved once after that.
- **Removing a gate or a cage** does the same check at the end, so it cannot leave such a camera any more.

In the test level it removes exactly this: one camera and one key model with its anchor and texture settings. Everything else stays.

## How to find such a crash

- Windows keeps a dump of each crash in `%LOCALAPPDATA%\CrashDumps`. At 0x47658B the register `ebp` is the number of cameras that are still to do. So it tells which camera it is: 7 left of 15 was `new_gate_camera_02`.
- The list of the level is in the same order.

## Also seen: the editor itself stopped four times

2026-12-31 at 16:43 (twice) and 17:49, 2027-01-01 at 14:33. Always while drawing the models of the first shown sector, with a broken link to a model. The cause is **not known yet**, see [what is known](editor-crash-when-clicking-scenery.md).

**Code:** `repairCameras` in `arthuritis/app/AddThings.cpp`, called in `MapWindow.cpp`.
