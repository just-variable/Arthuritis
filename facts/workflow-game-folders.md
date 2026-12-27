# Which folder is which

**Confirmed** from the project file `00 XXL-Editor-v0_5/saves/1.xecproj`:

| Role | Folder |
|---|---|
| Loaded from (input) | `Games\Arthur` |
| Saved to (output) | `Games\Arthur\Arthuritis` |
| Program started by Test | `Games\Arthur\GameModule.elb` |

On 2026-12-26 a full comparison found both folders **identical**, with 2006 dates. The clean set is therefore the main folder. `Arthuritis` is the working copy, not a backup, because saves overwrite it.

**Traps in this setup**
1. **Load always reads the clean files.** Edits saved to `Arthuritis` do not appear when the level is loaded again. Saving after that overwrites the earlier edits.
2. **The Test button starts the game in the clean folder**, so it does not show saved edits. Start the game from `Arthuritis` instead.

To continue earlier edits, use a second project with `Arthuritis` as input and output.
