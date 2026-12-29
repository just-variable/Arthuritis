# Roadmap: a level editor for Arthur and the Minimoys (PC)

**The goal:** an editor that lets you, and other modders, remix the game's levels, bring in your own models, textures, sounds and music, and build completely new levels.

It is based on XXL Editor and made for the PC disc version of the game. From phase 2 on it gets its own program, called **Arthuritis**.

**Last updated:** 2026-12-28
**We are here:** Phase 2, Arthuritis. The logic map works, and windows can leave the program
**Next step:** try 2.4 on a real second screen, then 2.5, short and simple names

## How to use this document

- ✅ done, 🔶 started, ⬜ not started
- A phase is finished when its **milestone** is reached, not when every small idea is done.
- Every step has a number, so "let's do 1.8" is enough to start.
- The plan is not set in stone. When we learn something new, we change it and note it under [Changes](#changes).
- What we find out goes into the [facts](facts/README.md) folder. This document only says what to do and what is done.

## The phases

| | Phase | Milestone: we are done when... | State |
|---|---|---|---|
| 1 | Understand the game files | We know the rules for changing a level, and have seen each basic kind of change work in the game | ✅ |
| 2 | Arthuritis, the new editor | You follow the logic of an object from the 3D view, change a rule and see it in the game, without the old Hooks or Triggers window | 🔶 |
| 3 | Edit without losing work | A level is changed over three separate sessions, nothing gets lost, and it can be played to the end | ⬜ |
| 4 | Add and remove objects | A new pressure plate opens a new door in the game | ⬜ |
| 5 | First public version | Another person makes a small remix with only our guide | ⬜ |
| 6 | Your own content | A model made by you stands in a level, and Arthur can walk on it | ⬜ |
| 7 | New levels | A small level built from nothing can be played from start to finish | ⬜ |
| 8 | Finished editor, version 1.0 | Someone installs and plays a new level that another person made | ⬜ |

---

## Phase 1: Understand the game files ✅

**Milestone:** we know the rules for changing a level safely, and every basic kind of change has worked in the game at least once.

### Done

**1.1 Read the game files ✅**
- Our own tools find every object in all 14 levels.
- All 14 levels can be opened and saved without damage.

**1.2 Decode the object types ✅**
- 200 types were unknown to the editor. For 199 of them we now know where every field and every link to another object is.
- The last one, the menu files (13,27), is partly decoded. That is enough, because nothing in this roadmap needs its drawing data.
- Knowing *where* a field is does not mean we know what it *does*. Many fields still have no real name. We find those out when we need them.

**1.3 Build our own version of the editor ✅**
- It builds on this PC with Visual Studio 2022.
- The code is on the public fork, branch `arthur-hooks-window`.

**1.4 Make gameplay objects and triggers visible ✅**
- The Hooks window (gameplay objects) opens for Arthur. Before, it did not.
- Both windows have a search box, and triggers have a summary in plain words.
- A crash when changing sounds is fixed.
- Trigger conditions can be edited: the comparison and the value.
- Values and events of doors and pressure plates have readable names. More are added as we find them out.

**1.5 Translate the French names ✅**
- About 11,200 names have an English version. About 92% of the triggers show one.
- Not translated: about 2,900 names of cutscenes, dialogues and cameras. Optional, see "Can wait".

**1.6 Prove each basic kind of change in the game ✅**

| Change | Works in the game? |
|---|---|
| Move a beacon (a point where something appears) | ✅ with the original editor |
| Change a sound | ✅ [pressure plate](facts/test-first-change-in-game.md) |
| Change what a trigger does | ✅ [gate that stays open](facts/test-trigger-change-in-game.md) |
| Change *when* a trigger fires | ✅ [voice line at the gate](facts/test-condition-change-in-game.md) |
| Move an object that does something, such as a door or platform | ✅ [gate in level 3](facts/test-move-and-number-in-game.md). Its invisible barrier does not move with it |
| Change a number of an object, such as a speed | ✅ same gate: how far it opens, and how fast |

**1.7 Name the most used trigger actions ✅**
- The ten most used unknown actions have a name, and nine more. 70% of all actions in triggers are named now, up from 7% at the start.
- Most names are backed by the files but not tried in the game. Those are marked "(probably)" in the editor.
- The evidence for each one is in [the facts](facts/arthur-trigger-actions.md).

**1.8 Write the rules for adding and removing objects ✅**
- All rules are in [one document](facts/rules-adding-removing-objects.md), checked on all 14 levels.
- The six kinds of open links are solved, and the level data of the 8 types from `GAME.KWN` is decoded.
- New: beacons are found by an address, which is stored in four types. The editor must update those too.
- Not tried in the game yet. That happens in phase 4.

**1.9 Find out if the game accepts a new level ✅**
- **Yes.** An extra level with the number 11 was added next to the 14 original ones, and the game loaded it.
- The list of levels is in the file `GAME.KWN`, not in the program. [What a new level needs](facts/levels-how-the-game-picks-one.md).
- Open, for phase 7: saving progress in a new level, and showing it as its own chapter in the menu.

**1.10 Tidy up ✅**
- Level 0 can be saved without damage too. All 14 levels are checked now.
- The old notes are up to date, and the [open questions](facts/open-questions.md) are sorted by the phase that needs them.
- All 23 kinds of beacons have a name in the editor. It was 5 before.

### Can wait
- English names for cutscenes, dialogues and cameras. The local Qwen model can do this for free.
- The drawing data of the menus.
- The meaning of every remaining field.

---

## Phase 2: Arthuritis, the new editor 🔶

**Milestone:** in Arthuritis, you click an object in the 3D view, follow its logic to the thing it controls, change a rule and see the change in the game. You never open the old Hooks or Triggers window for it.

**Today:** the logic of a level is hard to follow. Names are usually 50 to 80 characters long, the longest has 294. Hooks and triggers are in separate windows, and nothing shows how they are connected.

**Decided:**
- **Arthuritis** is its own program. It reuses the parts of XXL Editor that read, save and draw levels. It replaces the old editor: only Arthuritis is built since 2026-12-28.
- The toolbar and the 3D view stay as they are, with the Minecraft controls and the spheres for detectors.
- Windows can be dragged out of the program, for example to a second screen.
- Names are short, with one button to switch between English and French.
- Old windows we do not redesign yet are kept in an **Advanced** menu.
- Qwen does as much as it can handle, in small separate parts.

All ideas, numbers and the full list of Qwen's parts are in the [detailed plan](facts/arthuritis-detailed-plan.md).

### How it should feel

```
 [ toolbar, as now ]                          [ Back ] [ Forward ]  [ EN / FR ]

 LOGIC MAP                                        DETAILS
                                                  Gate  (door)
 +-------------+          +--------------+        Told to
 | Gate plate  |--------->| Close gate   |          Open    by "Open gate"
 | plate       | released | rule         |          Close   by "Close gate"
 +-------------+          +--------------+        Sets off
                                 | close            Closing > "Stop music"
                                 v                Settings
                          +--------------+          Opening distance   1.8
                          | Gate         |          Speed              2.0
                          | door         |        Original name: s01_mec_Porte
                          +--------------+
```

Click a box to select it everywhere. Double-click to put it in the middle and continue from there.

### Steps

**2.1 Set up the shared work ✅**
- Arthuritis gets its own folder. Qwen gets a small folder outside the project, clear rules, and one command that checks its work.
- *Done:* the trial part passed its test at the first try. Who does what now: [task list](arthuritis/tasks/README.md).

**2.2 Arthuritis starts ✅**
- A new program with the known toolbar, 3D view and controls. The old windows are under Advanced.
- *Done:* all 14 levels open with every window, and level 3 saves exactly the same files as the old editor. On the way, a crash of the old Cameras window was fixed.

**2.3 Agree on the look ✅**
- A first sketch of the logic map and the details with the real gate from level 3. You can click around in it, but not edit yet.
- The sketch is built and works in all 14 levels. The first version was too confusing. In the second one a click never moves the map, and it only grows where you press a +. A real change to the gate was made with it.
- *Done when* you say it is clear. Changing the look is cheap now and expensive later.

**2.4 Windows on another screen 🔶**
- Every window can be dragged out of the program and back. Arthuritis remembers where they were, and one button puts everything back.
- *Done when* the logic map stays on your second screen after a restart. If that screen is missing, the window comes back to the main one.
- Built, and it passed all tests on one screen. Only a try on a real second screen is missing. [How it works](facts/windows-on-another-screen.md).

**2.5 Short, simple names ⬜**
- No codes, no path, no two languages in one line. An icon and a color show the type, instead of text.
- One button switches between English and French. You can give any object your own name.
- If two names are the same, a small number or the sector tells them apart. The full original name is in the details.
- *Done when* names in lists and in the logic map have at most 30 characters, and no two things in a sector look the same.

**2.6 One selection, with back and forward ⬜**
- Selecting something in one place selects it everywhere: 3D view, list, logic map and details.
- Back and forward buttons as in a web browser, a list of recent objects, and favourites.
- *Done when* you can follow the gate from the plate to the door and go back step by step.

**2.7 One list to find everything ⬜**
- One search for hooks, triggers, scenes, detectors and more, with the best result first.
- Filters: type, sector, near the camera, and "only things with logic".
- *Done when* you find the gate, its plate and its triggers within seconds, without knowing their French names.

**2.8 The logic map ⬜**
- The selected thing is in the middle. Left is what sets it off, right is what it causes. The lines say what happens, such as "released" or "open".
- Everything can be clicked. A plus sign shows more, and you can pin what you want to keep.
- Many similar things become one box, such as "12 breakable objects". Some objects have over 130 triggers.
- It also shows scenes, dialogues, timers, detectors and music, because these often connect things.
- *Done when* the whole gate can be followed in the map, including the scene that opens it.

**2.9 Clear details for objects ⬜**
- Four parts: what it is, what it is told to do, what it sets off, and its settings.
- Settings with a known meaning come first. Unknown ones are folded away.
- *Done when* you can explain a door, a plate and an enemy group only by reading their details.

**2.10 Clear details for triggers ⬜**
- A trigger reads like a sentence: WHEN the plate is released, DO close the gate. You click a part of the sentence to change it.
- Change the command, its target, the value and the comparison. Add and remove commands.
- New rules, and choosing another event to wait for, come in phase 4.
- *Done when* the gate lesson can be done in this window alone, and works in the game.

**2.11 Logic in the 3D view ⬜**
- Thin lines go from the selected object to the things it is connected to, in the colors of the logic map. They can be switched off.
- Pointing at a box in the map lights up the object in the level.
- *Done when* you can see in the level which door belongs to which plate.

**2.12 "What happens if...?" and warnings ⬜**
- Choose an event, such as stepping on a plate, and see the whole chain of what follows, step by step.
- Warnings for rules that look broken, such as a command without a target.
- *Done when* the chain for the gate matches what happens in the game, and the original levels give almost no false warnings.

**2.13 The big test ⬜**
- You choose a place in level 2 or 3 that we have never looked at, find out how it works, and change it.
- *Done when* it works in the game and you never needed the old Hooks or Triggers window. Then phase 2 is finished.

### Who does what

Qwen and Claude never write in the same files. Claude first writes a task card and a test. Qwen writes the part until the test passes. Claude checks it and adds it.

| Step | Qwen | Claude |
|---|---|---|
| 2.1 | A small trial part | The folders, rules, check command and first cards |
| 2.2 | Starts with the names and type descriptions, needed in 2.5 and 2.9 | The new program |
| 2.3 | Continues with names and descriptions | The sketch |
| 2.4 | Remembering settings | Windows on another screen |
| 2.5 | About 3,900 English names that are too long, and the rules that shorten French ones | Showing them everywhere, your own names |
| 2.6 | Back, forward, recent and favourites | Connecting all windows |
| 2.7 | Sorting and filtering the results | The list itself |
| 2.8 | What to show, what to bundle, and where the boxes go | Collecting the links from the level, drawing the map |
| 2.9 | One short description for each of the 206 types | The window |
| 2.10 | Turning rules into sentences | Editing them safely |
| 2.11 | Choosing which lines to show | Drawing them |
| 2.12 | Following the chain, finding broken rules | Showing them |
| 2.13 | A first draft of the guide | Fixing what you find |

If Qwen is off or gets stuck, nothing stops: Claude uses a simple stand-in and continues, or takes the part over.

### Order
2.1 to 2.3 first. Then 2.4 to 2.12 in this order. Qwen works one or two steps ahead, so its parts are ready when they are needed. You try something after almost every step.

**Good to know:** until phase 3, Arthuritis opens the original level each time, like the old editor. So changes from an earlier session are lost when you save again.

## Phase 3: Edit without losing work ⬜

**Milestone:** a level is changed over three separate sessions, nothing gets lost, and it can be played to the end.

**Today:** the editor always loads the original level, so saving again wipes earlier changes. It saves straight over the old file, has no undo, and closes without a warning.

All steps are built into Arthuritis, the new editor from phase 2.

**Decided:** open your saved version first, keep the last 5 backups per level, and add a simple undo.

### Steps

**3.1 Continue from your saved level ⬜**
- "Load" opens your version if there is one, otherwise the original. The editor shows which one is open.
- A separate button loads the original.
- *Done when* you change something, save, restart the editor, and the change is still there.

**3.2 Save safely ⬜**
- A new save is first written next to the old one and checked. Only then does it take its place. If something goes wrong, your last version survives.
- The editor refuses to save over the original game files.
- *Done when* a save that is interrupted on purpose leaves the old level intact.

**3.3 Automatic backups ⬜**
- Every save keeps the version before it. The last 5 per level stay, older ones are removed.
- A small window lists them with date and time, and brings one back.
- *Done when* you have restored an older version and it works in the game.

**3.4 Simple undo ⬜**
- Ctrl+Z and Ctrl+Y for the changes we use most: values, positions, triggers and conditions.
- Not for everything. Importing models or sounds, for example, comes later.
- *Done when* each of these kinds of change can be undone and redone.

**3.5 Warn about unsaved changes ⬜**
- The editor asks before you close it or open another level with changes that are not saved.
- *Done when* no change can get lost without a question.

**3.6 A Test button that starts your version ⬜**
- It starts the changed game and goes to the level you are editing.
- *Done when* one click shows your change in the game, without any commands.

**3.7 English names where you edit ⬜**
- Phase 2 does this for hooks and triggers. Here we add what is missing in the windows under Advanced that we use.
- Names for more actions and values are added whenever we find them out.
- *Done when* you can do the earlier tests again without reading French.

**3.8 The big test ⬜**
- You change one level in three sessions on your own, and play it to the end.
- *Done when* nothing is lost and nothing breaks. Then phase 3 is finished.

### Order
3.1 and 3.2 first, because everything else needs them. Then 3.3 to 3.7, and 3.8 last. You test briefly after most steps.

## Phase 4: Add and remove objects ⬜

**Milestone:** a new pressure plate opens a new door in the game.

So far we only change what already exists. This phase teaches the editor the decoded types, so it can copy, add and delete objects without breaking a level. It follows the [rules for adding and removing objects](facts/rules-adding-removing-objects.md).

Enemies should become visible in the 3D view here too. Today the editor does not draw them for Arthur.

## Phase 5: First public version ⬜

**Milestone:** another person makes a small remix with only our guide.

The editor becomes usable for others: clear error messages, a download and a beginner's guide. Releasing it before the big features brings feedback early.

## Phase 6: Your own content ⬜

**Milestone:** a model made by you stands in a level, and Arthur can walk on it.

Bring in your own 3D models, textures, sounds and music. The editor can already import some of these for other games. We test what works for Arthur and build what is missing. New levels need this, so it comes first.

## Phase 7: New levels ⬜

**Milestone:** a small level built from nothing can be played from start to finish.

An empty level to begin with, then ground, walls, a start point, enemies, triggers and an exit. New levels can be added next to the original 14, see step 1.9. The editor must be able to write `GAME.KWN` safely for this.

## Phase 8: Finished editor, version 1.0 ⬜

**Milestone:** someone installs and plays a new level that another person made.

An easy way to share and install mods, a complete guide and a stable release. Mods should contain only the changes, not the original game files, because those are copyrighted.

---

## Biggest risks

| Risk | When we find out |
|---|---|
| A link we missed could break levels when objects are added | Phase 4, first test |
| Walking paths of characters use data we do not fully understand | Phase 6 or 7 |
| "Save GAME file" in the editor would damage Arthur's `GAME.KWN`. Do not use it | Known. Must be fixed for phase 7, new levels need it |
| The new editor takes long before it is useful | Step 2.3 shows it early. The old windows stay usable inside Arthuritis |
| Qwen's parts do not work or do not fit | Step 2.1, with the trial part. Every part has a test |

## Changes

- **2026-12-28:** windows can be dragged out of Arthuritis (step 2.4).
- **2026-12-28:** from now on there is only one editor, Arthuritis. The old XXL Editor is not built any more.
- **2026-12-28:** both editors have buttons to choose which sectors are shown, because [sectors cover each other with rough copies](facts/sector-copies.md).
- **2026-12-28:** the first logic map and details window are in Arthuritis (step 2.3). They already know the sender of 96% of all events, which was planned for step 2.8.
- **2026-12-28:** steps 2.1 and 2.2 are done. Qwen gets a small folder of its own instead of a second Git copy, so it only sees its tasks.
- **2026-12-28:** new phase 2, Arthuritis: a new editor that makes hooks, triggers and events easy to follow. All later phases moved up by one number, so "Edit without losing work" is now phase 3. The entries below use the old numbers.
- **2026-12-27:** before phase 2, a few cheap improvements make the current editor easier to use, such as the [controls](facts/editor-controls.md), hiding the [far background](facts/far-background-objects.md), [search and copyable names](facts/editor-scene-graph-window.md) in the Scene graph window, and [plain words for hooks](facts/editor-hook-logic.md).
- **2026-12-27:** phase 2 is planned in detail. Undo was added to it. Showing enemies in the 3D view was added to phase 3.
- **2026-12-27:** phase 1 is finished.
- **2026-12-27:** step 1.9 is done. The game accepts extra levels, so they do not have to replace old ones.
- **2026-12-27:** step 1.8 is done. All rules for adding and removing objects are in one document.
- **2026-12-27:** step 1.7 is done. 70% of the trigger actions have a name.
- **2026-12-27:** step 1.6 is done. All six kinds of change work in the game.
- **2026-12-27:** first version. It replaces the plan in `arthur-research/ROADMAP.md`, which only covered decoding.
