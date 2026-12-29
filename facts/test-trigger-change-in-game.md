# Second test: change a trigger and see it in the game

**Confirmed in the game by the user, 2026-12-27: the gate stayed open.** Trigger changes made in the editor work in the game.

**How the test was prepared:**
- Level 3, sector 1: the gate `s01_mec_Porte` belongs to the pressure plate `s01_mec_Dalle_pression_Grille`.
- Trigger `S01_Ouverture_grille` sends 0996 to the gate when the plate is pressed. `S01_Fermeture_grille` sends 0997 when it is released. No other trigger sends anything to this gate.
- Change: in `S01_Fermeture_grille`, first action, 0997 to 0996. The gate should then stay open when the plate is released.
- **Confirmed:** the change works with mouse clicks in the Triggers window. Saving changes exactly 1 byte, in `LVL003/LVL03.KWN`, and it is still there after loading.
- So 0997 is what closes this gate, see [arthur-trigger-actions.md](arthur-trigger-actions.md).
- Open: a short scene of the closing gate (`S01_grille_fermeture`) is started by a separate trigger and may still play. Not reported.
- To undo: load level 3 in the editor and save without changes. This also removes the changed plate sound.
