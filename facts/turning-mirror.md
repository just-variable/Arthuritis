# The mirror that heroes can turn (2,8)

Read from the game code and the seven mirrors of levels 5, 8 and 13, 2026-12-30. The rest of light puzzles: [light-puzzles-how.md](light-puzzles-how.md).

**Status:** can be added, set up and removed in the editor. All file tests pass. **Works in the game** (confirmed by the user, 2026-12-31).

## How it works (from the game code)

- It takes light at its crystal, **3.6 m above its foot**, from any side, if the ray passes closer than 2 m. In levels 8 and 13 there are rays that shine straight down on one. Others get their light from a fixed mirror that aims at them.
- The light leaves **to the front, about 1.2 m above the foot**, along the mirror as it is turned at that moment.
- At the start of a level it always looks straight ahead.
- A hero gets on from the back. He stands 1.9 m behind it.
- Two limits, both counted from one end to the other: up and down (60 or 80 degrees), left and right (40, 60 or 140). So 140 means 70 to each side.
- Speed: 10 to 80 degrees in a second.
- Events: gets light, loses the light, a hero gets on, the hero gets off. Two more exist, but no level uses them.
- Command 099A: it turns back and the hero has to leave. It does nothing if nobody is on it. The game uses it before cutscenes.

## What it needs

- The shared light part, one ray of its own, sounds, a ball that heroes notice with seven collision pairs.
- Three lists of hero animations, one for each hero, in the same order in all levels.
- A camera area (12,8), **not needed**: one mirror of level 8 has none, and the code checks for it.
- Two particle effects. The settings must be there, but the effect number can be 255 (none): then the game finds nothing and goes on.
- A glow (11,11) inside the model, with the texture `sfx_glow`.

## In the editor

- Add window, "Light puzzles": Turning Mirror (Village) and Turning Mirror (Necropolis). It shines away from the camera, so the hero gets on from the side where the camera is.
- New ones have no camera of their own, no particles, and the widest limits of the game (140 and 80).
- **Not known:** if the normal camera shows enough while a hero turns it, and if heroes can walk through it. It has no ground of its own.
