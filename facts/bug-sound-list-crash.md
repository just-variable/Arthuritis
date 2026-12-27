# Fixed: editor crash after changing the sound of an object

**Confirmed 2026-12-27** (from the user's crash dump, then reproduced)
- The editor stopped with `soundId != -1` in `EditorUI/DictionaryEditors.cpp` (`SoundDictIDEditor`). The code is original editor code, not part of the Hooks window change.
- In unchanged levels every sound is found (all 14 levels). It fails when the `sndWaveObj` field of a sound is set to an object that is not a sound of the level. The dropdown of that field offers every object in the level, so this is easy to do.
- Fix on branch `arthur-hooks-window`: a warning ("Not a sound of this level!") instead of a stop, the sound file name next to each slot, and a new "Sound" dropdown that only lists real sounds.
- Tested by drawing all sound lists of all 14 levels with a wrong object chosen, and the Hooks window for every hook and group of levels 1, 2, 5, 8 and 12.

**Unknown**
- What the game does with a level in which a sound points to a wrong object. Do not save such a level.
- Whether other fields can crash the editor when changed. Asserts are active in Release builds, so a wrong value can stop it in other places too.
