# Lesson: hooks, triggers and events, with a first mod

Written 2026-12-28 for learning by doing.

- **Hook:** a thing with behaviour (door, plate, enemy). It does its job on its own and announces what happens to it.
- **Event:** such an announcement, for example "Deactivation" when a plate is released.
- **Trigger:** a rule. WHEN certain events or values are true, DO send commands.
- **Action:** one command in the DO part, for example 0996 "Open door", sent to a hook, group, cutscene, dialogue or music.

## How the gate at the start of level 3 works (Confirmed in the level data)

1. The hero steps on the plate `s01_mec_Dalle_pression_Grille`. It announces "Activation".
2. `S01_Lancement_cine_grille_ouverture` starts the scene `S01_grille_ouverture` and takes control from the player (0C07). It only does this if the mission value "Est fini" (is finished) of `N03_M02_Mod_S01_La_grille` is false.
3. `S01_Ouverture_grille` waits for the event `Déclenchement d'événement_000`, not for the plate. The scene `S01_grille_ouverture` sends it. (Confirmed in the level data: the scene holds this event.)
4. That trigger sends 0996 to `s01_mec_Porte`, stops the closing scene (0501) and gives control back (0C08).
5. Stepping off announces "Désactivation". `S01_Fermeture_grille` waits for it directly and sends 0997. The closing scene starts through its own trigger.

## Mod: the upside-down gate

- `S01_Fermeture_grille`, first action: 0997 to 0996.
- `S01_Ouverture_grille`, first action: 0996 to 0997.
- **Expected:** nothing opens while standing on the plate, the gate opens when stepping off.
- **Checked:** compared with an unchanged save, exactly 2 bytes differ, in `LVL003/LVL03.KWN`.
- **First half confirmed in the game by the user (2026-12-28, made with Arthuritis):** with 0996 in `S01_Fermeture_grille` the gate stays open after stepping off.
- **Second half confirmed in the game by the user (2026-12-28):** with 0997 in `S01_Ouverture_grille` as well, the reversed gate works. Whether it closes every time was not said.
- **Easy to misunderstand:** rules do not belong to the plate or the door. Each one stands alone, waits for a signal and sends commands. The closing rule waits for the plate, the opening rule waits for the scene.
- **Open question:** the opening scene only starts while the mission `N03_M02_Mod_S01_La_grille` is not finished, the closing scene only when it is. If the mission does not change back, the plate may close the gate only once.
- The user did not find the second rule: in the map of the plate it was hidden behind the + left of the door.
- To undo: load level 3 and save without changes.
