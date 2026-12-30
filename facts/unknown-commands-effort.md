# Commands that are still unknown, and how to decode them

**Counted 2026-12-28, before the code was read** in all actions of all triggers: 16,044 uses, 351 kinds (type of target + number of the command).

| | Kinds | Uses |
|---|---|---|
| Have a name in `resources/Events_Arthur.json` | 52 | 12,143 (76%) |
| Unknown | 299 | 3,901 (24%) |

- The unknown ones belong to 83 types of targets. 66 of them are used only once.
- The 20 most used cover 35% of the unknown uses, 40 cover 52%, 80 cover 74%, 120 cover 86%.
- Most names we have are guesses from the names of rules, marked "(probably)".

**After reading the game code (2026-12-29)**

| | Kinds | Uses |
|---|---|---|
| Have a name in `resources/Events_Arthur.json` | 131 | 15,014 (94%) |
| Unknown | 220 | 1,030 (6%) |

- 79 of the 80 most used unknown commands now have a name: 56 strong, 22 good, 1 weak. The list with evidence is in [arthur-trigger-actions.md](arthur-trigger-actions.md).
- One stays unknown: sentinel (2,26) 099C, 18 uses. The code sets a switch, but nothing that reads it was found.
- The link from each type to its code is solved and reliable, see [game-code-command-handlers.md](game-code-command-handlers.md).

All commands that were unknown before this step: `arthur-research/out/unknown-commands.tsv`. It was not made new, so its first 80 rows are the ones done here.

**Worth a test in the game**
1. Platform (2,233) 099E and 099F: the code says "to the end" and "back to the start", not "off" and "on". They have 294 uses together (146 and 148), so test this first.
2. Camera (7,10) 0605: does a higher number lift the camera?
3. Hero (2,10) 0C4B: which countdown stops? Try it while climbing.
4. Hero (2,10) 0C47: what changes in the Moustik flight without it?
5. Game manager (12,22) 2690: change the number, another text should appear. Easy to see, and useful for own levels.

**Next:** the other 220 kinds can be read in the same way. Each is used 16 times or less.

**Bug found on the way (2026-12-28; a fix is in `KObject.cpp` since 2026-12-29, not checked here in the editor)**
- Five commands have a name, but the editor shows them as unknown: 975 uses. Game module 0200, start point 0202 and 0203, explosion effect 1B00, particles 1B01.
- Cause: for types that the editor cannot read in detail, `CKUnknown::getClassHierarchy` in `KObject.cpp` returns nothing, so the name is never found. New names for such types would be hidden too, so fix this first.
- Because of this, the editor shows names for only 70% of the uses instead of 76%.
