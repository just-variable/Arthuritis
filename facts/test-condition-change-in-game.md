# Third test: change when a trigger fires

**Confirmed in the game by the user, 2026-12-27: the voice line no longer plays.** Condition changes made in the editor work in the game. This also confirms that action 2701 starts a dialogue line.

**How the test was prepared:**
- Level 3, sector 1, trigger `S01_Step 132 - il me faut un ppe`, at the plate of the gate.
- Fires when the plate is released AND `S01_Compteur_ppe_dans_la_zone` (blocks in the area) is 0. It starts one dialogue line and does nothing else, so it cannot block the player.
- Change: 0 to 1. The line should then no longer play when the plate is released without a block nearby.
- **Confirmed:** saving changes the number and the last digit of its name, 2 bytes in `LVL003/LVL03.KWN`. Still there after loading.

**Not suitable for tests:** the cutscene triggers of the same gate. They take control away from the player (0C07), and the open and close triggers give it back (0C08). If one of those no longer fires, the player could be stuck. This is an inference from the actions.

## Editing conditions in the editor

Added 2026-12-27 in `EditorUI/IGTriggerEditor.cpp`:
- The comparison (equal, less than, ...) and fixed values (true or false, whole numbers, decimals) can be changed in the green boxes. The lowest bit of the comparison type is kept, its meaning is unknown.
- "In plain words" shows the real value, not the stored name. The name is updated together with the value.
- **Confirmed:** all 20,404 values in all levels belong to exactly one comparison, so a change never affects another trigger.
- **Still not possible:** choosing another event or property to listen to, removing one condition, and changing named constants (273 of type 3).
- All triggers of all 14 levels were drawn without a crash.
