# Arthuritis: detailed plan for phase 2

Written 2026-12-28. The steps are in the [roadmap](../ROADMAP.md), the current state of the tasks in the [task list](../arthuritis/tasks/README.md). This page holds the decisions, numbers, ideas and the split of the work.

Arthuritis is the name of the new editor. The user's output folder for the modded game has the same name, but is something else.

## Decided by the user, 2026-12-28

- New editor called Arthuritis. Reuse the core, rebuild the interface.
- Keep the toolbar, the 3D view, the Minecraft controls and the detector spheres.
- Windows can pop out and move to another screen.
- A graph with lines between hooks, triggers and events. Clicking something in it opens it.
- New detail windows for hooks and triggers. Short, simple names, with a button to switch the language.
- Windows that are not redesigned go into an Advanced menu.
- Offload as much as possible to Qwen, without giving it more than it can handle, and without both working on the same files.

## Numbers that shape the design (Confirmed, measured)

| Level | Objects and groups | Triggers | Triggers per object: middle / 90% / most | Targets per trigger: middle / 90% / most |
|---|---|---|---|---|
| 1 | 154 | 243 | 1 / 4 / 19 | 2 / 4 / 22 |
| 2 | 544 | 1079 | 1 / 7 / 170 | 2 / 6 / 37 |
| 3 | 717 | 844 | 0 / 3 / 138 | 1 / 5 / 28 |
| 6 | 537 | 876 | 0 / 6 / 130 | 1 / 5 / 29 |
| 13 | 246 | 232 | 0 / 4 / 24 | 2 / 6 / 11 |

- "90%" means that 9 of 10 have at most this many. So a map around one object is small, and only a few need bundling. A map of a whole level would be unreadable.
- Labels today: middle 49 to 79 characters, longest 294. They join the English name, the type and the French name.
- Of 11,217 English names, 6,095 are longer than 24 characters, 3,887 longer than 30, 1,443 longer than 40.
- In these five levels, 26 to 104 objects per level share their name with another one.

## Technical basis (Confirmed in the source)

- `imnodes`, a library for drawing graphs, is in the project and used by the cutscene window.
- The ImGui version supports windows outside the main one ("viewports"). Our own window and drawing code does not support them yet. ImGui's official parts for SDL2 and Direct 9 do (from general knowledge, not in this project yet).
- Docking is already switched on, so windows can be attached to each other.
- Links between objects: see [editor-hook-logic.md](editor-hook-logic.md). That code covers hooks and groups. The map also needs the events of detectors, scenes, timers and other objects of category 12, which hold about half of all event links in level 2 and most in level 3.

## Ideas for the experience

**Logic map**
- Selected thing in the middle, causes on the left, effects on the right. Always the same direction, so it can be read like a sentence.
- Words on the lines: the event on lines into a rule, the command on lines out of it.
- One color and icon per kind: object, rule, scene, dialogue, sound, timer, detector, group.
- Click selects, double-click moves it to the middle, right click offers open, pin, copy name, show in level.
- Starts with one step in each direction. A plus sign opens the next one.
- More than 6 similar neighbours become one box with a number. It opens on click.
- A trail at the top shows the way you came.
- Pointing at a box shows its full rule without opening it.
- Boxes keep their place when more is opened, so you do not lose your orientation.

**Names**
- Example: `Slab_pressure_Grate  [Pressure plate]  s01_mec_Dalle_pression_Grille` becomes "Gate plate" with the icon of a plate.
- Order: own name, short name, name built by the rules, original name.
- Own names are saved in a separate file and never written into the game files.

**Details**
- Objects: what it is, what it is told to do, what it sets off, settings.
- Triggers: a sentence with parts that can be clicked.
- Values that differ from the original level are marked.
- Every name in the details can be clicked to go there.

**3D view**
- Lines to connected objects, in the same colors as the map. Off by default if there are more than 10.
- The name of the object under the crosshair, small.

**Finding things**
- One search over everything. Best match first: own name, start of the name, inside the name, type, French name.
- "Near the camera" answers the question "what is this thing in front of me".

**Understanding**
- "What happens if...?" lists the whole chain after an event.
- Warnings: no target, a rule that waits for an event nobody sends, two rules that do the opposite at the same event.

**Prepared for phase 3:** every change goes through one place in the code. Undo, unsaved changes and backups can then be added without touching all windows.

## Splitting the work

**Own folders**

