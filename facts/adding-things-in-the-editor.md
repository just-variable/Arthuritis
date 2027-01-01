# The Add window

Built 2026-12-29 (step 4.5 of the roadmap). It uses the recipe from [adding a plate and a gate](adding-a-plate-and-a-gate.md), which works in the game. **Confirmed in the game by the user the same day:** a puzzle built with this window works.

**How it works**
- **Add** in the toolbar: choose a plate or gate that the level already has, then "Add in front of me". The copy appears on the floor where the camera looks. The view does not move.
- A gate turns to face the camera, in steps of 90 degrees.
- Carrying works as before: middle mouse button, then hold the white dot. New things stick to the floor below them, up to 4 units deep. Alt places them freely.
- **New rule:** select a thing and click one of its events, in the Add window or in Details. The rule opens ready to be changed, and only needs commands.
- **Another event:** when changing a rule, the list next to WHEN shows all events of the thing. "..." chooses another thing. "Undo changes" also brings back the event.
- New things are called `new_plate_01`, `new_gate_01`, `new_rule_01`.

**Limits**
- **Since 2026-12-31:** into the sector of the floor in front of you, if there are [several test floors](how-to-add-a-sector-with-tunnel.md). Before:
- Only into the last sector, 10 in the test level. New sounds, recordings and moving grounds in another sector would change the numbers of later ones, and links in raw types cannot be updated yet, see [this risk](risk-stale-ids-in-raw-bytes.md).
- Only plates and gates with simple models. In level 3 all 6 are possible, in all original levels 81 of 215. The others use clones or animated models, or gates that open by themselves.
- Added things can be removed, see [removing things](removing-things.md).
- Not yet: things from other levels, rules with several conditions.

**Plates are 0.11 above the floor.** The user tried this height in the game and it is fine (2026-12-29). Before it was 0.2. The wish for later: a hole in the ground with the plate in it, as in the original levels.

**Fixed on the way:** moving a plate or gate in the 3D view now takes its grounds along, also for the original ones. Before, the barrier of a gate stayed behind, see [the test](test-move-and-number-in-game.md).

**Also found**
- Some plates in levels 7 and 12 have two moving grounds.
- The original levels contain 19 rules without any command, so an unfinished rule is no problem.

**Code:** `arthuritis/app/AddThings.cpp` (copying, rules, events), `AddWindow.cpp`, `RuleEditor.cpp`, and `moveGroundsOfHook` in `EditorInterface.cpp`.

**Checked:** 60 copies with 180 rules in 13 levels, saved and read by a separate Python script: all links, chains and counts are right, and no other sector file changed. Level 3 without additions saves the same files as before. Adding, carrying, turning, changing events, undo, saving and loading were tried with the real windows.

**Since 2026-12-30:** new triggers are made in [the Triggers window](triggers-window.md). The list is [grouped by look](list-of-things-to-add.md).
