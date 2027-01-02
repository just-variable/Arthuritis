# Roadmap: a level editor for Arthur and the Minimoys (PC)

**The goal:** an editor that lets you, and other modders, remix the game's levels, bring in your own models, textures, sounds and music, and build completely new levels.

It is based on XXL Editor and made for the PC disc version of the game. From phase 2 on it gets its own program, called **Arthuritis**.

**Last updated:** 2027-01-02
**We are here:** Phase 2 is done except for its big test (2.13), which waits. Now phase 4, with a test level. Phase 3 is on hold
**Next step:** build a path of planks with posts and stairs in the test level and walk on it in the game (4.19). In the editor: look at the new cutscene window and decide what should be editable first (4.18). Also still to be tried in the game: the tunnel to a second test floor (4.14), fences (4.16), flying seides (4.13), moving things and characters (4.11) and the zones (4.12). About 820 short names still need a better version (2.5): they are ready as a [text task](facts/text-tasks.md) for a fast local model.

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
| 3 | Edit without losing work | A level is changed over three separate sessions, nothing gets lost, and it can be played to the end | on hold, only 3.1 is done now |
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

**2.4 Windows on another screen ✅**
- Every window can be dragged out of the program and back. Arthuritis remembers where they were, and one button puts everything back.
- *Done when* the logic map stays on your second screen after a restart. If that screen is missing, the window comes back to the main one.
- Works on a real second screen. [How it works](facts/windows-on-another-screen.md).
- *For later:* resizing a window sometimes gets stuck there. It is manageable, so it does not hold up the next steps. Fix it at the latest in 2.13.

**2.5 Short, simple names 🔶**
- No codes, no path, no two languages in one line. An icon and a color show the type, instead of text.
- One button switches between English and French. You can give any object your own name.
- If two names are the same, a small number or the sector tells them apart. The full original name is in the details.
- *Done when* names in lists and in the logic map have at most 30 characters, and no two things in a sector look the same.
- Built, and true in all 14 levels: [how it works](facts/short-names.md). Better short names for the long ones come from a local model, as a [text task](facts/text-tasks.md).

**2.6 One selection, with back and forward ✅**
- Selecting something in one place selects it everywhere: 3D view, list, logic map and details.
- Back and forward buttons as in a web browser, a list of recent objects, and favourites.
- *Done when* you can follow the gate from the plate to the door and go back step by step.
- Built, and this works in tests with simulated clicks: [how it works](facts/one-selection.md).

**2.7 One list to find everything ✅**
- One search for hooks, triggers, scenes, detectors and more, with the best result first.
- Filters: type, sector, near the camera, and "only things with logic".
- Built as the "Find" window, Ctrl + F. [How it works](facts/find-window.md). The [list for actions](facts/choosing-actions.md) uses the same search.
- *Done when* you find the gate, its plate and its triggers within seconds, without knowing their French names.

**2.8 The logic map ✅**
- The selected thing is in the middle. Left is what sets it off, right is what it causes. The lines say what happens, such as "released" or "open".
- Everything can be clicked. A plus sign shows more, and you can pin what you want to keep.
- Many similar things become one box, such as "12 breakable objects". Some objects have over 130 triggers.
- It also shows scenes, dialogues, timers, detectors and music, because these often connect things.
- *Done when* the whole gate can be followed in the map, including the scene that opens it.
- Built, and the gate works in the tests: [how it works](facts/arthuritis-logic-map.md).

**2.9 Clear details for objects ✅**
- Four parts: what it is, what it is told to do, what it sets off, and its settings.
- Settings with a known meaning come first. Unknown ones are folded away.
- *Done when* you can explain a door, a plate and an enemy group only by reading their details.
- Built: [how it works](facts/details-window.md). About 65 types still show few settings.

**2.10 Clear details for triggers ✅**
- A trigger reads like a sentence: WHEN the plate is released, DO close the gate. You click a part of the sentence to change it.
- Change the command, its target, the value and the comparison. Add and remove commands.
- New rules, and choosing another event to wait for, come in phase 4.
- *Done when* the gate lesson can be done in this window alone, and works in the game.
- Built and confirmed in the game: [how it works](facts/changing-rules.md).

**2.11 Logic in the 3D view ✅**
- Thin lines go from the selected object to the things it is connected to, in the colors of the logic map. They can be switched off.
- Pointing at a box in the map lights up the object in the level.
- *Done when* you can see in the level which door belongs to which plate.
- Built: [how it works](facts/lines-in-the-level.md).

