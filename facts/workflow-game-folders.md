# Which folder is which

**Confirmed** from the project file `00 XXL-Editor-v0_5/saves/1.xecproj`:

| Role | Folder |
|---|---|
| Loaded from (input) | `Games\Arthur` |
| Saved to (output) | `Games\Arthur\Arthuritis` |
| Program started by Test | `Games\Arthur\GameModule.elb` |

On 2026-12-26 a full comparison found both folders **identical**, with 2006 dates. The clean set is therefore the main folder. `Arthuritis` is the working copy, not a backup, because saves overwrite it.

**Traps in this setup**
1. **Fixed 2026-12-29 (step 4.2):** Load used to read only the clean files, so saving again wiped earlier edits. See below.
2. **The Test button starts the game in the clean folder**, so it does not show saved edits. Start the game from `Arthuritis` instead.

## Which version of a level opens (since 2026-12-29)

- **Load** opens the level in the output folder if it is there and no sector file is missing, otherwise the original.
- **Load original** opens the one of the input folder. It is greyed out if there is none, as for the test level.
- The title of the program and the Main window show which one is open. If your saved files are byte for byte the same as the original, it says "original".
- **Save asks first** in two cases: the original is open but you have your own version, or the level number was changed without loading that level.
- `GAME.KWN` also comes from the output folder if there is one, because the test level needs its own entries in it. It is read once, when the program starts.

**Good to know:** a level that was saved once without changes differs from the original in about 210 to 240 bytes, probably leftover memory. So it is shown as "your version". In the working copy this is the case for levels 7 to 14.

**Not included:** the window "Texts and fonts" still always reads the original texts, so saving them again wipes earlier text changes.

**Checked:** a changed rule in level 3 and in the test level is still there after a restart, all levels open, and level 3 without changes still saves the same 10 files as before.

