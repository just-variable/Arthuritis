# The cage for caught heroes, and its mosquito

Class (2,28), layout in [class-2-28.md](class-2-28.md). Added to the editor on 2026-12-31. **The user tried it in the game the same day: it works.**

## What it does in the game

1. The fight starts: a trigger shows the cage (099A) and sends it down (0997).
2. An enemy carries a beaten hero to the cage and throws them in. The cage closes, goes up and a timer starts.
3. Another hero can jump on the cage. It drops, the caught hero gets out, and the cage is ready again.
4. If the time runs out, the mosquito flies away with the cage and the game is over. **The game does this by itself. No trigger is needed.** Only level 3 has an extra trigger that counts three caught heroes.
5. The fight ends: a trigger sends the cage away (0998). It rises 20 m and hides itself.

## Using it in the editor

- **Every new fight gets a cage**, about 9 m from the sword, on a free floor. If there is no room, the Add window says so.
- Older fights have the button "Add a cage" in Details.
- It moves along with the sword, and it can be moved alone. It can be removed alone, or goes with its fight.
- "Time to save a hero": 5 to 120 seconds. The game mostly uses 15, some cages have 75.

**Not included:** the camera shots of the cage and the voices. The original cameras stand at fixed places of their level.

## The 20 original cages

They are in levels 2, 3, 5, 6, 7, 8, 9, 10, 12 and 13. All have nearly the same numbers. New ones are copies of the one in level 2.

| Number in `cageNumbers` | Meaning | Value |
|---|---|---|
| 4 | seconds to save the hero | 15 (some 75) |
| 7, 8 | low and high place over the ground | 3 and 15 m |
| 11 | waits at this height | 20 m |
| 21 | gone at this height | 40 m |

Start flags: 1 = up when the level starts, 2 = up after a restart, 4 = visible when the level starts, 8 = visible after a restart. New cages have 11: up, hidden until the fight starts.

## Events

| Number in the file | Meaning |
|---|---|
| 2 | time is over, it flies away |
| 3 | on the ground and just closed, with a hero in it |
| 5 | begins to come down |
| 6 | on the ground, open and empty. **Also after a rescue, and when it arrives the first time** |
| 7 | game over by the cage |
| 8 | a hero pulls it down. Too early to send the cage away: the caught hero is still in it |
| 9 | a hero is thrown in |

States that a trigger can ask for: 0/160 cage usable, 0/162 a hero is in the cage, 0/166 number of the caught hero.

## Triggers of a new fight

- "Fight starts": also shows the cage and sends it down.
- "Fight over": only if no hero is in the cage. Also sends the cage away.
- "Last enemy beaten, hero in the cage": the squad goes to state 0, so the next trigger knows that the fight is over.
- "Hero saved, fight over": event 6, squad in state 0 and nobody left. Sends the cage away.
- With a locked gate, enemies have no limit, so "the zone is empty" never comes. Instead: "Last enemy beaten, cage leaves" (event "an enemy is dead") and "Gate open, nobody left". Both ask for: squad in state 0, nobody left, cage empty.

**Learned:** a trigger without an event is checked in every frame and would fire again and again. The number "enemies still to beat" is 0 when there is no limit, so it is useless for gate fights.

## How it is made

- **Enemies carry heroes only with bit 0x04 of their abilities.** Fights share enemy settings, so there is one set with this ability and one without. Each fight uses the one that fits (`fitCarrying`).
- The entry of the fight in the enemy group gets the cage, a controller rumble for catching (links 6 and 8), and the times `1.5 3.5 2 10 0 0.75 0 0.75`, like nearly all original fights with a cage.
- The mosquito is not below the cage in the scene. It is a model of its own, so it has to move along. Its pilot sits on one of its bones, and a moving ground hangs on a bone of the cage.
- The four cameras (7,10) may be empty: the game checks for that. Level 12 has a fight without the camera for catching.

Code: `addCage`, `triggersForCage`, `placeForCage`, `fitCarrying` in `arthuritis/app/AddThings.cpp`, windows in `Fight.cpp`, class `CKHkArHeroCage` in `GameClasses/CKGameOG.h`.
