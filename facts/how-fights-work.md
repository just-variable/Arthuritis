# How fights, keys and locked gates work

Read from all triggers of levels 3, 8, 9 and 12, in the game's own names, 2026-12-30. The example is sector 5 of level 8, the simplest fight. Nothing here was tried in the game yet.

## The parts

| Part | Class | What it does |
|---|---|---|
| Enemy group "Ennemis" | (4,94) | one per level. Fight mode on or off, knows which heroes are captured |
| Fight zone "ZC_..." | (4,95) | place, enemy waves, enemies alive |
| Squads: main, tracker, door, cage | (4,24) | how a group behaves. Triggers switch their state |
| Locked gate "Porte Combat" | (2,56) | 1 to 3 padlocks. 13 in the game: levels 2, 5, 6, 7, 8, 9, 10, 12 |
| Cage "Cage séïde" | (2,28) | enemies carry caught heroes there. Three heroes caught = game over. [More](hero-cage.md) |
| Enemies | (2,25) | made once per level, the zones use them again and again |

**The key is not an object in the level.** An enemy of a wave carries it ("porteur de clé"). The state "one of the heroes has the key" belongs to the heroes (4,5).

## The course of a fight

1. **Start** (timer or detector): enemies 1305 on, each squad 0D00 state 1 and 0D02 bring enemies of kind 0, gate 0997, cage 099A and 0997, the trigger group of the fight on (2200), timer for the key.
2. **Key:** the timer runs out, the zone gets 0D01 "send wave number 0". This wave has the key carrier.
3. **First padlock:** the gate reports "padlock open / request for key carrier". A trigger starts the next wave with a key and brings missing enemies (0D02).
4. **Last padlock:** the gate reports "last padlock open / door opening". Squads go to the state "no spawn", the trigger group of the end is switched on.
5. **End:** no enemies in the zone, no respawn, no hero in the cage. Then cage 0998 (leaves), enemies 1305 off, zone 0D04 off, music off, module finished.

While the fight runs, triggers choose the state of each squad all the time: near the gate or the cage (closer than 12 m), with or without the key, in the middle or outside.

If the players are too slow, a timer makes the fight easier (0D09), and 0D0B sets it back.

## What a new fight needs

- An entry in the enemy group (4,94): it connects squads, cage, gate and cameras of one fight.
- Enemies in the level. **Level 3, and so the test level, only has one enemy: the brute in sector 9.** It has no gate with padlocks and no key carrier.
- So a gate with a key in the test level needs enemies, a zone and a gate from another level, or a test level made from level 8.
- An easier first step: a trigger on "number of enemies is 0" can already open any normal gate.

See also [behaviour-enemies-squads-fight-zones.md](behaviour-enemies-squads-fight-zones.md), [class-2-56.md](class-2-56.md), [class-4-94.md](class-4-94.md).