**2.12 "What happens if...?" and warnings ✅**
- Choose an event, such as stepping on a plate, and see the whole chain of what follows, step by step.
- Warnings for rules that look broken, such as a command without a target.
- *Done when* the chain for the gate matches what happens in the game, and the original levels give almost no false warnings.
- Built: [how it works](facts/what-happens-if.md).

**2.13 The big test ⬜ (waits)**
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

## Phase 3: Edit without losing work ⬜ (on hold)

**On hold since 2026-12-29:** we are still trying things out, so safe saving, backups and undo can wait. Only 3.1 is kept, as step 4.2, because the test level has to open the way it was left.

**Milestone:** a level is changed over three separate sessions, nothing gets lost, and it can be played to the end.

**Today:** the editor opens your saved version of a level (since step 4.2). It saves straight over the old file, has no undo, and closes without a warning.

All steps are built into Arthuritis, the new editor from phase 2.

**Decided:** open your saved version first, keep the last 5 backups per level, and add a simple undo.

### Steps

**3.1 Continue from your saved level ✅ (done as step 4.2)**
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

Everything is tried in a **test level**: a copy of level 3 as a new level 11, in the working copy of the game. [What is possible](facts/test-level-plan.md)

### Steps

**4.1 The test level ✅**
- A copy of level 3 with its own number, next to the original levels.
- A way in from the Chapters menu: chapter 1 (training) starts it. The game does not start chapters after the 13th, so a new one is not possible.
- It starts in the game (confirmed 2026-12-29).
- *Done when* you start it from the menu, and the original level 3 still works.

**4.2 Continue from your saved level ✅**
- This is step 3.1. The test level opens the way you left it.
- *Done when* you change something, save, restart the editor, and the change is still there.

**4.3 A new sector with floor and sky ✅**
- A tenth sector with a big flat floor, and the hero starts on it.
- If the game does not accept a new sector, the floor goes into an existing one, far away from everything.
- *Done when* you can walk around on it in the game.

**4.4 The first new objects ✅**
- A copy of the plate and of the door on the floor, with a rule that connects them. This shows if adding objects works at all.
- *Done when* the new plate opens the new door in the game.

**4.5 An "Add" button ✅**
- Choose a thing from a list, it appears in front of you, and you carry it to its place. Also new rules, and choosing the event they wait for.
- *Done when* you build a small puzzle on your own.

**4.6 Remove objects ✅**
- First only what you added, later everything.
- *Done when* removed objects are gone in the game and nothing else breaks.

**4.7 More kinds of things ✅**
- Ledges, brambles and dragonfly eggs: work in the game ✅
- [Swing bars](facts/adding-blocks-and-bars.md): work in the game ✅
- Push blocks: work in the game ✅ New floors need a [walking map](facts/walking-maps.md), the editor makes it.
- Later: [surprise snails](facts/surprise-snails.md), they need more than a marker. Ting-tongs (tongues), they must come from another level.
- The test level now starts [with all three heroes, Arthur leads](facts/start-points-and-heroes.md). Ledges come back after he dies ✅
- Friends follow in the test level ✅ Later: switching heroes with the normal button. Three flagstones do it for now.
- *Done when* push blocks and swing bars work in the game too.

**4.8 Lifts and bridges ✅**
- [Lifts and drawer bridges](facts/adding-lifts-and-bridges.md) can be added, moved, set up and removed. Lifts have simple settings: how far, how fast, by themselves or with a rule.
- Both work in the game ✅
- *Done when* a new lift and a new bridge work in the game.

**4.9 Things from other levels ✅**
- The Add window can take plates, gates, ledges, lifts and bridges [from any level](facts/things-from-other-levels.md).
- Later: push blocks, swing bars, brambles and eggs, and the dust and pieces of ledges.
- *Done when* a thing of another level works in the test level in the game.

**4.9b Easier triggers and Add window ✅**
- One [Triggers window](facts/triggers-window.md) for the selected thing, with [conditions](facts/conditions.md), confirmed in the game.
- Clicking somewhere else selects nothing.
- The Add window shows [each look once](facts/list-of-things-to-add.md), with the levels it is in. The user chose the names.

