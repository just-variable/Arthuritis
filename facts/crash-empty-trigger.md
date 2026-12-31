# Crash: a trigger without a condition

Found on 2026-12-30 in the test level.

**The game crashes while loading or starting a level if a trigger has nothing under WHEN.** Confirmed in the game code: at 0x4B415C it uses the condition of every trigger without checking that there is one. The crash report of Windows showed exactly this place (offset 0x000B415C).

- None of the 5,637 triggers in the 12 playable levels is without a condition.
- The user wanted to delete a trigger, found no way, and cleared all its lines with the x. The editor allowed to take away the last line under WHEN. The two triggers of the user (one flagstone that opens and closes a gate) were right.

**Confirmed in the game (2026-12-30):** after removing the empty trigger the level starts again.

**Fixed in the editor:**
- The last line under WHEN cannot be removed.
- Saving asks first if there is such a trigger, and says its name.
- Added triggers are recognised because their name has no group in it, " (/...". All triggers of the game have that. Before, a trigger with a changed name had no Remove button.

**To find such a crash:** Windows event log, "Application", number 1000, "Fault offset" + 0x400000 is the place in the game code.
