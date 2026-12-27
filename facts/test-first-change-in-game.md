# First test: change a sound and hear it in the game

**Prepared 2026-12-27, result in the game still unknown.**
- Level 1 (training), first pressure plate: hook `s02_mec_Dalle pression`, under Groupe Root > Mécanismes (108th in the list). Its sound list (`ckhpsUnk9`) has one slot, `mec_activation_my.wav`, and no other hook uses it.
- Change: slot 0 to `mec_crumblyzone_boardintact_explode.wav`, a sound of sector 0 of the same level.
- **Confirmed:** saving changes only the link to the sound file, in `LVL001/STR01_01.KWN`. `LVL01.KWN` is the same as in an unchanged save. The new sound is still there after loading.
- To hear it, start `Arthuritis\Arthur.exe`. The Test button starts the unchanged game.
- To undo: load level 1 in the editor and save without changes, because the editor always loads the clean files.