**4.10 Light rays ⬜**
- They are [only in levels 5, 8 and 13](facts/light-puzzles-where.md), so they need 4.9.
- [Rays, receptacles and fixed mirrors](facts/light-puzzles-how.md) can be added, set up and removed in every level. The way of the light is shown as a yellow line, which stops at closed gates. They work in the game ✅
- [The mirror that heroes can turn](facts/turning-mirror.md) can be added too. It works in the game ✅
- *Done when* a new light ray works in the game.

**4.11 Breakable and moving things 🔶**
- [Survey of all things](facts/survey-of-things.md) in the levels, with the order for the next ones.
- [Breakable things](facts/breakable-things.md): dummies, boards, houses, secret passages. You choose how many hits they take.
- [Moving objects](facts/moving-objects.md): windmills, swinging signs, the turning vinyl record.
- [Characters](facts/characters.md): villagers, the king, a bee, bugs. They stand, walk or fly around, and can be hidden at the start.
- All can be added from all levels and removed. The test in the game is missing.
- *Done when* a new dummy can be broken in the game and opens a gate.

**4.12 Zones that notice heroes 🔶**
- [Boxes and balls](facts/detectors-in-the-game.md) can be added, set up and removed. You choose which hero they notice. The test in the game is missing.
- *Done when* a new invisible zone starts a trigger in the game.

**4.13 Enemies, keys and locked gates 🔶**
- We know [how fights, keys and locked gates work](facts/how-fights-work.md).
- A [fight with two small seides](facts/how-to-add-a-fight.md) from level 2 can be added, moved and removed. A trigger can wait for "all enemies are beaten". It works in the game ✅
- A fight can have a [locked gate](facts/how-to-add-a-locked-gate.md) with 1 to 3 padlocks. Enemies bring the keys. It works in the game ✅
- Enemies come from [spawn places](facts/spawn-places.md), and Betameche can [shoot added things](facts/projectile-targets.md). Both work in the game ✅
- New fights have a [cage for caught heroes](facts/hero-cage.md) with its mosquito. It works in the game.
- [Archers](facts/how-to-add-archers.md) can be added to a fight, with their own sword. They work in the game ✅
- [Flying seides](facts/how-to-add-flying-seides.md) can be added to a fight, up to 3 at the same time. The test in the game is missing.
- Level 3, and so the test level, has no enemy with a key: enemies have to come from another level.
- *Done when* a new gate opens after a fight in the game.

**4.14 Loading areas between sectors 🔶**
- We know [how the game loads sectors](facts/how-loading-works.md): airlocks in the common part, started by triggers.
- Needs things, zones and a floor in the common part first.
- *Done when* heroes walk through a new U tunnel from one sector into another.
- **Built:** the Add window has a button that adds a new sector with a floor and a U tunnel: [how](facts/how-to-add-a-sector-with-tunnel.md). The test in the game is missing.

**4.15 Editing together ✅**
- One hosts, others join with a code. You see each other, and selected things are locked: [how it works](facts/editing-together.md).
- Joining from a second PC works ✅
- *Done when* you edited a level together from two PCs.

**4.16 Fences and barriers 🔶**
- [Seven kinds](facts/fences-and-barriers.md) can be added, with an invisible wall that stops the heroes. The test in the game is missing.
- *Done when* heroes, enemies and friends cannot pass a new fence in the game.

**Later in this phase:** things that open by themselves. Enemies should become visible in the 3D view too. Today the editor does not draw them for Arthur.

**4.17 Terrain 🔶**
- Asked for by the user: [shape the ground with balls of matter](facts/idea-terrain-editor.md).
- ✅ A flat ground of any size, also high up, and a test hill with four slopes: [how](facts/terrain.md).
- ⬜ Try both in the game: on which sides of the hill can heroes walk?
- ✅ Balls of matter: drop, erase, smooth, undo. Sides that are too steep slide down.
- ✅ Heroes walked through hills: the game takes the [first ground of its list](facts/which-ground-the-game-picks.md). The editor sorts them when saving.
- ✅ They still got into steep sides: now the floor below a hill has an exact [hole](facts/how-heroes-walk-up.md). Walking and climbing confirmed in the game, sinking in at the foot repaired afterwards (test missing).
- ✅ [Slide brush](facts/sliding-grounds.md): paint where heroes slide down. Works in the game.
- ✅ Sand physics can be switched off: towers and holes with vertical sides.
- ✅ Resize tool for flat grounds, also for the height. New ground is in the Terrain window now.
- ✅ Smooth makes real slopes out of vertical sides, and Erase has soft edges: [how](facts/terrain.md). The test in the game is missing.
- ✅ Smooth and Erase turn a flat ground into a hill, and Undo turns it back. The test in the game is missing.
- ✅ Erasing a hill to the end crashed the editor.
- ⬜ Try a hill of matter in the game again.
- ✅ [Texture brush](facts/textures-in-models.md) with a choice of pictures. The test in the game is missing.
- ✅ Textures blend into each other and into the floor, [like in the original levels](facts/textures-in-models.md). The first try in the game showed hard borders, because the layers were [not marked as see-through](facts/see-through-models.md). Repaired, and confirmed in the game by the user.
- ⬜ Textures of other levels, kinds of ground. Caves and overhangs last.

