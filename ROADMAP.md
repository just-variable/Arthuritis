# Roadmap: a level editor for Arthur and the Minimoys (PC)

**The goal:** an editor that lets you, and other modders, remix the game's levels, bring in your own models, textures, sounds and music, and build completely new levels.

It is a fork of XXL Editor, made for the PC disc version of the game.

**Last updated:** 2026-12-27
**We are here:** Phase 1 is finished
**Next step:** plan phase 2 in detail, "Edit without losing work"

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
| 2 | Edit without losing work | A level is changed over three separate sessions, nothing gets lost, and it can be played to the end | ⬜ |
| 3 | Add and remove objects | A new pressure plate opens a new door in the game | ⬜ |
| 4 | First public version | Another person makes a small remix with only our guide | ⬜ |
| 5 | Your own content | A model made by you stands in a level, and Arthur can walk on it | ⬜ |
| 6 | New levels | A small level built from nothing can be played from start to finish | ⬜ |
| 7 | Finished editor, version 1.0 | Someone installs and plays a new level that another person made | ⬜ |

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
- Not tried in the game yet. That happens in phase 3.

**1.9 Find out if the game accepts a new level ✅**
- **Yes.** An extra level with the number 11 was added next to the 14 original ones, and the game loaded it.
- The list of levels is in the file `GAME.KWN`, not in the program. [What a new level needs](facts/levels-how-the-game-picks-one.md).
- Open, for phase 6: saving progress in a new level, and showing it as its own chapter in the menu.

**1.10 Tidy up ✅**
- Level 0 can be saved without damage too. All 14 levels are checked now.
- The old notes are up to date, and the [open questions](facts/open-questions.md) are sorted by the phase that needs them.
- All 23 kinds of beacons have a name in the editor. It was 5 before.

### Can wait
- English names for cutscenes, dialogues and cameras. The local Qwen model can do this for free.
- The drawing data of the menus.
- The meaning of every remaining field.

---

## Phase 2: Edit without losing work ⬜

**Milestone:** a level is changed over three separate sessions, nothing gets lost, and it can be played to the end.

Today the editor always loads the original level, so saving again wipes earlier changes. This phase makes it reliable for everyday work: continue from your saved version, automatic backups, a Test button that starts the modded game, and English names everywhere you make changes.

## Phase 3: Add and remove objects ⬜

**Milestone:** a new pressure plate opens a new door in the game.

So far we only change what already exists. This phase teaches the editor the decoded types, so it can copy, add and delete objects without breaking a level. It follows the [rules for adding and removing objects](facts/rules-adding-removing-objects.md).

## Phase 4: First public version ⬜

**Milestone:** another person makes a small remix with only our guide.

The editor becomes usable for others: a simpler screen for Arthur, clear error messages, a download and a beginner's guide. Releasing it before the big features brings feedback early.

## Phase 5: Your own content ⬜

**Milestone:** a model made by you stands in a level, and Arthur can walk on it.

Bring in your own 3D models, textures, sounds and music. The editor can already import some of these for other games. We test what works for Arthur and build what is missing. New levels need this, so it comes first.

## Phase 6: New levels ⬜

**Milestone:** a small level built from nothing can be played from start to finish.

An empty level to begin with, then ground, walls, a start point, enemies, triggers and an exit. New levels can be added next to the original 14, see step 1.9. The editor must be able to write `GAME.KWN` safely for this.

## Phase 7: Finished editor, version 1.0 ⬜

**Milestone:** someone installs and plays a new level that another person made.

An easy way to share and install mods, a complete guide and a stable release. Mods should contain only the changes, not the original game files, because those are copyrighted.

---

## Biggest risks

| Risk | When we find out |
|---|---|
| A link we missed could break levels when objects are added | Phase 3, first test |
| Walking paths of characters use data we do not fully understand | Phase 5 or 6 |
| "Save GAME file" in the editor would damage Arthur's `GAME.KWN`. Do not use it | Known. Must be fixed for phase 6, new levels need it |

## Changes

- **2026-12-27:** phase 1 is finished.
- **2026-12-27:** step 1.9 is done. The game accepts extra levels, so they do not have to replace old ones.
- **2026-12-27:** step 1.8 is done. All rules for adding and removing objects are in one document.
- **2026-12-27:** step 1.7 is done. 70% of the trigger actions have a name.
- **2026-12-27:** step 1.6 is done. All six kinds of change work in the game.
- **2026-12-27:** first version. It replaces the plan in `arthur-research/ROADMAP.md`, which only covered decoding.
