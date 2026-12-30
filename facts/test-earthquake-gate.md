# Experiment: the earthquake gate (new actions in a rule)

**Confirmed in the game by the user, 2026-12-29: everything worked.** New actions in a rule work, and so do these three commands. The three names no longer say "(probably)".

- Level 3, rule `S01_Fermeture_grille` ("Gate closing"): it waits for the plate to be released. Its three actions stay, three new ones are added.

| For | Command | Value |
|---|---|---|
| Main camera (`Service Caméra`) | 0603 Shake camera | 4, as in "Moustik E - Quake" in the same sector |
| `Flash explosion` | 1B00 Flash the screen | nothing |
| Game manager (`Arthur et les Minimoys`) | 2690 Show message number | 3047 "Skill unlocked", 1294 "Extra time!" |

- **Expected:** stepping off the plate closes the gate, shakes the camera, flashes the screen and shows the text.
- **Checked on a copy:** only `LVL03.KWN` changes (39 bytes longer), and all six actions are there after loading again.
- **Tests:** new actions in the game for the first time, and three command names that come from the game code.
- **Unknown:** whether it works every time, see [the lesson](tutorial-hooks-triggers-events.md).
- To undo: load level 3 and save without changes.