**4.18 Cutscenes, voice lines and cameras 🔶**
- Asked for by the user.
- ✅ Research: [cutscenes](facts/how-cutscenes-work.md), [cameras](facts/scene-cameras.md), [what starts voice lines](facts/how-dialogues-start.md).
- ✅ A [window](facts/cutscene-window.md) shows each cutscene as a list of steps. Look through its cameras, listen to its lines, or play it.
- ⬜ Change them: move a camera to your view, cut or glide, which line ends a shot.
- ⬜ A new, simple conversation that a plate starts.
- ⬜ Own voices.

**4.19 Planks, posts and decorations 🔶**
- ✅ We know how plank paths work: the planks are only a model, the heroes walk on an invisible floor ([facts](facts/scenery-and-planks.md))
- ✅ 118 kinds in the Add window: planks and stairs to walk on, posts, village things, lamps, totems, plants, grass, mushrooms, roots, metal
- ✅ "Go on with the same" for longer paths, and a switch that makes decorations solid
- ⬜ Test in the game
- ⬜ Friends and enemies on raised planks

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

- **2027-01-02:** new step 4.19: [planks, stairs, posts and decorations](facts/scenery-and-planks.md) can be added. Asked for by the user. The test in the game is missing. Leaving the repaired test level works, confirmed by the user.
- **2027-01-02:** repaired: painted textures had hard borders in the game (4.17). Found by the user, who confirmed that they blend now.
- **2027-01-02:** painted textures blend (4.17), and there is a window for [cutscenes, voice lines and cameras](facts/cutscene-window.md) (4.18). Both asked for by the user.
- **2027-01-02:** researched, nothing built yet: [how cutscenes work](facts/how-cutscenes-work.md), [cameras](facts/scene-cameras.md) and [what starts voice lines](facts/how-dialogues-start.md). Asked for by the user.
- **2027-01-02:** Smooth makes real slopes, Erase has soft edges, the height of a flat ground can be changed with the mouse, and Smooth or Erase turn a flat ground into a hill, and there is a texture brush (4.17). Sliding works in the game.
- **2027-01-01:** voice lines can be put into groups and filtered by them: [voice lines](facts/voice-lines.md). Asked for by the user.
- **2027-01-01:** repaired: heroes walked into hills (two reasons), and erasing a whole hill crashed the editor (4.17). New: slide brush, building without sand physics, resizing flat grounds.
- **2027-01-01:** hills can be made with [balls of matter](facts/terrain.md) (4.17). The test in the game is missing.
- **2027-01-01:** terrain started (4.17), asked for by the user: a flat ground and a test hill can be added. The test in the game is missing.
- **2027-01-01:** the editor stopped after a click on scenery, because the lines in the level had an old list. Fixed: [what happened](facts/editor-crash-when-clicking-scenery.md). Reported by the user.
- **2027-01-01:** the game stopped when a level was closed: a leftover of a removed gate. The editor repairs such levels when it opens them: [crash when quitting a level](facts/crash-when-quitting-a-level.md). Reported by the user. The test in the game is missing.
- **2027-01-01:** fences and barriers can be added (4.16), and a click on scenery shows its name: [how](facts/fences-and-barriers.md). Asked for by the user. The test in the game is missing.
- **2027-01-01:** voice lines can be exported as one file with one text, as a longer sample for cloning: [voice lines](facts/voice-lines.md). Asked for by the user.
- **2027-01-01:** exported voice lines stay below full loudness, so that voice cloning does not [take them for silence](facts/voice-cloning-silent-recordings.md).
- **2027-01-01:** exported voice lines come with their words in a `.reference.txt`, for cloning voices: [voice lines](facts/voice-lines.md). Asked for by the user.
- **2026-12-31:** a new sector with a floor and a tunnel can be added (4.14): [how](facts/how-to-add-a-sector-with-tunnel.md). The test in the game is missing.
- **2026-12-31:** new window "Voice lines": all voices of the game with filters, a play button and export as MP3 or WAV. Asked for by the user: [how](facts/voice-lines.md).
- **2026-12-31:** flying seides can be added to fights (4.13): [how](facts/how-to-add-flying-seides.md). The test in the game is missing.
- **2026-12-31:** archers can be added to fights (4.13): [how](facts/how-to-add-archers.md). They work in the game.
- **2026-12-31:** the user confirmed in the game: locked gates with keys, spawn places, Betameche's shots at added things, and the mirror that heroes can turn (4.10, 4.13). Next come archers.
- **2026-12-31:** new fights come with a cage and its mosquito, and enemies carry beaten heroes there (4.13): [how](facts/hero-cage.md). It works in the game.
- **2026-12-31:** Betameche's shots can hit added enemies and breakable things (4.11, 4.13): [why they could not](facts/projectile-targets.md). The test in the game is missing.
- **2026-12-31:** enemies of new fights come from spawn places, red spheres that can be moved, added and removed (4.13): [how](facts/spawn-places.md). The test in the game is missing.
- **2026-12-31:** the brute works in the game. New: its [button sequence](facts/button-sequences.md), and it brings the key itself when it fights alone (4.13). The user tried the brute again: it works properly.
- **2026-12-31:** idea for later: [heroes pass the key to each other](facts/idea-heroes-pass-the-key.md). It needs a mod for the game, not the editor.
- **2026-12-31:** squad states and kinds of enemies are chosen from a list with names, and a new fight works again after a hero leaves and comes back (4.13): [squad commands](facts/squad-commands.md). The test in the game is missing.
- **2026-12-31:** brutes can be added to fights (4.13): [how](facts/how-to-add-a-brute.md). The test in the game is missing.
- **2026-12-31:** a fight has a strength, from easy to very hard (4.13): [what makes an enemy strong](facts/enemy-strength.md). The test in the game is missing.
- **2026-12-31:** a fight can have up to 6 enemies at the same time (4.13). The test in the game is missing.
- **2026-12-31:** first enemies of a new fight seen in the game, but only key carriers. The squad was asleep, fixed: see [how enemies appear](facts/how-enemies-appear.md). To be tried again.
- **2026-12-30:** fights are easier: the sword is the handle for choosing and moving, and a new fight starts when a hero comes (4.13). Asked for by the user after the first try.
- **2026-12-30:** joining from a second PC confirmed by the user, 4.15 done. The message about different games now says which file each PC uses. Characters are in the Add window now, the group was missing by accident.
- **2026-12-30:** locked gates with 1 to 3 padlocks can be added to a fight, and enemies bring the keys (4.13). See [locked gates](facts/how-to-add-a-locked-gate.md). The test in the game is missing.
- **2026-12-30:** a fight with two small seides can be added (4.13). Saving now corrects [raw links into sectors](facts/raw-links-into-sectors.md). The test in the game is missing.
- **2026-12-30:** editing together from two PCs (4.15), asked for by the user.
- **2026-12-30:** we know how the game loads sectors, new step 4.14, asked for by the user.
- **2026-12-30:** zones that notice heroes (4.12) and characters (4.11) can be added. Fights are understood, but not addable yet (4.13).
- **2026-12-30:** breakable and moving things can be added (4.11), after a survey of all levels. New steps 4.12 and 4.13, as the user asked: zones, enemies and locked gates.
- **2026-12-30:** the mirror that heroes can turn can be added. The test in the game is missing.
- **2026-12-30:** a new light ray, mirror and receptacle confirmed in the game. The yellow line stops at closed gates and invisible walls now.
- **2026-12-30:** light rays, receptacles and fixed mirrors can be added (4.10). Light effects are see-through in the 3D view now. The test in the game is missing.
- **2026-12-30:** one flagstone that opens and closes a gate confirmed in the game, 4.9b done. Next are light rays (4.10).
- **2026-12-30:** search over all triggers, the search in the logic map works more than once, and "rule" is called "trigger" in all windows.
- **2026-12-30:** the test level crashed because of an [empty trigger](facts/crash-empty-trigger.md). The editor no longer allows one. The gate with one flagstone is still to be tried.
- **2026-12-30:** things from other levels confirmed in the game, 4.9 done. Asked for by the user before light rays: one Triggers window, conditions, deselecting, and one line for each look in the Add window (4.9b).
- **2026-12-30:** things can be brought over from other levels (4.9), decided by the user because light rays are not in level 3. The test in the game is missing.
- **2026-12-30:** new lifts and bridges confirmed in the game, 4.8 done. Next are light rays (4.9).
- **2026-12-30:** lifts and drawer bridges can be added and removed (4.8). The test in the game is missing.
- **2026-12-30:** pushing blocks confirmed in the game, 4.7 done. With the walking map the friends follow too.
- **2026-12-30:** swing bars and ledges that come back confirmed in the game. Blocks could not be pushed: the editor now makes walking maps for new floors. The test in the game is missing.
- **2026-12-29:** push blocks and swing bars can be added and removed (4.7), and bars can start rules. The test level starts with all three heroes, Arthur leads. Both not tried in the game yet.
- **2026-12-29:** ledges, brambles, eggs and the repaired big gates confirmed in the game. Surprise snails do not work yet and are put off.
- **2026-12-29:** the user chose more things before terrain (4.7). Ledges, brambles, eggs and snails can be added and removed. Nearly all plates and gates can be copied now. Fixed: resized gates lost their invisible wall. The test in the game is missing.
- **2026-12-29:** 4.6 confirmed in the game for added things. New: walk mode (Space twice), slower flying, new plates 0.11 above the floor. Wish of the user for later: plates in a hole in the ground, as in the original levels.
- **2026-12-29:** added plates, gates and rules can be removed (4.6). The test in the game is missing. Things of the original game cannot be removed yet.
- **2026-12-29:** 4.5 confirmed in the game: a puzzle built with the "Add" button works. 4.6 started.
- **2026-12-29:** the "Add" button is built (4.5): new plates, gates and rules, and choosing the event of a rule. The test in the game is missing. Moving a gate now takes its barrier along.
- **2026-12-29:** 4.4 confirmed in the game: the new plate works the new gate. 4.5 started.
- **2026-12-29:** a copy of the plate and the gate stands on the floor of the test level, with two new rules (4.4). The test in the game is missing.
- **2026-12-29:** 4.3 confirmed in the game: the hero walks on the new floor.
- **2026-12-29:** the test level has a tenth sector with a big floor, and the hero starts on it (4.3). Built and checked in the editor, the test in the game is missing.
- **2026-12-29:** the test level starts in the game (4.1). The editor opens your saved version of a level, shows which version is open, and asks before a save replaces it (4.2).
- **2026-12-29:** the test level exists: a copy of level 3 as level 11, started by chapter 1 of the working copy.
- **2026-12-29:** new order. After 2.12 comes a test level with a floor to try new objects on (phase 4). Phase 3 is on hold, except for opening your own saved level.
- **2026-12-29:** "What happens if...?" follows an event through the rules, and a list of warnings shows rules that look broken (step 2.12).
- **2026-12-29:** two experiments by the user work in the game: [new actions](facts/test-earthquake-gate.md) and a [gate with a countdown](facts/test-timed-gate.md) over three rules.
- **2026-12-29:** 79 more commands have a name, read from the code of the game. 94% of all commands in rules show a name now. Three older names were corrected.
- **2026-12-29:** lines in the level show what belongs together, and pointing at a box in the logic map marks the thing in the level (step 2.11).
- **2026-12-29:** rules can be changed right in Details, with undo (step 2.10). Confirmed in the game.
- **2026-12-29:** step 2.9 is done. Details explain what a thing is, what it is told to do, what it sets off and its known settings.
- **2026-12-29:** five commands that had a name were shown as unknown. Fixed: 76% of all commands in rules show a name now, before 70%.
- **2026-12-29:** translations and other text tasks no longer go to Qwen. A script writes them to a TSV file, and the user gives it to a faster local model.
- **2026-12-28:** in camera mode, objects can be held and carried while flying.
- **2026-12-28:** things can be pinned in the logic map, and it shows the chain that connects them (step 2.8).
- **2026-12-28:** one window to find everything in a level, with filters (step 2.7).
- **2026-12-28:** choosing the target and command of an action has a search, categories, clear names and a checkbox for only this sector.
- **2026-12-28:** windows work on a real second screen (step 2.4). Resizing them sometimes gets stuck, to be fixed later.
- **2026-12-28:** one selection for all windows and the 3D view, with back, forward, recent things and favourites (step 2.6).
- **2026-12-28:** short names in all windows, and your own names (step 2.5).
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
