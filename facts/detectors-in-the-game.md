# Detectors: zones that notice heroes (12,160)

Counted in the 12 levels, 2026-12-30: 1,299 detectors, all built the same way.

- **Parts:** the detector (12,160), its shape (12,158), a link to who it notices (12,161). It is in the list of its sector (12,157); the first list is for all sectors. `dbSectorIndex` is the number of that list.
- **Shapes:** box 895, rectangle standing upright 338, ball 66 (mostly 4 to 8 m).
- **Events:** the game calls them "Entrée" (`deOnEnter`, 927 use it), "Sortie" (`deOnExit`, 145) and "Présence" (`deOnPresence`, 36).
- **State** 0/100 "Présence": somebody is in it. Good for conditions.
- **Commands:** 1100 switches it on, 1101 off.
- **Flags:** 71 in 1,188 of them, 41 in 86, 471 in 17, 77 in 7.
- **Who (confirmed from the links):** each level has a few objects (12,161), and all detectors share them:
  - the hero that is played: one link to the node "Movable accroché au Leader"
  - one certain hero, or all three heroes in one object (not in level 1)
  - one certain push block, for puzzles
  - nobody

**To add one:** copy no model. Make the detector, its shape, put it in the list of the last sector, flags 71, and use the (12,161) that the level already has.

## In the editor

- Add window, "Zones": box or ball. In Details: who is noticed, and the size. Move it with the arrows. The Delete key removes it, with its triggers.
- Zones of the game can be clicked too, but only new ones can be changed in Details or removed.
- Checked: added, saved, opened again and removed with nothing left. Not tried in the game yet.
