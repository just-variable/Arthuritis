# The Arthuritis program: how it is built

Started 2026-12-28 (step 2.2 of the roadmap).

- `Arthuritis.vcxproj` builds `Arthuritis.exe`. It uses the same source files as the old editor, plus everything in `arthuritis/app` and `arthuritis/parts`.
- It is written by `arthuritis/tools/make_project.py` from `XXL-Editor.vcxproj`. Run that again when files are added to the old project. It is not in the solution file yet, so `SolutionDir` must be given when building.
- The setting `ARTHURITIS` switches on the differences in `main.cpp`: title, own window positions (`arthuritis-windows.ini`) and the shell.
- **Shell:** `EditorShell.h`. The editor asks the shell for the toolbar and extra windows. Without one it is the old XXL Editor. Arthuritis' own shell is `arthuritis/app/ArthuritisShell.cpp`.
- Project files (`.xecproj`) work in both programs.

- **Only Arthuritis is built, directly into `Release`** (decided by the user, 2026-12-28: work on one editor only). The old XXL Editor is no longer built or updated. Its windows are in Arthuritis under Logic and Advanced. An open program cannot be replaced: if Arthuritis is open, the new version goes to `Release/next` (user, 2026-12-29). It is moved to `Release` as soon as Arthuritis is closed, and `next` is removed again.

**Checked:** all 14 levels open with every window at once. Level 3 saved without changes is the same as from the old editor, 10 of 10 files.

**Bug fixed for both programs:** the Cameras window crashed in levels 3 and 6. The list of cameras contains one of class (7,5), which the editor does not know, so it read past the end of the object. Now the list stops there with a note. The cameras after it are not shown until (7,5) is taught to the editor (phase 4).

**Known:** the camera starts outside the level, as in the old editor.
