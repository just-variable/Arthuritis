# Idea: heroes pass the key to each other

Asked by the user on 2026-12-31. **For later, not started.** Only a first look at the game code, nothing tried.

## The wish (from the user, newest version)

- **Hold the special action button and switch to another hero: the new hero gets the key.** No wheel.
- **No new animation.** Use the "key switching" one that the game has. It plays when a hero steals the key from an enemy, when an enemy steals it from a hero, and when enemies pass it to each other.
- What it looks like: the key zooms in to the middle of the screen, then goes to the new owner. It glows **blue** if it belongs to the enemies, **orange** if a hero just stole it.
- The user tried special action + switch in the game: nothing happens. So the combination seems to be free.

First version of the idea, dropped for now: a wheel where a direction chooses the hero (Selenia: Betameche left, Arthur right. Arthur: Betameche left, Selenia right. Betameche: Selenia left, Arthur right).

## What is known

- The editor alone cannot do this. No known trigger command gives a key to a hero, and triggers do not see buttons. New code in the running game is needed.
- That is possible without changing the game file: the widescreen fix in the game folder is an .asi file that the game loads at the start. A mod of our own could be loaded the same way.
- The key is not an object in the level. The enemy group remembers which enemy carries it (offset 264h, read at 4C3901).

## Not found yet

- Where the game remembers the hero with the key, and the function that gives it to a hero.
- The function that plays the key switching. **Best place to start:** the moment a hero steals the key from an enemy. It gives the key to a hero and plays the animation, so both are probably close together.
- How buttons are read, and where the game switches the hero.
- What the game does if the switch happens while the key is moving.

## Suggested order

1. Follow the code of stealing the key from an enemy.
2. Small test mod: special action held + switch gives the key to the new hero, with the animation and the orange glow.
3. Then try the special cases: no key, hero in a cage, hero at a padlock.
