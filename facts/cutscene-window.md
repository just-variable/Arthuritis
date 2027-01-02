# The window "Cutscenes and cameras"

Built 2027-01-02 (Arthuritis, button "Cutscenes"). For now it only shows things, it does not change them.

- **Left:** all cutscenes, dialogues and cameras of the open level, sector by sector, with a search. The search also finds words that are spoken.
- **Cutscene:** its steps in the order in which they happen: camera shots (cut or glide, until which line), who says what, walks, animations, pauses. Also which trigger starts it.
- **Play:** shows the scene through its cameras, with the voices and a small bar with the texts. The characters do not move.
- **Look:** looks through one camera. "Back to my view" goes back. Nothing else moves the view.
- **In the level:** numbers show where the cameras of the chosen scene stand.
- **Dialogue and camera tabs:** what uses them. Dialogues are listed by their first words.
- **"Waits for":** the scene stops there until this trigger fires, for example when the player has jumped. The times below are as if that happens at once.

## How the order is found

The editor goes through the scene like the game does, in steps of 0.05 s, with the rules in [how-cutscenes-work.md](how-cutscenes-work.md).

| Step | How long |
|---|---|
| Spoken lines | exact, from the language file |
| Pauses, and cameras with seconds | exact |
| Animations | a guess: one time through the animation |
| Walks along a path | a guess: length of the path by its speed |
| Walks to a place | a guess: 2 s |
| Camera along a path, until it is ready | a guess: at least 2 s |

- Only the first version of a dialogue with several versions is used.
- When several triggers could make the scene go on, the editor takes the one with the most steps after it.
- Steps that are never reached this way are at the end of the list.
- The opening angle of the cameras is not used, so the game can show a bit more or less.

Code: `Scenes.cpp` (the order), `SceneWindow.cpp` (the window), `readSpeech` in `Voices.cpp`.

## Found while building it

- **Scenes wait for triggers.** About 150 triggers start a single step of a running scene (0500) and 55 stop one (0501). Tutorials work like this.
- With these rules 381 of the 403 scenes reach their END. The other 22 mostly load the next level, or are stopped from outside. 321 of about 4,380 steps are not reached, mostly other ways through the same scene.
- The film step (8,34) has the number that the editor also uses for the common part of AND, OR, START and so on. `isSubclassOf` mixes them up: ask for `getClassID() == 34`.
- The animations of a scene are in a list of the sector of the scene. The editor does not bind this link (`animDict`) after loading.
- In Arthur, the dialogue that a step waits for is a **link to an object**, not a number. The editor now treats it as one, so it stays right when dialogues are added or removed.
