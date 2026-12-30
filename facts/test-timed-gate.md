# Experiment: the timed gate (a chain over three rules)

**Confirmed in the game by the user, 2026-12-29**, with their own improvement. Level 3, sector 1.

**Goal:** the gate stays open for 10 seconds after the plate is released, and then closes with a shake.

| Rule or timer | Change |
|---|---|
| `S01_Fermeture_grille` (Gate closing) | first action: 0997 to the door becomes 2107 "start timer from beginning" to the timer. New: 2690 with 1294 "Extra time!" to the game manager |
| `S01_Arret Music Ouverture de la porte` (waits for the end of the timer) | new: 0997 "close door" to `s01_mec_Porte`, and 0603 with 4 to the main camera |
| `S01_Lancement Timer d'arret de la music Ouverture Porte` (waits for the closing door) | 2107 becomes 210A "stop timer and reset to beginning" |
| Timer `S01_Timer_Arret de la music de progression  ouverture porte` | time 4 to 10 |

- **Why the third rule:** in the original, the closing door starts this timer, to stop the music later. Without the change, the end of the timer would close the door again, and that could go in circles.
- The scene of the closing gate still plays when the plate is released, about 2 to 3 seconds. It is needed, because the same rule marks the gate as "not finished", so that it can be opened again.
- **Weakness, solved by the user:** stepping on the plate again during the countdown did not stop it. With a new action "stop timer and reset" when the plate is pressed, the countdown is cancelled until the hero steps off again. The user did not say which rule holds it.
- **So this is confirmed too:** chains over several rules work, the commands 2107 and 210A work on timers, and the plate can be used several times in a row.
- **Checked on a copy:** all changes are there after saving and loading.
- To undo: load level 3 and save without changes.
