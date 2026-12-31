# Idea: building a level together

Asked by the user on 2026-12-30. Only a first look, nothing is built or decided.

**Feasible, if it starts with the new Arthuritis windows only.**

- The new windows change the level in about 25 places (move, add, remove, triggers, conditions). Each can become a message such as "move gate 5 to here".
- The old windows have about 245 fields that change data directly. They would have to be read-only while working together.
- The editor has no network code yet.
- Both need their own copy of the game. The host sends the open level, about 49 MB for the test level.
- **Main problem:** objects have no lasting number inside the editor. It is given when saving. Both sides need the same shared number for each thing, also for new ones.
- **Conflicts:** simplest is that the host decides the order, and a selected thing is locked for the others.
- Undo exists only for single triggers.

**Possible steps:** 1. see each other in the scene, 2. move things together, 3. add and remove, 4. triggers and conditions, 5. joining over the internet, reconnecting, comparing both levels.

## Plan for building it (2026-12-30)

The user asked for it: one PC hosts, another joins. A thing that somebody edits is locked for the others. You see where the other one is, like in Minecraft, with a simple marker.

**One general way for all edits, instead of a message for each kind of edit:**
- When somebody joins, the host saves the level and sends it. The guest opens it from a temporary folder. Only the host saves the real level.
- Both give every object the same number (uid), counted in the order of the file: level file first, then the sectors, by type and place in the list. New objects get numbers that contain the number of the player.
- Each side remembers the bytes of every object, with links written as uids. After an edit it compares, and sends only the objects that are new, changed or gone (a **commit**). Changed ones are sent as "same start, new middle, same end".
- The host counts versions. If a commit changes an object that somebody else changed after the version the guest knew, it is refused: the guest gets the host's bytes for those objects back, and a message. So both levels always stay the same.
- **Locks:** each side tells which thing is selected. Another player cannot select it. If both click at the same moment, the host wins.
- **Network:** TCP, only open while hosting, with a code that the guest has to type. Same home network first. Over the internet it needs a private network program or an open port.
- Not shared: own names and favourites, windows, what is shown.

**First check to build:** reading an object from its own bytes a second time must give the same object, for all types.
