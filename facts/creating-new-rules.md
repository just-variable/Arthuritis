# Creating new rules (triggers)

Written 2026-12-28 from the editor source and the decoded files. **Nothing here was tried in the game yet.**

- **Events are fixed.** Every type of object has built-in event slots, such as "Activation" and "Deactivation" of a pressure plate. The game code decides when they are sent. An editor can connect a slot to rules, but cannot invent a new event.
- **Commands are fixed too,** such as 0996 "Open door". An object only reacts to commands its type knows.
- **Rules are free data.** A rule is a trigger (12,142) with a condition and a list of commands.
- **One event can feed several rules.** The slot holds a list with one entry (12,141) per rule that listens.

## What a new rule needs

1. A new trigger, added to a trigger domain (12,163). The domain also decides the sector.
2. A comparison (12,140) with two values (12,141): the event, and "True".
3. The event value added to the list in the event slot of the sender. Without this the rule never hears the event.
4. At least one command: target, command, value.

## What the editor can do today

- Trigger window: "New action", delete an action, "Add" and "Clear condition".
- An event can be dragged from an object's event list onto "Add". This does steps 2 and 3, for types whose events the old windows show.
- Missing: a button for a new trigger (step 1), and an easy way to choose the event.

## Difficulty (estimate)

- **Rule between existing objects: small.** Events of objects that are stored as raw data need extra work for step 3.
- **New plate or door: large,** phase 4. See [rules for adding and removing objects](rules-adding-removing-objects.md).

See also the [lesson about the gate](tutorial-hooks-triggers-events.md).
