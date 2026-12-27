# First test: change a sound and hear it in the game

**Confirmed in the game, 2026-12-27:** the user changed the sound of a pressure plate in the editor, saved, and heard the new sound in the game. This is the first mod made with our version of the editor. It shows that the game accepts files saved by it, and that the sound link we decoded is the right one.
- Saved in level 1: `s02_mec_Dalle pression` now plays `int_inga_timer_warning.wav`, a menu sound, instead of `mec_activation_my.wav`. This sound is the only real change in the level; the rest are the known harmless differences in clones, menu pictures and texts.
- Saved in level 3: the same new sound for `s01_mec_Dalle_pression_Grille`, again the only real change.
- **Unknown:** in which of the two levels it was heard.

**How the test was prepared:**
- Level 1 (training), first pressure plate: hook `s02_mec_Dalle pression`, under Groupe Root > Mécanismes (108th in the list). Its sound list (`ckhpsUnk9`) has one slot, `mec_activation_my.wav`, and no other hook uses it.
- Change: slot 0 to `mec_crumblyzone_boardintact_explode.wav`, a sound of sector 0 of the same level.
- **Confirmed:** saving changes only the link to the sound file, in `LVL001/STR01_01.KWN`. `LVL01.KWN` is the same as in an unchanged save. The new sound is still there after loading.
- To hear it, start `Arthuritis\Arthur.exe`. The Test button starts the unchanged game.
- To undo: load level 1 in the editor and save without changes, because the editor always loads the clean files.
