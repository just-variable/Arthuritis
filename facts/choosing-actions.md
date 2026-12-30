# Choosing what a rule does

Built 2026-12-28 for the Triggers window of Arthuritis.

**The problem:** the dropdown for the target of an action listed every object of the level. That is 19,402 in level 3 and 24,612 in level 2.

**Measured in all 14 levels (about 190,000 objects):**
- Actions only use about 80 types of objects as targets. The most used are groups of rules, squads, camera areas, timers, characters and dialogues.
- A rule is never a target itself, only groups of rules are.
- Steps of cutscenes (category 8) are rarely used as targets, about 230 times in the whole game.
- When a command comes with an object, it is almost always a 3D object (11,3), (11,21) or a (12,214).

**What the list does now**
- It only shows these types, sorted into categories such as doors, sounds or timers. That leaves 2,572 things in level 3.
- Search by English or French name, type or category, best result first. Arrow keys and Enter work too.
- The selected thing, recent things and favourites are at the top.
- "Show only actions in this sector" keeps only things in the sector of the rule. In level 3 the gate rule goes from 2,572 to 170 things. "and the whole level" adds the things that belong to no single sector.
- "Show everything" also shows the internal parts.
- The list of commands shows only what the chosen type can do, with how often this level uses it. Commands without a known meaning are listed below.
- With a new command, the kind of value (yes/no, number, object) is taken from the game's own actions with the same command.
- If the target is changed and the old command is not known for the new type, Arthuritis says so. It does not change the command by itself.

**Which sector does a thing belong to?** The first of these that gives an answer:
1. The code in front of its name, such as `S01_`.
2. The sector where its 3D object is.
3. The folder in its name, such as `(/S00_Domaine racine/S01_Secteur_01/...)`.

`S00` means the whole level. About 12% of all rules belong to it, and for them the checkbox is switched off.

**Rules stay in their sector (measured in 13 levels, about 14,000 actions):** about 70% of the targets are in the same sector as the rule, 30% belong to the whole level or have no known sector (heroes, main camera, many sounds). Only 26 are in another sector. This helps to find mistakes: a target in another sector is probably wrong.

**Where:** `arthuritis/app/Picker.cpp` (the dropdowns), `arthuritis/app/ThingList.cpp` (list, shared with the [Find window](find-window.md)), `arthuritis/parts/search.cpp` (search).

**Checked with simulated mouse and keyboard:** the list opens in the 13 levels that have rules, choosing targets and commands, new actions, and level 3 still saves the same 10 files. Not yet tried in the game with a new action.
