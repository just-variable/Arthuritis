# What Betameche's shots can hit

Found on 2026-12-31, after the user saw that his shots did nothing to a dummy and to enemies in the test level. **The repair works in the game** (confirmed by the user the same day).

## How it works

- Arthur and Selenia hit through collision pairs (hero and thing). **Shots do not use those pairs.**
- The collision service (1,2) has a list of targets, `projectileTargets`. Each target is a small list of hit shapes. The game compares every shot only with these lists (code 464C20).
- When a shot touches one, the owner of the **first** shape in the list gets the message 0301. The owner is written in the shape itself (`object`). There is no number to look after.
- **What is not in a list cannot be hit.** The shots fly through it.

## Who has a list

Counted in 11 levels (1, 2, 3, 5 to 10, 12, 13). No exceptions:

| Thing | Shapes in its list |
|---|---|
| Breakable thing (2,102), dummies too | its box |
| Small and flying enemy (2,25) | its first 3 hit shapes |
| Brute (2,25), kind 2 | its first 4 hit shapes |
| Heroes (2,10) | 1, probably for the arrows of enemies (a guess) |

Also some with (2,11), (2,26), (2,32), (2,79), (2,81) and (2,91). None of the other kinds that the editor can add has one.

## In the editor

- The editor copied only the pairs, not the lists. So added breakable things and enemies could not be shot.
- Now everything that is added gets its list, and loses it when it is removed.
- **Things from before are repaired when a level is opened.** The level has to be saved once.
- Code: `giveTarget`, `giveTargets` in `arthuritis/app/AddThings.cpp`.
