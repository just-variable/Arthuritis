# How cutscenes work

Found 2027-01-02: all 403 scenes of the 13 levels were read, and the game's code for the steps. Nothing was changed or tried in the game.

## A scene is a list of steps

- A scene (12,37) has steps (category 8), a list of actors (12,42), a START and an END.
- **Almost every scene is started by a rule** with command 0500 (about 366 of 403). 0501 stops it. For 37 no start was found.
- The same rule usually does more: it switches itself off, tells the heroes that a cutscene starts (0C07, in about 4 of 10), hides or shows characters.
- A scene has an event for its end, so a rule can go on from there.

**Each step says what happens when it is over** (read in the code, 0x493100 and 0x48D620):
- `cnStartOutEdge`: these steps **start** then.
- `cnFinishOutEdge`: these steps are **stopped** then.
- AND waits for all steps that lead to it, OR for one.
- If an actor gets a new step, its older step normally ends.

How often: camera 1021, animation 880, AND 480, send event 466, pause 392, teleport 340, walk to a place 278, dialogue 131, lock 99, film 90, sound 84, walk a path 80, group 49, picture 47.

## When is a step over?

- **Pause:** after its seconds.
- **Camera:** see [scene-cameras.md](scene-cameras.md).
- **Any step can end with a spoken line.** 214 steps do, 127 of them cameras. This is how the picture changes in time with the voices.
  - The step has a dialogue and a line number. It ends as soon as this line has been spoken, or when the dialogue ends (0x497600).
  - In the editor's code the fields are `cbSekensIndex` (for Arthur a **link to the dialogue**, not a number) and `cbSekensLineIndex`, counted from 0.
  - So nobody has to measure seconds. With voices in another language it still fits.

## A real one: "Intro catapulte", level 3

A rule starts it. Then:

1. Camera A and an animation. Then the camera glides 4 seconds to a second place.
2. Now the dialogue starts, and camera B watches the mosquito **until** "Don't worry, Princess."
3. Cut to camera C **until** "We'll get your brother out of there."
4. Camera D **until** "The bar to load the currants is on this side,"
5. Camera E **until** "the one to load a drop of water is on the other side."
6. The dialogue is over: back to the camera behind Selenia, END.

12 steps in all: 1 dialogue, 7 cameras, 1 animation, AND, START, END. The smallest scenes are smaller: 81 scenes have one camera and no dialogue.

## Not known yet

- Many switches of a step. Known: 1 running, 4 done, 10 go on to the next steps, 80 and 100 see [scene-cameras.md](scene-cameras.md). The higher digits are often leftover memory (DEADC0D2).
- Numbers of the scene for the black bars, and how skipping a scene is decided.
- What of the heroes is locked by the scene itself, and what by 0C07 and the step "lock".
- If a scene made in the editor works in the game. Not tried.
