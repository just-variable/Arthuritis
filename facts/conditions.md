# Conditions: "only if the gate is closed"

Found and built on 2026-12-30. Code: `addCondition` and `removeCondition` in `arthuritis/app/AddThings.cpp`, the list is in `arthuritis/data/states.tsv`.

**State:** **confirmed in the game** by the user (2026-12-30): one flagstone opens and closes the same gate.

## Can triggers have conditions?

Yes. The game's own triggers do it all the time. A trigger can wait for an event (the plate is pressed) and look at a state (the gate is completely closed) at the same time.

- The states of the triggers of all levels were collected: 311 different ones, 105 of them have a clear name and can be chosen in the editor.
- Examples: gate "open or opening", "completely closed"; plate "pressed"; swing bar "pulled down"; lift "at the start", "at the end", "moving"; bridge "open"; timer "running"; detector "someone is in it"; number of enemies.

## One plate that opens and closes a gate

Two triggers for the same plate:
1. WHEN the plate is pressed and the gate is **completely closed**, DO open the gate.
2. WHEN the plate is pressed and the gate is **not completely closed**, DO close the gate.

Level 10 of the game has exactly this pair (`S02_Ouverture_Grille`, `S02_Fermeture_Grille`, in a folder "abandoned design").

**Why not "open"?** Read in the game code:
- "Open or opening" (156) changes at once, when the command arrives. The second trigger could then see it already changed and close the gate again with the same press.
- "Completely closed" (157) changes only after the gate has moved.
- **Inference:** so the pair with "completely closed" cannot switch twice with one press. How the game goes through waiting triggers was not read.

## How it is stored

- A comparison (12,140) with "is" (value 8), the state on the left (12,141, kind 0: thing, two numbers, kind of value) and yes, no or a number on the right.
- Several lines are under an "all of these" (12,139, value 0). The editor makes one if there is none.
- Nothing has to be registered at the thing itself, that is only needed for events.

## Checks

- 400 random conditions in each of 13 levels, added and removed again: the saved files are the same as without them.
- Adding, choosing and removing with a simulated mouse, "Undo changes", saving and loading again.