| Folder | Who writes | Content |
|---|---|---|
| `arthuritis/app/` | Claude | Windows, drawing, connection to the level |
| `arthuritis/contracts/` | Claude | For each part: what goes in, what comes out, and the test |
| `arthuritis/tasks/` | Claude | Task cards and the list of who does what |
| `arthuritis/parts/` | Qwen | Code parts, one or two files each |
| `arthuritis/data/` | Qwen | Names, descriptions and texts |
| `arthuritis/reports/` | Qwen | One short report per card |
| Everything else | Claude | Old editor, notes, roadmap |

**Rules against collisions**
1. Qwen works in a small folder outside the project (`Arthuritis-Qwen`, next to it). It holds only the contracts, the rules and the check. OpenCode's rules allow it to write only the two files of the current card. Changed 2026-12-28: a second Git copy was planned first, but this needs no commit and shows Qwen less.
2. The contract comes first. It does not change while a card is open. If it must change, the card is taken back.
3. New files in `parts` are built automatically, so Qwen never has to touch the project file.
4. Claude never edits a part while its card is open. Afterwards it reads the part, runs all tests and adds it.
5. A stand-in for each part lets the program work before Qwen is finished.

**Made to fit Qwen**
- One card per chat. A part has one job, about 200 lines at most, and the card holds everything needed, with examples.
- Parts use only standard C++: no windows, no game files, no old editor code. The data arrives as simple lists.
- One allowed command: `check` with the card number. It builds only this part, runs its test, and answers OK or the first mistakes, short enough to read.
- The program that Qwen writes runs on this PC. So `check` first refuses code that opens files, starts programs or uses the network. This is a guard rail, not a full sandbox.
- After 5 failed tries Qwen stops and writes down where it got stuck. Claude then makes the card smaller or takes it over.
- Texts and names come in batches of about 60, with a script that checks that none are missing, too long or doubled.

**Qwen's cards.** Code parts take simple data and give simple data back.

| Card | Part | Needed for | Kind |
|---|---|---|---|
| Q01 | Trial: cut a long text at a word and add "..." | 2.1 | code |
| Q02 | Short English names, about 3,900 in about 65 batches | 2.5 | text |
| Q03 | One sentence for each of the 206 types, from the notes. "Unknown" is a good answer | 2.9 | text |
| Q04 | Icon and color group for each type | 2.5 | text |
| Q05 | Rules that shorten a French name: codes, sector, path, counters | 2.5 | code |
| Q06 | Tell equal names apart, with a number or sector | 2.5 | code |
| Q07 | Settings, favourites and own names to text and back | 2.4 | code |
| Q08 | Back, forward and recent objects | 2.6 | code |
| Q09 | Search: which results, in which order | 2.7 | code |
| Q10 | Filters: type, sector, distance, with logic | 2.7 | code |
| ~~Q11~~ | Dropped, see [logic map](arthuritis-logic-map.md). Map: which neighbours to show, and what to bundle | 2.8 | code |
| ~~Q12~~ | Dropped too. Map: where the boxes go, without overlap, and staying in place | 2.8 | code |
| Q13 | Rule to sentence, in parts that can be clicked | 2.10 | code |
| Q14 | Which lines to show in the 3D view | 2.11 | code |
| Q15 | Follow a chain of events, and stop at circles | 2.12 | code |
| Q16 | Find rules that look broken | 2.12 | code |
| Q17 | Short help texts for buttons and windows | 2.13 | text |
| Q18 | First draft of the guide | 2.13 | text |
| Q19 | English names for cutscenes, dialogues and cameras, about 2,900 | optional | text |

- Q02, Q03 and Q04 need no finished program, so they can fill every waiting time. Q12 is the hardest and may be split.
- **Not for Qwen:** reading and saving levels, windows and drawing, everything that changes level data, and tests with the real game files. Mistakes there can damage levels or need the whole project to understand.

## Open

- **Answered 2026-12-28:** Qwen writes usable C++ for cards of this size. Q01 passed at the first check (1.8 minutes), Q08 at the third (3.3 minutes). Both were read by Claude and needed no change.
- **What went wrong later, same day:** Q06 went in circles after 8 checks and did not stop by itself, so `qwen.py` now stops it. Q12 took 6 checks and 11 minutes. It passed the test by luck: it read outside a list, and it sorted by old positions. Claude rewrote it, added two tests, and `check.py` now stops at reading outside a list. So: keep cards smaller than Q12, write the steps into the contract, and always read the code.
- Whether windows on another screen work well with our drawing code. Checked at the start of 2.4.
