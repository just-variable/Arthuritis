# How enemies appear in a fight

Read from the game code on 2026-12-31, after the user saw in the game that **only key carriers came**. That was the first time a new fight ran in the game: enemies appear and carry keys.

## The rules (confirmed in the code)

- **The zone wakes when the leading hero is inside its border** (4C5370), and sleeps when they leave. Coming back sets the counted enemies to 0 again.
- **A squad has states.** Each state has its own formation (choreography) and the number of a list of respawn times. **255 = no enemies come by themselves.** State 0 of every squad checked (52 in levels 2, 6, 7, 8, 9) has 255, so a trigger must switch it: 0D00 state 1, mostly with 0D02 0 (bring the missing enemies of kind 0 at once). All commands: [squad-commands.md](squad-commands.md).
- **How many at the same time:** the number of places in the formation of the state, counted for each kind of enemy (4BF5F0). Those on their way count too.
- **How many in total:** the number at the kind of enemy in the zone (4C6AD0). 65535 = no limit. When all have come and are dead, the zone reports "all enemies are beaten". Without a limit it never does.
- **When a new one comes:** every kind has a line in the list. Type 2: one after the other, always after the given seconds. Type 1: all at once, when only a certain number is left. There is one time for each difficulty (0D09 makes it easier, 0D0B sets it back). 3600 seems to mean never.
- **Waves (0D01)** come even if the squad sleeps. This is why only key carriers came.
- An enemy can only come if one of the enemies made for the level is free. Otherwise the game waits until one is.

## What was wrong in the editor

- The new squad stayed in state 0. In the fight without a gate, probably no enemy came at all.
- **Fixed:** the start trigger also sends 0D00 state 1 and 0D0D state 1 (for coming back). 0D02 was there too at first, but it put the enemies on the sword: [spawn-places.md](spawn-places.md). State 1 of the copied squad: 2 places, a new one after 1 second.
- Fights made before have the button "Repair this fight" in Details.
- A fight without a gate also gets the trigger "Fight over": all enemies beaten, fight mode off.

## Kinds of enemies

- Small seide (sword or archer, by its settings), flying seide, brute. The settings (6,36) hold their values. Life points and attack pauses: [enemy-strength.md](enemy-strength.md).
- The editor can add the brute ([how-to-add-a-brute.md](how-to-add-a-brute.md)) and the small seide with a sword, setting 0 of level 2, from level 2.

## How many at the same time (built 2026-12-31, not tried in the game yet)

- **In the originals** (10 levels counted): 5 to 15 small seides are made for a level, and one squad has up to 10 places. Flying seides: up to 5. Brutes: 1.
- Details of a fight: "At the same time", 1 to 6. It gives every state of the squad that many places, up to 3 in a line, more in a ring around the sword. Where they come from: [spawn-places.md](spawn-places.md).
- The enemies are shared by all new fights. The editor makes as many as the largest fight needs, one more if that fight has a gate, for the key carrier. It removes those that are too many.
- "Enemies in total" goes up with it if it was lower.
- Each one adds about 130 objects and 41 collisions to the level.
- Code: `setEnemiesAtOnce`, `fitSoldiers` in `arthuritis/app/AddThings.cpp`.
